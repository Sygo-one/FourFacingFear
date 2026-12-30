// Four Facing Fear

#include "HouseAmbience.h"
#include "Apparition.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FourFacingFear.h"
#include "Den/CaptivityComponent.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Puzzles/Salon/SalonPuzzle.h"
#include "Puzzles/Studio/StudioPuzzle.h"
#include "Sound/SoundAttenuation.h"
#include "Settings/FourFacingFearSettings.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"
#include "World/GreyboxRoom.h"
#include "World/Manor.h"

AHouseAmbience::AHouseAmbience()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	// Enabled in game only
	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	SetRootComponent(PostProcess);
	PostProcess->bUnbound = true;
	PostProcess->bEnabled = false;
}

AHouseAmbience* AHouseAmbience::Get(const UWorld* World)
{
	TActorIterator<AHouseAmbience> It(World);
	return It ? *It : nullptr;
}

void AHouseAmbience::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHouseAmbience, Anger);
}

void AHouseAmbience::BeginPlay()
{
	Super::BeginPlay();

	// Two of them would keep turning the lamps back on
	if (Get(GetWorld()) != this)
	{
		UE_LOG(LogFourFacingFear, Warning, TEXT("There is more than one House Ambience: '%s' does nothing."), *GetNameSafe(this));
		SetActorTickEnabled(false);
		return;
	}

	HideDaylight();
	LoadSounds();
	AApparition::LoadAssets(ApparitionAssets);

	// A fixed exposure, otherwise the camera would brighten the dark rooms
	FPostProcessSettings& Settings = PostProcess->Settings;
	Settings.bOverride_AutoExposureMethod = true;
	Settings.AutoExposureMethod = AEM_Histogram;
	Settings.bOverride_AutoExposureMinBrightness = true;
	Settings.AutoExposureMinBrightness = Darkness;
	Settings.bOverride_AutoExposureMaxBrightness = true;
	Settings.AutoExposureMaxBrightness = Darkness;
	Settings.bOverride_VignetteIntensity = true;
	Settings.VignetteIntensity = 0.8f;
	Settings.bOverride_FilmGrainIntensity = true;
	Settings.FilmGrainIntensity = 0.35f;
	Settings.bOverride_ColorSaturation = true;
	Settings.ColorSaturation = FVector4(0.7, 0.7, 0.7, 1.0);
	PostProcess->bEnabled = true;

	TimeToNextNoise = FMath::FRandRange(NoiseInterval.X, NoiseInterval.Y);
	MistakesBeforeApparition = FMath::RandRange(MistakesPerApparition.X, MistakesPerApparition.Y);
	TimeToFalseSilence = FMath::FRandRange(FalseSilenceInterval.X, FalseSilenceInterval.Y);
}

void AHouseAmbience::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HideApparition();

	if (Drone)
	{
		Drone->Stop();
	}

	Super::EndPlay(EndPlayReason);
}

void AHouseAmbience::HideDaylight()
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		for (UActorComponent* Component : It->GetComponents())
		{
			const bool bDaylight = Component
				&& (Component->IsA<UDirectionalLightComponent>()
				|| Component->IsA<USkyLightComponent>()
				|| Component->IsA<USkyAtmosphereComponent>()
				|| Component->IsA<UVolumetricCloudComponent>()
				|| Component->IsA<UExponentialHeightFogComponent>());

			if (bDaylight)
			{
				CastChecked<USceneComponent>(Component)->SetVisibility(false);
			}
		}

		// Sky dome of the default levels
		if (const AStaticMeshActor* MeshActor = Cast<AStaticMeshActor>(*It))
		{
			UStaticMeshComponent* MeshComponent = MeshActor->GetStaticMeshComponent();
			const UStaticMesh* Mesh = MeshComponent ? MeshComponent->GetStaticMesh() : nullptr;

			if (Mesh && Mesh->GetName().Contains(TEXT("SkySphere")))
			{
				MeshComponent->SetVisibility(false);
			}
		}
	}
}

void AHouseAmbience::PlayWorldSound(const UObject* WorldContext, const TCHAR* Name, const FVector& Location, float Volume)
{
	PlayWorldSound(WorldContext, LoadSound(Name), Location, Volume);
}

