// Four Facing Fear

#include "SpyScreen.h"
#include "Boar.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "CaptivityComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Horror/Apparition.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"

namespace FourFacingFearSpyScreen
{
	/** Camera behind the teammate, from their head */
	constexpr double Distance = 190.0;
	constexpr double SideOffset = 38.0;
	constexpr double HeadHeight = 62.0;
	constexpr double ProbeRadius = 14.0;

	/** The first change of the text, then each one lasts longer */
	constexpr float FirstChange = 0.07f;
	constexpr float ChangeGrowth = 1.17f;
}

ASpyScreen::ASpyScreen()
{
	PrimaryActorTick.bCanEverTick = true;

	AddMesh(TEXT("Television"), TEXT("SpyScreen"));

	UPointLightComponent* Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(DenRoot);
	Glow->SetRelativeLocation(FVector(60.0, -9.0, 106.0));
	Glow->SetMobility(EComponentMobility::Movable);
	Glow->IntensityUnits = ELightUnits::Candelas;
	Glow->SetIntensity(1.2f);
	Glow->SetAttenuationRadius(260.0f);
	Glow->SetLightColor(FLinearColor(0.45f, 0.7f, 1.0f));
	Glow->SetCastShadows(false);
}

void ASpyScreen::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ASpyScreen, Viewers);
}

void ASpyScreen::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		WatchSpot = AInteractiveSpot::SpawnOn(this, FVector(26.0, 0.0, 106.0), FVector(16.0, 100.0, 76.0), FString());
		WatchSpot->OnUsed.AddUObject(this, &ASpyScreen::HandleWatch);
	}
}

ASpyScreen* ASpyScreen::GetUsedBy(const AFourFacingFearCharacter* Player)
{
	ASpyScreen* Screen = Player ? Find<ASpyScreen>(Player->GetWorld()) : nullptr;
	return Screen && Screen->IsWatchedBy(Player) ? Screen : nullptr;
}

bool ASpyScreen::IsWatchedBy(const AFourFacingFearCharacter* Player) const
{
	return Player && Viewers.ContainsByPredicate([Player](const TObjectPtr<AFourFacingFearCharacter>& Viewer)
	{
		return Viewer.Get() == Player;
	});
}

TArray<AFourFacingFearCharacter*> ASpyScreen::GetTeammates() const
{
	TArray<AFourFacingFearCharacter*> Teammates;
	if (const AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		for (const APlayerState* PlayerState : GameState->PlayerArray)
		{
			const AFourFacingFearPlayerState* PlayerInfo = Cast<AFourFacingFearPlayerState>(PlayerState);
			AFourFacingFearCharacter* Character = PlayerInfo ? Cast<AFourFacingFearCharacter>(PlayerInfo->GetPawn()) : nullptr;
			if (Character && PlayerInfo->GetPlace() != EPlayerPlace::Den)
			{
				Teammates.Add(Character);
			}
		}
	}
	return Teammates;
}

void ASpyScreen::HandleWatch(AInteractiveSpot* Spot, APawn* Player)
{
	AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(Player);
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Player);
	if (Character && PlayerInfo && PlayerInfo->GetPlace() == EPlayerPlace::Den && !GetTeammates().IsEmpty())
	{
		Viewers.AddUnique(Character);
		ForceNetUpdate();
	}
}

void ASpyScreen::StopWatching(AFourFacingFearCharacter* Player)
{
	// Nobody runs away from a bet
	if (HasAuthority() && !(bGambling && Gambler == Player))
	{
		Viewers.Remove(Player);
		ForceNetUpdate();
	}
}

void ASpyScreen::Gamble(AFourFacingFearCharacter* Player, AFourFacingFearCharacter* Target)
{
	if (!HasAuthority() || !IsWatchedBy(Player) || !GetTeammates().Contains(Target))
	{
		return;
	}
	if (bGambling)
	{
		Warn(Player, TEXT("SOMEONE IS ALREADY PLAYING."));
		return;
	}

	bGambling = true;
	bServerWin = FMath::RandBool();
	Gambler = Player;
	GambleTarget = Target;
	MulticastGamble(Player, Target, bServerWin);
	GetWorldTimerManager().SetTimer(GambleTimerHandle, this, &ASpyScreen::FinishGamble, GambleDuration + ResultDuration, false);
}

