// Copyright Epic Games, Inc. All Rights Reserved.

#include "FourFacingFearCharacter.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Den/ArmWrestling.h"
#include "Den/DrinkingDuel.h"
#include "Den/SpyScreen.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Interaction/Interactable.h"
#include "Interaction/InteractiveSpot.h"
#include "FourFacingFearGameState.h"
#include "Horror/FootstepComponent.h"
#include "Voice/ProximityVoiceComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/GameInstance.h"
#include "Settings/FourFacingFearSettings.h"
#include "Net/UnrealNetwork.h"
#include "Puzzles/Studio/StudioPuzzle.h"
#include "FourFacingFear.h"

AFourFacingFearCharacter::AFourFacingFearCharacter()
{
	// A player who hides in an object must not leave the game of the others
	bAlwaysRelevant = true;

	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	PrimaryActorTick.bCanEverTick = true;

	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(GetCapsuleComponent());
	Flashlight->SetUsingAbsoluteRotation(true);
	Flashlight->IntensityUnits = ELightUnits::Candelas;
	Flashlight->SetIntensity(FlashlightIntensity);
	Flashlight->SetAttenuationRadius(2500.0f);
	Flashlight->SetInnerConeAngle(10.0f);
	Flashlight->SetOuterConeAngle(28.0f);
	Flashlight->SetLightColor(FLinearColor(1.0f, 0.95f, 0.85f));

	Footsteps = CreateDefaultSubobject<UFootstepComponent>(TEXT("Footsteps"));

	ProximityVoice = CreateDefaultSubobject<UProximityVoiceComponent>(TEXT("ProximityVoice"));

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;
}

void AFourFacingFearCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFourFacingFearCharacter, bFlashlightOn);
	DOREPLIFETIME(AFourFacingFearCharacter, bHiding);
	DOREPLIFETIME(AFourFacingFearCharacter, HidingPlace);
	DOREPLIFETIME(AFourFacingFearCharacter, HidingExit);
}

void AFourFacingFearCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// also works for the other players, whose view rotation is replicated
	const FRotator AimRotation = GetBaseAimRotation();
	const FRotator NewRotation = FMath::RInterpTo(Flashlight->GetComponentRotation(), AimRotation, DeltaSeconds, 15.0f);

	Flashlight->SetWorldLocationAndRotation(GetPawnViewLocation() + AimRotation.Vector() * 25.0f, NewRotation);
}

void AFourFacingFearCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	// Left by the viewfinder of the studio
	OutResult.OffCenterProjectionOffset = FVector2D::ZeroVector;
	OutResult.AspectRatioAxisConstraint.Reset();
	Super::CalcCamera(DeltaTime, OutResult);

	if (const AStudioPuzzle* Studio = AStudioPuzzle::GetUsedBy(this))
	{
		Studio->GetView(this, OutResult);
	}
	else if (ASpyScreen* Screen = ASpyScreen::GetUsedBy(this))
	{
		Screen->GetView(DeltaTime, OutResult);
	}
	else if (const ADrinkingDuel* Duel = ADrinkingDuel::GetDuelOf(this))
	{
		Duel->AddSway(OutResult);
	}
}

bool AFourFacingFearCharacter::IsBusy() const
{
	return AArmWrestling::GetMatchOf(this) || ADrinkingDuel::GetDuelOf(this) || ASpyScreen::GetUsedBy(this);
}

void AFourFacingFearCharacter::SetFlashlightMultiplier(float Multiplier)
{
	Flashlight->SetIntensity(FlashlightIntensity * Multiplier);
}

void AFourFacingFearCharacter::StartHiding(const FVector& Place, const FVector& Exit)
{
	if (HasAuthority() && !bHiding)
	{
		HidingPlace = Place;
		HidingExit = Exit;
		bHiding = true;
		SetActorHiddenInGame(true);
		OnRep_Hiding();
		ForceNetUpdate();
	}
}

void AFourFacingFearCharacter::StopHiding(bool bGoToExit)
{
	if (HasAuthority() && bHiding)
	{
		if (!bGoToExit)
		{
			HidingExit = FVector::ZeroVector;
		}
		bHiding = false;
		SetActorHiddenInGame(false);
		OnRep_Hiding();
		ForceNetUpdate();
	}
}

void AFourFacingFearCharacter::ServerStopHiding_Implementation()
{
	StopHiding();
}