void AHouseAmbience::PlayWorldSound(const UObject* WorldContext, USoundWave* Sound, const FVector& Location, float Volume, float Pitch)
{
	if (Sound)
	{
		const AHouseAmbience* Ambience = Get(WorldContext->GetWorld());
		UGameplayStatics::PlaySoundAtLocation(WorldContext, Sound, Location, FRotator::ZeroRotator, Volume, Pitch, 0.0f, Ambience ? Ambience->NoiseAttenuation.Get() : nullptr);
	}
}

void AHouseAmbience::PlayWorldMusic(const UObject* WorldContext, const TCHAR* Name, const FVector& Location, float Volume)
{
	if (USoundWave* Sound = LoadSound(Name))
	{
		const AHouseAmbience* Ambience = Get(WorldContext->GetWorld());
		UAudioComponent* Music = UGameplayStatics::SpawnSoundAtLocation(WorldContext, Sound, Location, FRotator::ZeroRotator, Volume, 1.0f, 0.0f, Ambience ? Ambience->NoiseAttenuation.Get() : nullptr);
		UFourFacingFearSettings::AddMusic(Music, Volume);
	}
}

USoundWave* AHouseAmbience::LoadSound(const TCHAR* Name)
{
	const FString Path = FString::Printf(TEXT("/Game/Audio/%s.%s"), Name, Name);

	// Looking for the file each time could make the game stutter
	if (USoundWave* LoadedSound = FindObject<USoundWave>(nullptr, *Path))
	{
		return LoadedSound;
	}

	USoundWave* Sound = LoadObject<USoundWave>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);

	if (!Sound)
	{
		UE_LOG(LogFourFacingFear, Warning, TEXT("Missing sound: %s"), *Path);
	}
	return Sound;
}

void AHouseAmbience::LoadSounds()
{
	KnockSound = LoadSound(TEXT("S_Knock"));
	PowerDownSound = LoadSound(TEXT("S_PowerDown"));
	StingerSound = LoadSound(TEXT("S_Stinger"));

	// Both are needed right away when he shows up
	for (const TCHAR* Name : { TEXT("S_MomoTease"), TEXT("S_MomoAttack") })
	{
		if (USoundWave* Sound = LoadSound(Name))
		{
			ApparitionAssets.Add(Sound);
		}
	}
	DreadSound = LoadSound(TEXT("S_Dread"));

	for (const TCHAR* Name : { TEXT("S_Knock"), TEXT("S_Creak"), TEXT("S_Steps"), TEXT("S_Breath"), TEXT("S_Distant") })
	{
		if (USoundWave* Sound = LoadSound(Name))
		{
			NoiseSounds.Add(Sound);
		}
	}

	NoiseAttenuation = NewObject<USoundAttenuation>(this);
	NoiseAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	NoiseAttenuation->Attenuation.AttenuationShapeExtents = FVector(200.0, 0.0, 0.0);
	NoiseAttenuation->Attenuation.FalloffDistance = 1600.0f;

	if (USoundWave* DroneSound = LoadSound(TEXT("S_Drone")))
	{
		DroneSound->bLooping = true;

		// Otherwise the engine would stop it for good during the silences
		DroneSound->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
		Drone = UGameplayStatics::SpawnSound2D(this, DroneSound, DroneVolume, 1.0f, 0.0f, nullptr, false, false);
	}
}

void AHouseAmbience::ReactToMistake()
{
	if (!HasAuthority())
	{
		return;
	}

	Anger = FMath::Min(1.0f, Anger + AngerPerMistake);
	++NumMistakes;
	--MistakesBeforeApparition;

	EHouseReaction NewReaction = EHouseReaction::LightsOut;
	AFourFacingFearCharacter* NewVictim = nullptr;
	if (NumMistakes == 1)
	{
		NewReaction = EHouseReaction::Flicker;
	}
	else if (MistakesBeforeApparition <= 0)
	{
		// Someone is taken every time
		UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
		NewVictim = Captivity ? Captivity->PickVictim() : nullptr;
		if (NewVictim)
		{
			NewReaction = EHouseReaction::Apparition;
			GetWorldTimerManager().SetTimer(VictimTimerHandle, this, &AHouseAmbience::TakeVictim, 4.2f, false);
		}
		MistakesBeforeApparition = FMath::RandRange(MistakesPerApparition.X, MistakesPerApparition.Y);
	}

	const bool bNewMomo = NewReaction == EHouseReaction::Apparition && bMomoNext;
	if (NewReaction == EHouseReaction::Apparition)
	{
		bMomoNext = !bMomoNext;
	}
	MulticastReact(NewReaction, NewVictim, bNewMomo);
}

