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
#include "Den/Attic.h"
#include "Den/DrinkingDuel.h"
#include "Den/SpyScreen.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Interaction/Interactable.h"
#include "Interaction/InteractiveSpot.h"
#include "FourFacingFearGameState.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "Horror/FootstepComponent.h"
#include "Horror/HouseAmbience.h"
#include "Voice/ProximityVoiceComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/GameInstance.h"
#include "Settings/FourFacingFearSettings.h"
#include "Net/UnrealNetwork.h"
#include "Puzzles/Salon/SalonItem.h"
#include "Players/PlayerLook.h"
#include "Puzzles/Studio/StudioFigure.h"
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
	DOREPLIFETIME(AFourFacingFearCharacter, Stunt);
}

void AFourFacingFearCharacter::BeginPlay()
{
	Super::BeginPlay();

	// The mannequin of the engine only moves the arms and the camera of the player
	USkeletalMeshComponent* Mannequin = GetMesh();
	Mannequin->SetVisibility(false, false);
	Mannequin->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	// It follows the mannequin, which the engine moves smoothly for the other players
	const FTransform Feet(FVector(0.0, 0.0, -GetDefaultHalfHeight()));
	const FTransform MannequinPlace(GetBaseRotationOffset(), GetBaseTranslationOffset(), Mannequin->GetRelativeScale3D());
	Body = UStudioFigure::Create(Mannequin, FVector::ZeroVector, 0.0);
	Body->SetRelativeTransform(Feet.GetRelativeTransform(MannequinPlace));
	Body->HideFromOwner();
}

void AFourFacingFearCharacter::UpdateBody(float DeltaSeconds)
{
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(this);
	if (!Body || !PlayerInfo || !PlayerInfo->HasLook())
	{
		return;
	}

	const FPlayerLook& Look = PlayerInfo->GetLook();
	const bool bLocal = IsLocallyControlled();
	const int32 Color = Look.Get(ELookPart::Color);
	if (bLocal && ArmsColor != Color)
	{
		ArmsColor = Color;
		for (int32 Index = 0; Index < FirstPersonMesh->GetNumMaterials(); ++Index)
		{
			FirstPersonMesh->SetMaterial(Index, Look.GetShirtMaterial());
		}
	}

	const bool bShown = bBodyShown && !bLocal;
	Body->Set(bShown ? EStudioKind::Player : EStudioKind::None, EStudioPose::Stand, EStudioProp::None, Look, false);
	if (bShown)
	{
		const FVector WalkVelocity = GetActorRotation().UnrotateVector(GetVelocity());
		const double AimPitch = FRotator::NormalizeAxis(GetBaseAimRotation().Pitch);
		Body->Walk(DeltaSeconds, WalkVelocity, !GetCharacterMovement()->IsFalling() && !IsInStunt(), AimPitch, bFlashlightOn);
		Body->Talk(DeltaSeconds, UProximityVoiceComponent::IsTalking(*PlayerInfo));
	}
}

void AFourFacingFearCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateStunt(DeltaSeconds);
	UpdateBody(DeltaSeconds);

	UpdateHeldBet(DeltaSeconds);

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
	else if (const AAttic* Attic = ADenActor::Find<AAttic>(GetWorld()))
	{
		Attic->ShakeView(OutResult);
	}
}

