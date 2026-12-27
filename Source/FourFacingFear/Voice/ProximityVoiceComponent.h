// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/OnlineReplStructs.h"
#include "Net/VoiceConfig.h"
#include "ProximityVoiceComponent.generated.h"

class USoundAttenuation;

/**
 *  Makes the voice of a player come out of their character: it fades with distance
 *  and gets muffled by walls.
 */
UCLASS(ClassGroup=(Voice), meta=(BlueprintSpawnableComponent))
class FOURFACINGFEAR_API UProximityVoiceComponent : public UVOIPTalker
{
	GENERATED_BODY()

public:

	UProximityVoiceComponent(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:

	/** The voice is at full volume up to this distance, in cm */
	UPROPERTY(EditAnywhere, Category="Proximity", meta=(ClampMin="0"))
	float FullVolumeDistance = 300.0f;

	/** The voice cannot be heard beyond this distance, in cm */
	UPROPERTY(EditAnywhere, Category="Proximity", meta=(ClampMin="1"))
	float MaxHearingDistance = 1500.0f;

	/** Volume multiplier when something stands between the two players */
	UPROPERTY(EditAnywhere, Category="Proximity", meta=(ClampMin="0", ClampMax="1"))
	float OccludedVolume = 0.5f;

	/** The lower the frequency, the more muffled the voice is behind a wall, in Hz */
	UPROPERTY(EditAnywhere, Category="Proximity", meta=(ClampMin="20", ClampMax="20000"))
	float OccludedFrequency = 900.0f;

private:

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> VoiceAttenuation;

	FUniqueNetIdRepl RegisteredId;
};