void AHouseAmbience::Catch(AFourFacingFearCharacter* Player)
{
	if (HasAuthority() && Player)
	{
		MulticastReact(EHouseReaction::Caught, Player, false);
		GetWorldTimerManager().SetTimer(VictimTimerHandle, this, &AHouseAmbience::TakeVictim, 1.0f, false);
	}
}

void AHouseAmbience::StartBlackout()
{
	if (HasAuthority())
	{
		MulticastReact(EHouseReaction::Blackout, nullptr, false);
	}
}

void AHouseAmbience::StartLocalBlackout(float Duration)
{
	// The other reactions are already dark enough
	if (Reaction == EHouseReaction::None || Reaction == EHouseReaction::Silence || Reaction == EHouseReaction::Blackout)
	{
		Reaction = EHouseReaction::Blackout;
		ReactionTime = 0.0f;
		BlackoutDuration = Duration;
	}
}

bool AHouseAmbience::ScareLocalPlayer()
{
	APawn* Pawn = GetLocalPawn();
	if (!Pawn || !IsLocalPlayerHome())
	{
		return false;
	}

	HideApparition();
	Victim = Pawn;
	Reaction = EHouseReaction::Caught;
	ReactionTime = 0.0f;
	bApparitionDone = false;
	bMomo = FMath::RandBool();
	return true;
}

void AHouseAmbience::TakeVictim()
{
	if (UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld()))
	{
		Captivity->TakePlayer(Cast<AFourFacingFearCharacter>(Victim.Get()), TEXT("YOU HAVE BEEN TAKEN."));
	}
}

void AHouseAmbience::UpdateFalseSilence(float DeltaSeconds)
{
	TimeToFalseSilence -= DeltaSeconds;
	if (TimeToFalseSilence <= 0.0f && Reaction == EHouseReaction::None)
	{
		TimeToFalseSilence = FMath::FRandRange(FalseSilenceInterval.X, FalseSilenceInterval.Y);
		MulticastReact(EHouseReaction::Silence, nullptr, false);
	}
}

bool AHouseAmbience::IsSilent() const
{
	return Reaction == EHouseReaction::Silence || (Reaction == EHouseReaction::Apparition && ReactionTime < 6.0f)
		|| (Reaction == EHouseReaction::Caught && ReactionTime < 3.0f);
}

void AHouseAmbience::MulticastReact_Implementation(EHouseReaction NewReaction, APawn* NewVictim, bool bNewMomo)
{
	if (NewReaction == EHouseReaction::Apparition || NewReaction == EHouseReaction::Caught)
	{
		Victim = NewVictim;
	}
	if (!IsLocalPlayerHome())
	{
		return;
	}

	// Never hides the creature that is taking someone
	if (NewReaction == EHouseReaction::Blackout && (Reaction == EHouseReaction::Caught || Reaction == EHouseReaction::Apparition))
	{
		return;
	}

	HideApparition();

	Reaction = NewReaction;
	ReactionTime = 0.0f;
	BlackoutDuration = 2.0f;
	bApparitionDone = false;
	bMomo = bNewMomo;
	bMomoHeard = false;

	// An apparition gives no warning, except for the silence
	USoundWave* Sound = nullptr;
	if (Reaction == EHouseReaction::Flicker)
	{
		Sound = KnockSound;
	}
	else if (Reaction == EHouseReaction::LightsOut || Reaction == EHouseReaction::Blackout)
	{
		Sound = PowerDownSound;
	}

	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound, 0.8f);
	}
}