bool AFourFacingFearCharacter::IsBusy() const
{
	return AArmWrestling::GetMatchOf(this) || ADrinkingDuel::GetDuelOf(this) || ASpyScreen::GetUsedBy(this) || IsInStunt();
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

FVector FStunt::GetLocation(float Age) const
{
	const double Alpha = FMath::Clamp(Age / Duration, 0.0f, 1.0f);
	const double Time = bFalling ? FMath::Pow(Alpha, 1.5) : FMath::SmoothStep(0.0, 1.0, Alpha);
	const FVector First = FMath::Lerp(Start, StartPull, Time);
	const FVector Second = FMath::Lerp(StartPull, EndPull, Time);
	const FVector Third = FMath::Lerp(EndPull, End, Time);
	return FMath::Lerp(FMath::Lerp(First, Second, Time), FMath::Lerp(Second, Third, Time), Time);
}

void AFourFacingFearCharacter::StartStunt(const FStunt& NewStunt)
{
	if (HasAuthority())
	{
		StopHiding(false);
		Stunt = NewStunt;
		OnRep_Stunt();
		ForceNetUpdate();
	}
}

void AFourFacingFearCharacter::StopStunt()
{
	if (HasAuthority() && IsInStunt())
	{
		Stunt.Duration = 0.0f;
		OnRep_Stunt();
		ForceNetUpdate();
	}
}

void AFourFacingFearCharacter::OnRep_Stunt()
{
	// False for someone who joins later and never saw the start
	const bool bWasInStunt = StuntAge > 0.0f;
	StuntAge = 0.0f;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (IsInStunt())
	{
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_None);
	}
	else if (bWasInStunt)
	{
		if (Stunt.bFalling)
		{
			AHouseAmbience::PlayWorldSound(this, TEXT("S_Thud"), Stunt.End - FVector(0.0, 0.0, 90.0), 0.8f);
		}
		Movement->SetMovementMode(MOVE_Falling);
	}

	// The machine of the player and the server would correct each other. The others only follow
	if (HasAuthority() || IsLocallyControlled())
	{
		Movement->SetComponentTickEnabled(!IsInStunt());
	}
}

