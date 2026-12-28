// Four Facing Fear

#include "ProximityVoiceComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundAttenuation.h"

namespace FourFacingFearVolume
{
	const TCHAR* ConfigSection = TEXT("FourFacingFear.PlayerVolumes");
}

UProximityVoiceComponent::UProximityVoiceComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Registers the voice once the player state is known, and keeps the volume up to date
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f;
}

void UProximityVoiceComponent::BeginPlay()
{
	Super::BeginPlay();

	// The engine keeps one list of voices per process, which play in editor windows would share
	if (GetWorld()->WorldType == EWorldType::PIE)
	{
		SetComponentTickEnabled(false);
		return;
	}

	VoiceAttenuation = NewObject<USoundAttenuation>(this);

	FSoundAttenuationSettings& Attenuation = VoiceAttenuation->Attenuation;
	Attenuation.bAttenuate = true;
	Attenuation.bSpatialize = true;
	Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::Linear;
	Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	Attenuation.AttenuationShapeExtents = FVector(FullVolumeDistance, 0.0f, 0.0f);
	Attenuation.FalloffDistance = FMath::Max(1.0f, MaxHearingDistance - FullVolumeDistance);
	Attenuation.bEnableOcclusion = true;
	Attenuation.OcclusionTraceChannel = ECC_Visibility;
	Attenuation.OcclusionVolumeAttenuation = OccludedVolume;
	Attenuation.OcclusionLowPassFilterFrequency = OccludedFrequency;
	Attenuation.OcclusionInterpolationTime = 0.2f;

	Settings.ComponentToAttachTo = GetOwner()->GetRootComponent();
	Settings.AttenuationSettings = VoiceAttenuation;
}

void UProximityVoiceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Never leave a dangling voice behind when the level changes
	if (RegisteredId.IsValid() && UVOIPStatics::GetVOIPTalkerForPlayer(RegisteredId) == this)
	{
		UVOIPStatics::ResetPlayerVoiceTalker(RegisteredId);
	}

	Super::EndPlay(EndPlayReason);
}

void UProximityVoiceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerState* PlayerState = Pawn ? Pawn->GetPlayerState() : nullptr;

	if (PlayerState && PlayerState->GetUniqueId().IsValid()
		&& UVOIPStatics::GetVOIPTalkerForPlayer(PlayerState->GetUniqueId()) != this)
	{
		RegisterWithPlayerState(PlayerState);
		RegisteredId = PlayerState->GetUniqueId();
	}

	ApplyVolume();
}

void UProximityVoiceComponent::OnTalkingBegin(UAudioComponent* AudioComponent)
{
	Super::OnTalkingBegin(AudioComponent);

	VoiceAudio = AudioComponent;
	ApplyVolume();
}

void UProximityVoiceComponent::ApplyVolume() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	UAudioComponent* AudioComponent = VoiceAudio.Get();

	if (Pawn && AudioComponent)
	{
		const float Volume = GetPlayerVolume(Pawn->GetPlayerState());
		if (!FMath::IsNearlyEqual(AudioComponent->VolumeMultiplier, Volume))
		{
			AudioComponent->SetVolumeMultiplier(Volume);
		}
	}
}

float UProximityVoiceComponent::GetPlayerVolume(const APlayerState* PlayerState)
{
	float Volume = 1.0f;
	if (PlayerState && PlayerState->GetUniqueId().IsValid())
	{
		GConfig->GetFloat(FourFacingFearVolume::ConfigSection, *PlayerState->GetUniqueId()->ToString(), Volume, GGameUserSettingsIni);
	}
	return FMath::Clamp(Volume, 0.0f, MaxPlayerVolume);
}

void UProximityVoiceComponent::SetPlayerVolume(const APlayerState* PlayerState, float Volume)
{
	if (!PlayerState || !PlayerState->GetUniqueId().IsValid())
	{
		return;
	}

	GConfig->SetFloat(FourFacingFearVolume::ConfigSection, *PlayerState->GetUniqueId()->ToString(), FMath::Clamp(Volume, 0.0f, MaxPlayerVolume), GGameUserSettingsIni);

	const APawn* Pawn = PlayerState->GetPawn();
	if (const UProximityVoiceComponent* Voice = Pawn ? Pawn->FindComponentByClass<UProximityVoiceComponent>() : nullptr)
	{
		Voice->ApplyVolume();
	}
}
