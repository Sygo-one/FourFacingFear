// Four Facing Fear

#include "ProximityVoiceComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "FourFacingFearGameState.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/VoiceInterface.h"
#include "Misc/ConfigCacheIni.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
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
	PrimaryComponentTick.TickInterval = 0.1f;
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

	RadioAttenuation = NewObject<USoundAttenuation>(this);

	FSoundAttenuationSettings& Radio = RadioAttenuation->Attenuation;
	Radio.bAttenuate = false;
	Radio.bSpatialize = false;
	Radio.bAttenuateWithLPF = true;
	Radio.AbsorptionMethod = EAirAbsorptionMethod::Linear;
	Radio.LPFRadiusMin = 0.0f;
	Radio.LPFRadiusMax = 1.0f;
	Radio.LPFFrequencyAtMin = 3200.0f;
	Radio.LPFFrequencyAtMax = 3200.0f;
	Radio.HPFFrequencyAtMin = 450.0f;
	Radio.HPFFrequencyAtMax = 450.0f;

	LobbyAttenuation = NewObject<USoundAttenuation>(this);
	LobbyAttenuation->Attenuation.bAttenuate = false;
	LobbyAttenuation->Attenuation.bSpatialize = false;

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
	if (ChooseAttenuation() != AppliedAttenuation)
	{
		ApplyAttenuation();
	}
}

void UProximityVoiceComponent::OnTalkingBegin(UAudioComponent* AudioComponent)
{
	Super::OnTalkingBegin(AudioComponent);

	VoiceAudio = AudioComponent;
	ApplyVolume();
	ApplyAttenuation();
}

bool UProximityVoiceComponent::IsHeardOnRadio() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Pawn);
	if (!PlayerInfo || !PlayerInfo->IsOnRadio())
	{
		return false;
	}

	// Two players who are side by side hear each other directly
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* LocalPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	return !LocalPawn || FVector::Dist(LocalPawn->GetActorLocation(), Pawn->GetActorLocation()) > FullVolumeDistance;
}

USoundAttenuation* UProximityVoiceComponent::ChooseAttenuation() const
{
	const AFourFacingFearGameState* EscapeState = GetWorld()->GetGameState<AFourFacingFearGameState>();
	if (EscapeState && EscapeState->GetPhase() == EEscapePhase::WaitingToStart)
	{
		return LobbyAttenuation;
	}
	return IsHeardOnRadio() ? RadioAttenuation : VoiceAttenuation;
}

void UProximityVoiceComponent::ApplyAttenuation()
{
	AppliedAttenuation = ChooseAttenuation();

	UAudioComponent* AudioComponent = VoiceAudio.Get();
	if (AudioComponent && AppliedAttenuation)
	{
		AudioComponent->AdjustAttenuation(AppliedAttenuation->Attenuation);
	}
}

bool UProximityVoiceComponent::IsTalking(const APlayerState& PlayerState)
{
	const IOnlineSubsystem* OnlineSubsystem = Online::GetSubsystem(PlayerState.GetWorld());
	const IOnlineVoicePtr Voice = OnlineSubsystem ? OnlineSubsystem->GetVoiceInterface() : nullptr;
	if (!Voice.IsValid() || !PlayerState.GetUniqueId().IsValid())
	{
		return false;
	}

	const APlayerController* PlayerController = PlayerState.GetPlayerController();
	return PlayerController && PlayerController->IsLocalController()
		? Voice->IsLocalPlayerTalking(0)
		: Voice->IsRemotePlayerTalking(*PlayerState.GetUniqueId());
}

void UProximityVoiceComponent::ApplyVolume() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	UAudioComponent* AudioComponent = VoiceAudio.Get();

	if (Pawn && AudioComponent)
	{
		const float Volume = VoiceBoost * GetPlayerVolume(Pawn->GetPlayerState());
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
