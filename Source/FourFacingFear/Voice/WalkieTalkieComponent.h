// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WalkieTalkieComponent.generated.h"

class APlayerState;
class UAudioComponent;

/**
 *  Walkie-talkie of the local player: the key to hold, the clicks when someone starts or stops
 *  talking, and the static when the creature of the cellar is close. It never cuts a voice.
 *  Lives in the player controller. The voices themselves are played by UProximityVoiceComponent.
 */
UCLASS()
class FOURFACINGFEAR_API UWalkieTalkieComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UWalkieTalkieComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void StartTalking() { SetTalking(true); }
	void StopTalking() { SetTalking(false); }

private:

	void SetTalking(bool bNewTalking);

	/** Clicks when another player presses or releases their key */
	void UpdateClicks();
	void UpdateStatic(float DeltaTime);

	/** From 0 to 1 */
	float GetStaticStrength() const;

	/** Volume of the static when the creature is right behind the player */
	UPROPERTY(EditDefaultsOnly, Category="Radio", meta=(ClampMin="0", ClampMax="1"))
	float StaticVolume = 0.45f;

	/** The static starts at this distance, in cm */
	UPROPERTY(EditDefaultsOnly, Category="Radio", meta=(ClampMin="1"))
	float StaticDistance = 1100.0f;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> StaticAudio;

	bool bTalking = false;
	float StaticStrength = 0.0f;

	/** Players who were on the radio during the last frame */
	TArray<TWeakObjectPtr<APlayerState>> Talkers;
};