void ASpyScreen::FinishGamble()
{
	bGambling = false;

	AFourFacingFearCharacter* Player = Gambler.Get();
	AFourFacingFearCharacter* Target = GambleTarget.Get();
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Player);
	const AFourFacingFearPlayerState* TargetInfo = AFourFacingFearPlayerState::Get(Target);
	UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	ABoar* Boar = Find<ABoar>(GetWorld());

	// The rescuers may have arrived in the meantime
	if (!PlayerInfo || !Captivity || PlayerInfo->GetPlace() != EPlayerPlace::Den)
	{
		return;
	}

	if (bServerWin)
	{
		Captivity->ReleasePlayer(Player, TEXT("LUCKY YOU. THE BOAR LETS YOU GO."));
		if (Boar)
		{
			Boar->React(EBoarEmote::Angry, TEXT("WHAT?! Best of three!"));
		}
	}
	else if (TargetInfo && TargetInfo->GetPlace() != EPlayerPlace::Den)
	{
		Captivity->TakePlayer(Target, FString::Printf(TEXT("%s PLAYED YOU AT DOUBLE OR NOTHING. AND LOST."), *PlayerInfo->GetPlayerName()));
		if (Boar)
		{
			Boar->React(EBoarEmote::Laugh, FString::Printf(TEXT("%s! Come in, there is room for everyone!"), *TargetInfo->GetPlayerName()));
		}
	}
}

void ASpyScreen::MulticastGamble_Implementation(AFourFacingFearCharacter* Player, AFourFacingFearCharacter* Target, bool bWin)
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	AFourFacingFearCharacter* LocalCharacter = PlayerController ? Cast<AFourFacingFearCharacter>(PlayerController->GetPawn()) : nullptr;
	if (!LocalCharacter)
	{
		return;
	}

	// The teammate suspects nothing
	const bool bSees = LocalCharacter == Player || (IsWatchedBy(LocalCharacter) && GetLocalTarget() == Target);
	if (bSees)
	{
		GambleAge = 0.0f;
		bGambleWon = bWin;
		if (USoundWave* Sound = AHouseAmbience::LoadSound(TEXT("S_DrumRoll")))
		{
			UGameplayStatics::PlaySound2D(this, Sound, 0.8f);
		}
	}
	bScreamerPending = !bWin && (bSees || LocalCharacter == Target);
	ScreamerAge = -GambleDuration;
}

bool ASpyScreen::IsHesitatingOnWin() const
{
	// Slower and slower. The last one is the result
	float Age = GambleAge;
	float Length = FourFacingFearSpyScreen::FirstChange;
	int32 NumChanges = 0;
	while (Age >= Length)
	{
		Age -= Length;
		Length *= FourFacingFearSpyScreen::ChangeGrowth;
		++NumChanges;
	}
	return NumChanges % 2 == 0;
}

void ASpyScreen::ShowScreamer()
{
	// In the house, the lights and the flashlight go with it
	AHouseAmbience* Ambience = AHouseAmbience::Get(GetWorld());
	if (Ambience && Ambience->ScareLocalPlayer())
	{
		return;
	}

	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!PlayerController)
	{
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector Forward = FRotator(0.0, ViewRotation.Yaw, 0.0).Vector();

	// The eyes of the monster are at the height of the camera
	const EApparitionFigure Figure = FMath::RandBool() ? EApparitionFigure::Momo : EApparitionFigure::Monster;
	Screamer = AApparition::Spawn(GetWorld(), Figure, ViewLocation + Forward * 170.0 - FVector(0.0, 0.0, AApparition::GetFaceHeight(Figure)), (-Forward).Rotation());
	for (USoundWave* Sound : { AApparition::LoadAttackSound(Figure), AHouseAmbience::LoadSound(TEXT("S_Dread")) })
	{
		if (Sound)
		{
			UGameplayStatics::PlaySound2D(this, Sound);
		}
	}
}

AFourFacingFearCharacter* ASpyScreen::GetLocalTarget() const
{
	const TArray<AFourFacingFearCharacter*> Teammates = GetTeammates();
	if (!Teammates.Contains(LocalTarget.Get()))
	{
		LocalTarget = Teammates.IsEmpty() ? nullptr : Teammates[0];
	}
	return LocalTarget.Get();
}

void ASpyScreen::ShowNextTarget()
{
	const TArray<AFourFacingFearCharacter*> Teammates = GetTeammates();
	if (Teammates.Num() > 1 && GambleAge < 0.0f)
	{
		LocalTarget = Teammates[(Teammates.IndexOfByKey(GetLocalTarget()) + 1) % Teammates.Num()];
		if (USoundWave* Sound = AHouseAmbience::LoadSound(TEXT("S_RadioOn")))
		{
			UGameplayStatics::PlaySound2D(this, Sound, 0.6f);
		}
	}
}