void AHouseAmbience::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Nothing of this happens in the den or in the burrow
	const EPlayerPlace LocalPlace = AFourFacingFearPlayerState::GetLocalPlace(GetWorld());
	if (LocalPlace != EPlayerPlace::House && Reaction != EHouseReaction::None)
	{
		HideApparition();
		Reaction = EHouseReaction::None;
	}

	// The den is ugly, but not as grey as the house
	const float Saturation = FMath::FInterpTo(static_cast<float>(PostProcess->Settings.ColorSaturation.X), LocalPlace == EPlayerPlace::Den ? 1.0f : 0.7f, DeltaSeconds, 2.0f);
	PostProcess->Settings.ColorSaturation = FVector4(Saturation, Saturation, Saturation, 1.0);

	float Lamps = 1.0f;
	float Flashlights = 1.0f;
	UpdateReaction(DeltaSeconds, Lamps, Flashlights);

	// The lamps are never perfectly steady, and get weaker as the house gets angry
	const float Unsteadiness = 0.9f + 0.1f * FMath::PerlinNoise1D(GetWorld()->GetTimeSeconds() * 2.0f);
	Lamps *= Unsteadiness * FMath::Lerp(1.0f, 0.3f, Anger);

	for (TActorIterator<AGreyboxRoom> It(GetWorld()); It; ++It)
	{
		It->SetLampMultiplier(Lamps);
	}
	for (TActorIterator<AManor> It(GetWorld()); It; ++It)
	{
		It->SetLampMultiplier(Lamps);
	}
	for (TActorIterator<AStudioPuzzle> It(GetWorld()); It; ++It)
	{
		It->SetLampMultiplier(Lamps);
	}
	for (TActorIterator<ASalonPuzzle> It(GetWorld()); It; ++It)
	{
		It->SetLampMultiplier(Lamps);
	}
	for (TActorIterator<AFourFacingFearCharacter> It(GetWorld()); It; ++It)
	{
		It->SetFlashlightMultiplier(Flashlights);
	}

	if (Drone)
	{
		DroneFade = IsSilent()
			? FMath::FInterpConstantTo(DroneFade, 0.0f, DeltaSeconds, 6.0f)
			: FMath::FInterpConstantTo(DroneFade, LocalPlace == EPlayerPlace::Den ? 0.12f : 1.0f, DeltaSeconds, 0.25f);

		Drone->SetVolumeMultiplier(DroneVolume * (1.0f + Anger) * DroneFade);
	}

	if (!IsSilent() && LocalPlace != EPlayerPlace::Den)
	{
		UpdateRandomNoises(DeltaSeconds);
	}
	if (HasAuthority())
	{
		UpdateFalseSilence(DeltaSeconds);
	}
}

void AHouseAmbience::UpdateReaction(float DeltaSeconds, float& OutLamps, float& OutFlashlights)
{
	if (Reaction == EHouseReaction::None)
	{
		return;
	}

	ReactionTime += DeltaSeconds;
	const float Time = ReactionTime;

	// Smooth on purpose: no fast strobing
	const float Flicker = FMath::SmoothStep(-0.25f, 0.25f, FMath::PerlinNoise1D(GetWorld()->GetTimeSeconds() * 3.0f));

	switch (Reaction)
	{
	case EHouseReaction::Flicker:
		OutLamps = Flicker;
		if (Time >= 3.0f)
		{
			Reaction = EHouseReaction::None;
		}
		break;

	case EHouseReaction::LightsOut:
		OutLamps = FMath::Clamp(Time - 9.0f, 0.0f, 1.0f);
		OutFlashlights = Time < 1.0f ? Flicker : FMath::Clamp((Time - 5.0f) * 2.0f, 0.0f, 1.0f);
		if (Time >= 10.0f)
		{
			Reaction = EHouseReaction::None;
		}
		break;

	case EHouseReaction::Apparition:
		// The drone has stopped, but the lights stay on: long enough to notice the silence
		if (Time < 2.2f)
		{
			break;
		}

		OutLamps = FMath::Clamp(Time - 9.0f, 0.0f, 1.0f);
		if (Time < 3.4f)
		{
			OutFlashlights = 0.0f;

			// A small meow in the dark, then someone starts an engine
			if (bMomo && !bMomoHeard)
			{
				bMomoHeard = true;
				if (Victim.IsValid())
				{
					PlayWorldSound(this, TEXT("S_MomoTease"), Victim->GetActorLocation() + Victim->GetActorForwardVector() * 170.0);
				}
			}
		}
		else if (Time < 4.4f)
		{
			if (!bApparitionDone)
			{
				bApparitionDone = true;
				ShowApparition();
			}
			// Everyone else stays in the dark
			OutFlashlights = Apparition ? Apparition->GetFlashlightMultiplier() : 0.0f;
		}
		else
		{
			HideApparition();
			OutFlashlights = FMath::Clamp((Time - 6.0f) * 2.0f, 0.0f, 1.0f);
		}

		if (Time >= 10.0f)
		{
			Reaction = EHouseReaction::None;
		}
		break;

	case EHouseReaction::Caught:
		if (!bApparitionDone)
		{
			bApparitionDone = true;
			ShowApparition();
		}

		// Only the victim is in the dark, until they wake up somewhere else
		if (GetLocalPawn() == Victim.Get())
		{
			OutFlashlights = Apparition && Time < 1.0f ? Apparition->GetFlashlightMultiplier() : 0.0f;
		}
		if (Time >= 1.4f)
		{
			HideApparition();
		}
		if (Time >= 3.0f)
		{
			Reaction = EHouseReaction::None;
		}
		break;

	case EHouseReaction::Blackout:
		OutLamps = 0.0f;
		OutFlashlights = 0.0f;
		if (Time >= BlackoutDuration)
		{
			Reaction = EHouseReaction::None;
		}
		break;

	case EHouseReaction::Silence:
		if (Time >= 5.0f)
		{
			Reaction = EHouseReaction::None;
		}
		break;

	default:
		break;
	}
}