void AFourFacingFearCharacter::UpdateStunt(float DeltaSeconds)
{
	if (!IsInStunt())
	{
		return;
	}

	StuntAge += DeltaSeconds;
	if (HasAuthority() || IsLocallyControlled())
	{
		SetActorLocation(Stunt.GetLocation(StuntAge), false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (HasAuthority() && StuntAge >= Stunt.Duration)
	{
		StopStunt();
	}
}

bool AFourFacingFearCharacter::IsForbidden(const AActor* Target) const
{
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(this);
	const AAttic* Attic = PlayerInfo && PlayerInfo->GetPlace() == EPlayerPlace::Den ? ADenActor::Find<AAttic>(GetWorld()) : nullptr;
	return Attic && Attic->IsBoarStunned() && !Attic->IsRope(Target);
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
			EnhancedInputComponent->BindAction(GameSettings->GetPrimaryAction(), ETriggerEvent::Started, this, &AFourFacingFearCharacter::DoPrimaryStart);
			EnhancedInputComponent->BindAction(GameSettings->GetPrimaryAction(), ETriggerEvent::Completed, this, &AFourFacingFearCharacter::DoPrimaryEnd);
			EnhancedInputComponent->BindAction(GameSettings->GetPrimaryAction(), ETriggerEvent::Canceled, this, &AFourFacingFearCharacter::DoPrimaryEnd);
			EnhancedInputComponent->BindAction(GameSettings->GetSecondaryAction(), ETriggerEvent::Started, this, &AFourFacingFearCharacter::DoSecondary);
			EnhancedInputComponent->BindAction(GameSettings->GetAgainAction(), ETriggerEvent::Started, this, &AFourFacingFearCharacter::DoAgain);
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
	if (GetController() && !ASpyScreen::GetUsedBy(this) && !IsInLobby())
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AFourFacingFearCharacter::DoMove(float Right, float Forward)
{
	if (GetController() && !ASpyScreen::GetUsedBy(this) && !IsInLobby())
	{
		// pass the move inputs
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

bool AFourFacingFearCharacter::IsInMenu() const
{
	const AFourFacingFearPlayerController* PlayerController = GetController<AFourFacingFearPlayerController>();
	return PlayerController && PlayerController->IsMenuOpen();
}

bool AFourFacingFearCharacter::IsInLobby() const
{
	const AFourFacingFearPlayerController* PlayerController = GetController<AFourFacingFearPlayerController>();
	return PlayerController && PlayerController->IsLobbyOpen();
}

bool AFourFacingFearCharacter::StartHold()
{
	if (AArmWrestling* Match = AArmWrestling::GetMatchOf(this))
	{
		Match->PressLocally();
		return true;
	}
	if (ADrinkingDuel* Duel = ADrinkingDuel::GetDuelOf(this))
	{
		Duel->SetHoldingLocally(true);
		return true;
	}
	return false;
}

void AFourFacingFearCharacter::EndHold()
{
	if (ADrinkingDuel* Duel = ADrinkingDuel::GetDuelOf(this))
	{
		Duel->SetHoldingLocally(false);
	}
}

void AFourFacingFearCharacter::DoJumpStart()
{
	// Works like the left click during the games
	if (IsInMenu() || StartHold() || ASpyScreen::GetUsedBy(this))
	{
		return;
	}

	// pass Jump to the character
	Jump();
}

void AFourFacingFearCharacter::DoJumpEnd()
{
	EndHold();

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

		if (HitActor && HitActor->Implements<UInteractable>() && !IsForbidden(HitActor))
		{
			return HitActor;
		}
	}
	return nullptr;
}

void AFourFacingFearCharacter::DoInteract()
{
	if (IsInMenu())
	{
		return;
	}

	if (const ASpyScreen* Screen = ASpyScreen::GetUsedBy(this))
	{
		AFourFacingFearCharacter* Teammate = Screen->GetLocalTarget();
		if (Teammate && Screen->GetGambleAge() < 0.0f)
		{
			ServerGambleTeammate(Teammate);
		}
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
	if (ASalonItem::GetHeldBy(this))
	{
		ServerReleaseItem(false);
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
	if (bHiding || IsBusy() || !IsValid(Target) || !Target->Implements<UInteractable>() || IsForbidden(Target))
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

bool AFourFacingFearCharacter::DoAction(EActionKey Key)
{
	AActor* Target = IsInMenu() || IsBusy() ? nullptr : FindInteractable();
	const IInteractable* Interactable = Cast<IInteractable>(Target);
	if (!Interactable || Interactable->GetActionPrompt(Key).IsEmpty())
	{
		return false;
	}
	ServerUseAction(Target, Key);
	return true;
}

void AFourFacingFearCharacter::DoPrimaryStart()
{
	if (IsInMenu())
	{
		return;
	}

	bHoldingPrimary = true;
	TimeToNextChip = 0.4f;
	if (StartHold())
	{
		return;
	}
	if (ASpyScreen* Screen = ASpyScreen::GetUsedBy(this))
	{
		Screen->ShowNextTarget();
		return;
	}
	if (AStudioPuzzle::GetUsedBy(this))
	{
		ServerPressStudioKey(false);
		return;
	}

	if (!bHiding && ASalonItem::GetHeldBy(this))
	{
		ServerReleaseItem(true);
		return;
	}

	// Where there is only one thing to do, both keys do it
	if (!bHiding && !DoAction(EActionKey::Primary))
	{
		DoInteract();
	}
}

void AFourFacingFearCharacter::UpdateHeldBet(float DeltaSeconds)
{
	if (!bHoldingPrimary || !IsLocallyControlled())
	{
		return;
	}

	TimeToNextChip -= DeltaSeconds;
	if (TimeToNextChip > 0.0f)
	{
		return;
	}
	TimeToNextChip = 0.08f;

	// Stops with the last chip, without a message
	const AInteractiveSpot* Spot = Cast<AInteractiveSpot>(FindInteractable());
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(this);
	if (Spot && Spot->IsBetting() && PlayerInfo && PlayerInfo->GetMoney() >= 10)
	{
		DoAction(EActionKey::Primary);
	}
}

void AFourFacingFearCharacter::DoSecondary()
{
	if (!IsInMenu() && !LeaveCurrentThing())
	{
		DoAction(EActionKey::Secondary);
	}
}

void AFourFacingFearCharacter::DoAgain()
{
	DoAction(EActionKey::Again);
}

void AFourFacingFearCharacter::ServerUseAction_Implementation(AActor* Target, EActionKey Key)
{
	IInteractable* Interactable = Cast<IInteractable>(Target);
	if (CanUse(Target) && Interactable)
	{
		Interactable->UseAction(Key, this);
	}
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

void AFourFacingFearCharacter::ServerReleaseItem_Implementation(bool bThrow)
{
	if (ASalonItem* Item = ASalonItem::GetHeldBy(this))
	{
		Item->Release(bThrow);
	}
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

void AFourFacingFearCharacter::ServerPressStudioKey_Implementation(bool bLeave)
{
	if (AStudioPuzzle* Studio = AStudioPuzzle::GetUsedBy(this))
	{
		Studio->PressKey(this, bLeave);
	}
}