void AFourFacingFearCharacter::OnRep_Hiding()
{
	// The others only see the player disappear
	const FVector Destination = bHiding ? HidingPlace : HidingExit;
	if ((HasAuthority() || IsLocallyControlled()) && !Destination.IsZero())
	{
		SetActorLocation(Destination, false, nullptr, ETeleportType::TeleportPhysics);
	}

	GetCapsuleComponent()->SetCollisionEnabled(bHiding ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(bHiding ? MOVE_None : MOVE_Falling);
}

void AFourFacingFearCharacter::ToggleFlashlight()
{
	ServerSetFlashlightOn(!bFlashlightOn);
}

void AFourFacingFearCharacter::ServerSetFlashlightOn_Implementation(bool bNewOn)
{
	bFlashlightOn = bNewOn;
	OnRep_FlashlightOn();
}

void AFourFacingFearCharacter::OnRep_FlashlightOn()
{
	Flashlight->SetVisibility(bFlashlightOn);
}

void AFourFacingFearCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AFourFacingFearCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AFourFacingFearCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AFourFacingFearCharacter::MoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AFourFacingFearCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AFourFacingFearCharacter::LookInput);

		// Flashlight
		if (const UFourFacingFearSettings* GameSettings = GetGameInstance()->GetSubsystem<UFourFacingFearSettings>())
		{
			EnhancedInputComponent->BindAction(GameSettings->GetFlashlightAction(), ETriggerEvent::Started, this, &AFourFacingFearCharacter::ToggleFlashlight);
			EnhancedInputComponent->BindAction(GameSettings->GetAllInAction(), ETriggerEvent::Started, this, &AFourFacingFearCharacter::DoAllIn);
			EnhancedInputComponent->BindAction(GameSettings->GetTakeBackAction(), ETriggerEvent::Started, this, &AFourFacingFearCharacter::DoTakeBack);
			EnhancedInputComponent->BindAction(GameSettings->GetGrabAction(), ETriggerEvent::Started, this, &AFourFacingFearCharacter::DoGrab);
		}

		// Interacting
		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &AFourFacingFearCharacter::DoInteract);
		}
		else
		{
			UE_LOG(LogFourFacingFear, Warning, TEXT("'%s' has no Interact Action assigned."), *GetNameSafe(this));
		}
	}
	else
	{
		UE_LOG(LogFourFacingFear, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void AFourFacingFearCharacter::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);

}

void AFourFacingFearCharacter::LookInput(const FInputActionValue& Value)
{
	// get the Vector2D look axis
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// pass the axis values to the aim input
	DoAim(LookAxisVector.X, LookAxisVector.Y);

}

