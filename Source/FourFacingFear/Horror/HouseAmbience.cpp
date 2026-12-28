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
#include "FourFacingFearCharacter.h"
#include "FourFacingFearGameState.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "World/GreyboxRoom.h"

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

	HideDaylight();
	LoadSounds();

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

USoundWave* AHouseAmbience::LoadSound(const TCHAR* Name)
{
	const FString Path = FString::Printf(TEXT("/Game/Audio/%s.%s"), Name, Name);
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
	if (NumMistakes == 1)
	{
		NewReaction = EHouseReaction::Flicker;
	}
	else if (MistakesBeforeApparition <= 0)
	{
		NewReaction = EHouseReaction::Apparition;
		MistakesBeforeApparition = FMath::RandRange(MistakesPerApparition.X, MistakesPerApparition.Y);
	}

	MulticastReact(NewReaction, nullptr);
}

void AHouseAmbience::HearShout(APawn* Shouter)
{
	const AFourFacingFearGameState* EscapeState = GetWorld()->GetGameState<AFourFacingFearGameState>();
	const float Now = GetWorld()->GetTimeSeconds();

	if (!HasAuthority() || !bListensToShouts || !Shouter || !EscapeState || !EscapeState->IsRunInProgress()
		|| Now - LastReactionTime < ShoutCooldown)
	{
		return;
	}

	Attention = FMath::Max(0.0f, Attention - (Now - LastShoutTime) * AttentionDecay) + AttentionPerShout;
	LastShoutTime = Now;
	UE_LOG(LogFourFacingFear, Log, TEXT("The house heard a shout, attention: %.2f"), Attention);

	if (Attention >= 1.0f)
	{
		// The others see nothing, and have to believe them
		Attention = 0.0f;
		MulticastReact(EHouseReaction::Apparition, Shouter);
	}
	else if (Attention >= AttentionPerShout * 1.5f)
	{
		MulticastReact(EHouseReaction::Flicker, nullptr);
	}
	else
	{
		LastReactionTime = Now;
		const FVector Direction = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector();
		MulticastAnswerShout(Shouter->GetActorLocation() + Direction * 300.0);
	}
}

void AHouseAmbience::MulticastAnswerShout_Implementation(FVector_NetQuantize Location)
{
	PlayWorldSound(this, TEXT("S_Knock"), Location);
}

void AHouseAmbience::UpdateFalseSilence(float DeltaSeconds)
{
	TimeToFalseSilence -= DeltaSeconds;
	if (TimeToFalseSilence <= 0.0f && Reaction == EHouseReaction::None)
	{
		TimeToFalseSilence = FMath::FRandRange(FalseSilenceInterval.X, FalseSilenceInterval.Y);
		MulticastReact(EHouseReaction::Silence, nullptr);
	}
}

bool AHouseAmbience::IsSilent() const
{
	return Reaction == EHouseReaction::Silence || (Reaction == EHouseReaction::Apparition && ReactionTime < 6.0f);
}

void AHouseAmbience::MulticastReact_Implementation(EHouseReaction NewReaction, APawn* OnlyFor)
{
	// Used by the server to know when to listen again
	if (NewReaction != EHouseReaction::Silence)
	{
		LastReactionTime = GetWorld()->GetTimeSeconds();
	}

	if (OnlyFor && OnlyFor != GetLocalPawn())
	{
		return;
	}

	HideApparition();

	Reaction = NewReaction;
	ReactionTime = 0.0f;
	bApparitionDone = false;

	// An apparition gives no warning, except for the silence
	USoundWave* Sound = nullptr;
	if (Reaction == EHouseReaction::Flicker)
	{
		Sound = KnockSound;
	}
	else if (Reaction == EHouseReaction::LightsOut)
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
	for (TActorIterator<AFourFacingFearCharacter> It(GetWorld()); It; ++It)
	{
		It->SetFlashlightMultiplier(Flashlights);
	}

	if (Drone)
	{
		DroneFade = IsSilent()
			? FMath::FInterpConstantTo(DroneFade, 0.0f, DeltaSeconds, 6.0f)
			: FMath::FInterpConstantTo(DroneFade, 1.0f, DeltaSeconds, 0.25f);

		Drone->SetVolumeMultiplier(DroneVolume * (1.0f + Anger) * DroneFade);
	}

	if (!IsSilent())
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
		}
		else if (Time < 4.2f)
		{
			if (!bApparitionDone)
			{
				bApparitionDone = true;
				ShowApparition();
			}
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

APawn* AHouseAmbience::GetLocalPawn() const
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	return PlayerController ? PlayerController->GetPawn() : nullptr;
}

void AHouseAmbience::ShowApparition()
{
	APawn* Pawn = GetLocalPawn();
	if (!Pawn)
	{
		return;
	}

	// Every player sees it right in front of them, as far as the wall allows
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

	Apparition = GetWorld()->SpawnActor<AApparition>(Location, (-Forward).Rotation());

	if (StingerSound)
	{
		UGameplayStatics::PlaySound2D(this, StingerSound);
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