bool AHouseAmbience::IsLocalPlayerHome() const
{
	return AFourFacingFearPlayerState::GetLocalPlace(GetWorld()) == EPlayerPlace::House;
}

APawn* AHouseAmbience::GetLocalPawn() const
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	return PlayerController ? PlayerController->GetPawn() : nullptr;
}

EApparitionFigure AHouseAmbience::GetFigure() const
{
	return bMomo ? EApparitionFigure::Momo : EApparitionFigure::Monster;
}

void AHouseAmbience::ShowApparition()
{
	USoundWave* AttackSound = bMomo ? AApparition::LoadAttackSound(GetFigure()) : StingerSound.Get();

	APawn* Pawn = GetLocalPawn();
	if (!Pawn)
	{
		return;
	}

	// The others only hear the scream, and find out when the light is back
	if (Pawn != Victim.Get())
	{
		if (Victim.IsValid())
		{
			PlayWorldSound(this, AttackSound, Victim->GetActorLocation());
		}
		if (DreadSound)
		{
			UGameplayStatics::PlaySound2D(this, DreadSound, 0.5f);
		}
		return;
	}

	// Right in front of the player, as far as the wall allows
	const FVector ViewLocation = Pawn->GetPawnViewLocation();
	const FVector Forward = FRotator(0.0, Pawn->GetBaseAimRotation().Yaw, 0.0).Vector();

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ApparitionTrace), false, Pawn);
	FHitResult Hit;
	double Distance = 200.0;
	if (GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, ViewLocation + Forward * 240.0, ECC_Visibility, QueryParams))
	{
		Distance = FMath::Clamp(Hit.Distance - 40.0, 70.0, 200.0);
	}

	FVector Location = ViewLocation + Forward * Distance;
	Location.Z = Pawn->GetActorLocation().Z - Pawn->GetDefaultHalfHeight();

	Apparition = AApparition::Spawn(GetWorld(), GetFigure(), Location, (-Forward).Rotation());

	if (AttackSound)
	{
		UGameplayStatics::PlaySound2D(this, AttackSound);
	}
	if (DreadSound)
	{
		UGameplayStatics::PlaySound2D(this, DreadSound, 0.7f);
	}
}

void AHouseAmbience::HideApparition()
{
	if (Apparition)
	{
		Apparition->Destroy();
		Apparition = nullptr;
	}
}

void AHouseAmbience::UpdateRandomNoises(float DeltaSeconds)
{
	TimeToNextNoise -= DeltaSeconds;
	if (TimeToNextNoise > 0.0f)
	{
		return;
	}
	TimeToNextNoise = FMath::FRandRange(NoiseInterval.X, NoiseInterval.Y);

	// Not synchronized: only one player hears it, and has to convince the others
	const APawn* Pawn = GetLocalPawn();
	if (Pawn && !NoiseSounds.IsEmpty())
	{
		const FVector Direction = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector();
		USoundWave* Sound = NoiseSounds[FMath::RandHelper(NoiseSounds.Num())];
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Pawn->GetActorLocation() + Direction * 600.0, FRotator::ZeroRotator, 0.8f, FMath::FRandRange(0.9f, 1.1f), 0.0f, NoiseAttenuation);
	}
}