void ASpyScreen::GetView(float DeltaSeconds, FMinimalViewInfo& OutView)
{
	using namespace FourFacingFearSpyScreen;

	const AFourFacingFearCharacter* Target = GetLocalTarget();
	if (!Target)
	{
		return;
	}

	// Another teammate, or back at the screen: no transition
	const double Time = GetWorld()->GetTimeSeconds();
	const bool bNew = ShownTarget.Get() != Target || Time - LastViewTime > 0.5;
	LastViewTime = Time;
	ShownTarget = LocalTarget;

	const FVector Focus = Target->GetActorLocation() + FVector(0.0, 0.0, HeadHeight);
	FRotator Rotation = Target->GetBaseAimRotation();
	Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch), -45.0, 35.0);
	Rotation.Roll = 0.0;

	// Teleported players must not be followed through the whole house
	const bool bCut = bNew || FVector::DistSquared(ShownFocus, Focus) > FMath::Square(400.0);
	ShownFocus = bCut ? Focus : FMath::VInterpTo(ShownFocus, Focus, DeltaSeconds, 18.0f);
	ShownRotation = bCut ? Rotation : FMath::RInterpTo(ShownRotation, Rotation, DeltaSeconds, 10.0f);

	// Behind the shoulder, but never on the other side of a wall
	const FVector Offset = FRotationMatrix(ShownRotation).GetScaledAxis(EAxis::Y) * SideOffset - ShownRotation.Vector() * Distance;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SpyScreen), false, Target);
	for (const APlayerState* PlayerState : GetWorld()->GetGameState()->PlayerArray)
	{
		if (PlayerState && PlayerState->GetPawn())
		{
			QueryParams.AddIgnoredActor(PlayerState->GetPawn());
		}
	}
	FHitResult Hit;
	double Share = 1.0;
	if (GetWorld()->SweepSingleByChannel(Hit, ShownFocus, ShownFocus + Offset, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(ProbeRadius), QueryParams))
	{
		Share = Hit.bStartPenetrating ? 0.0 : Hit.Time;
	}
	ShownDistance = bCut || Share < ShownDistance ? Share : FMath::FInterpTo(ShownDistance, Share, static_cast<double>(DeltaSeconds), 4.0);

	OutView.Location = ShownFocus + Offset * ShownDistance;
	OutView.Rotation = ShownRotation;
	OutView.FOV = 85.0f;

	// Cheap camera: grainy, almost without colors, and it sees a little better in the dark
	FPostProcessSettings& Picture = OutView.PostProcessSettings;
	Picture.bOverride_ColorSaturation = true;
	Picture.ColorSaturation = FVector4(0.35, 0.35, 0.35, 1.0);
	Picture.bOverride_ColorGain = true;
	Picture.ColorGain = FVector4(1.25, 1.45, 1.4, 1.0);
	Picture.bOverride_VignetteIntensity = true;
	Picture.VignetteIntensity = 1.0f;
	Picture.bOverride_FilmGrainIntensity = true;
	Picture.FilmGrainIntensity = 0.8f;
	OutView.PostProcessBlendWeight = 1.0f;

	if (bCut)
	{
		if (APlayerController* PlayerController = GetWorld()->GetFirstPlayerController(); PlayerController && PlayerController->PlayerCameraManager)
		{
			PlayerController->PlayerCameraManager->SetGameCameraCutThisFrame();
		}
	}
}

void ASpyScreen::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority())
	{
		// The ones who left the den, or have nobody to watch anymore
		const bool bNobody = GetTeammates().IsEmpty();
		const int32 NumRemoved = Viewers.RemoveAll([bNobody](const TObjectPtr<AFourFacingFearCharacter>& Viewer)
		{
			const AFourFacingFearPlayerState* PlayerInfo = IsValid(Viewer) ? AFourFacingFearPlayerState::Get(Viewer) : nullptr;
			return bNobody || !PlayerInfo || PlayerInfo->GetPlace() != EPlayerPlace::Den;
		});
		if (NumRemoved > 0)
		{
			ForceNetUpdate();
		}
		WatchSpot->SetPrompt(bNobody ? TEXT("!Nobody to watch: you are all here") : TEXT("Watch your teammates"));
	}

	if (GambleAge >= 0.0f)
	{
		const bool bWasOver = IsGambleOver();
		GambleAge += DeltaSeconds;
		if (!bWasOver && IsGambleOver() && bGambleWon)
		{
			if (USoundWave* Sound = AHouseAmbience::LoadSound(TEXT("S_Win")))
			{
				UGameplayStatics::PlaySound2D(this, Sound, 0.7f);
			}
		}
		if (GambleAge >= GambleDuration + ResultDuration + 0.4f)
		{
			GambleAge = -1.0f;
		}
	}

	if (bScreamerPending || Screamer)
	{
		ScreamerAge += DeltaSeconds;
	}
	if (bScreamerPending && ScreamerAge >= 0.0f)
	{
		bScreamerPending = false;
		ScreamerAge = 0.0f;
		ShowScreamer();
	}
	if (Screamer && ScreamerAge >= ResultDuration)
	{
		Screamer->Destroy();
		Screamer = nullptr;
	}
}