void AFourFacingFearCharacter::DoAim(float Yaw, float Pitch)
{
	if (GetController() && !ASpyScreen::GetUsedBy(this))
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AFourFacingFearCharacter::DoMove(float Right, float Forward)
{
	if (GetController() && !ASpyScreen::GetUsedBy(this))
	{
		// pass the move inputs
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void AFourFacingFearCharacter::DoJumpStart()
{
	// The key is used to fight during a match
	if (AArmWrestling* Match = AArmWrestling::GetMatchOf(this))
	{
		Match->PressLocally();
		return;
	}
	if (ADrinkingDuel* Duel = ADrinkingDuel::GetDuelOf(this))
	{
		Duel->SetHoldingLocally(true);
		return;
	}
	if (ASpyScreen::GetUsedBy(this))
	{
		return;
	}

	// pass Jump to the character
	Jump();
}

void AFourFacingFearCharacter::DoJumpEnd()
{
	if (ADrinkingDuel* Duel = ADrinkingDuel::GetDuelOf(this))
	{
		Duel->SetHoldingLocally(false);
	}

	// pass StopJumping to the character
	StopJumping();
}

AActor* AFourFacingFearCharacter::FindInteractable() const
{
	if (!GetController() || bHiding)
	{
		return nullptr;
	}

	// trace from the center of the player's view
	FVector ViewLocation;
	FRotator ViewRotation;
	GetController()->GetPlayerViewPoint(ViewLocation, ViewRotation);

	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * InteractDistance;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(InteractTrace), false, this);
	FHitResult Hit;

	if (GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, ECC_Visibility, QueryParams))
	{
		AActor* HitActor = Hit.GetActor();

		if (HitActor && HitActor->Implements<UInteractable>())
		{
			return HitActor;
		}
	}
	return nullptr;
}

void AFourFacingFearCharacter::DoInteract()
{
	if (ASpyScreen* Screen = ASpyScreen::GetUsedBy(this))
	{
		Screen->ShowNextTarget();
		return;
	}

	// Nothing else can be used during a match
	if (IsBusy())
	{
		return;
	}

	if (AStudioPuzzle::GetUsedBy(this))
	{
		ServerPressStudioKey(false);
		return;
	}
	if (bHiding)
	{
		ServerStopHiding();
		return;
	}

	if (AActor* Target = FindInteractable())
	{
		ServerInteract(Target);
	}
}

bool AFourFacingFearCharacter::CanUse(const AActor* Target) const
{
	// never trust the client: check the target again on the server
	if (bHiding || IsBusy() || !IsValid(Target) || !Target->Implements<UInteractable>())
	{
		return false;
	}

	// nothing can be used once the run is over
	const AFourFacingFearGameState* EscapeState = GetWorld()->GetGameState<AFourFacingFearGameState>();
	if (EscapeState && !EscapeState->IsRunInProgress())
	{
		return false;
	}

	// small tolerance to absorb network latency
	const float MaxDistance = InteractDistance + 100.0f;
	const double DistanceSquared = Target->GetComponentsBoundingBox().ComputeSquaredDistanceToPoint(GetPawnViewLocation());
	return DistanceSquared <= FMath::Square(MaxDistance);
}

void AFourFacingFearCharacter::ServerInteract_Implementation(AActor* Target)
{
	if (CanUse(Target))
	{
		IInteractable::Execute_Interact(Target, this);
	}
}

void AFourFacingFearCharacter::DoBet(int32 Amount)
{
	AInteractiveSpot* Spot = IsBusy() ? nullptr : Cast<AInteractiveSpot>(FindInteractable());
	if (Spot && Spot->IsBetting())
	{
		ServerBet(Spot, Amount);
	}
}

void AFourFacingFearCharacter::DoAllIn()
{
	if (const ASpyScreen* Screen = ASpyScreen::GetUsedBy(this))
	{
		AFourFacingFearCharacter* Teammate = Screen->GetLocalTarget();
		if (Teammate && Screen->GetGambleAge() < 0.0f)
		{
			ServerGambleTeammate(Teammate);
		}
		return;
	}
	if (IsBusy())
	{
		return;
	}

	AInteractiveSpot* Spot = Cast<AInteractiveSpot>(FindInteractable());
	if (Spot && Spot->IsAlternating())
	{
		ServerPressSecondKey(Spot);
		return;
	}

	AActor* Target = FindInteractable();
	const IInteractable* Interactable = Cast<IInteractable>(Target);
	if (Interactable && !Interactable->GetSecondPrompt().IsEmpty())
	{
		ServerInteractSecond(Target);
		return;
	}
	DoBet(AInteractiveSpot::AllIn);
}

void AFourFacingFearCharacter::DoTakeBack()
{
	AActor* Target = IsBusy() ? nullptr : FindInteractable();
	const IInteractable* Interactable = Cast<IInteractable>(Target);
	if (Interactable && !Interactable->GetTakeBackPrompt().IsEmpty())
	{
		ServerTakeBack(Target);
		return;
	}
	DoBet(0);
}

bool AFourFacingFearCharacter::LeaveCurrentThing()
{
	if (const AStudioPuzzle* Studio = AStudioPuzzle::GetUsedBy(this))
	{
		// Nobody can leave while the picture comes out
		const bool bActive = Studio->GetPhase() == EStudioPhase::Posing || Studio->GetPhase() == EStudioPhase::Countdown;
		if (bActive)
		{
			ServerPressStudioKey(true);
		}
		return bActive;
	}
	if (ASpyScreen::GetUsedBy(this))
	{
		ServerLeaveScreen();
		return true;
	}
	if (bHiding)
	{
		ServerStopHiding();
		return true;
	}
	return false;
}

void AFourFacingFearCharacter::ServerLeaveScreen_Implementation()
{
	if (ASpyScreen* Screen = ASpyScreen::GetUsedBy(this))
	{
		Screen->StopWatching(this);
	}
}

void AFourFacingFearCharacter::ServerGambleTeammate_Implementation(AFourFacingFearCharacter* Teammate)
{
	if (ASpyScreen* Screen = ASpyScreen::GetUsedBy(this))
	{
		Screen->Gamble(this, Teammate);
	}
}

void AFourFacingFearCharacter::DoGrab()
{
	if (LeaveCurrentThing())
	{
		return;
	}

	AActor* Target = IsBusy() ? nullptr : FindInteractable();
	const IInteractable* Interactable = Cast<IInteractable>(Target);
	if (Interactable && !Interactable->GetGrabPrompt().IsEmpty())
	{
		ServerGrab(Target);
	}
}

void AFourFacingFearCharacter::ServerTakeBack_Implementation(AActor* Target)
{
	IInteractable* Interactable = Cast<IInteractable>(Target);
	if (CanUse(Target) && Interactable)
	{
		Interactable->TakeBack(this);
	}
}

void AFourFacingFearCharacter::ServerGrab_Implementation(AActor* Target)
{
	IInteractable* Interactable = Cast<IInteractable>(Target);
	if (CanUse(Target) && Interactable)
	{
		Interactable->Grab(this);
	}
}

void AFourFacingFearCharacter::ServerInteractSecond_Implementation(AActor* Target)
{
	IInteractable* Interactable = Cast<IInteractable>(Target);
	if (CanUse(Target) && Interactable)
	{
		Interactable->InteractSecond(this);
	}
}

void AFourFacingFearCharacter::ServerPressStudioKey_Implementation(bool bLeave)
{
	if (AStudioPuzzle* Studio = AStudioPuzzle::GetUsedBy(this))
	{
		Studio->PressKey(this, bLeave);
	}
}

void AFourFacingFearCharacter::ServerPressSecondKey_Implementation(AInteractiveSpot* Spot)
{
	if (CanUse(Spot))
	{
		Spot->PressKey(this, true);
	}
}

void AFourFacingFearCharacter::ServerBet_Implementation(AInteractiveSpot* Spot, int32 Amount)
{
	if (CanUse(Spot))
	{
		Spot->Bet(this, Amount);
	}
}
