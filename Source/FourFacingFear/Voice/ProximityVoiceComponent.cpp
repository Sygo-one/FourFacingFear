// Four Facing Fear

#include "ProximityVoiceComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Sound/SoundAttenuation.h"

UProximityVoiceComponent::UProximityVoiceComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Only used to register the voice once the player state is known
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
}
