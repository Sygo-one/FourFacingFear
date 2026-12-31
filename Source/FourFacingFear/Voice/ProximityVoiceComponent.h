// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/OnlineReplStructs.h"
#include "Net/VoiceConfig.h"
#include "ProximityVoiceComponent.generated.h"

class APlayerState;
class UAudioComponent;
class USoundAttenuation;

/**
 *  Makes the voice of a player come out of their character: it fades with distance
 *  and gets muffled by walls. A walkie-talkie makes it heard everywhere instead.
 */
UCLASS(ClassGroup=(Voice), meta=(BlueprintSpawnableComponent))
class FOURFACINGFEAR_API UProximityVoiceComponent : public UVOIPTalker
{
	GENERATED_BODY()

public:

	UProximityVoiceComponent(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** Loudness of a player for the local player, from 0 to MaxPlayerVolume. Saved for the next games */
	static float GetPlayerVolume(const APlayerState* PlayerState);
	static void SetPlayerVolume(const APlayerState* PlayerState, float Volume);

	/** True while somebody speaks in their microphone, on this machine or on another one */
	static bool IsTalking(const APlayerState& PlayerState);

	static constexpr float MaxPlayerVolume = 2.0f;

	/** Applied to everyone, on top of the volume of each player */
	static constexpr float VoiceBoost = 1.8f;

	virtual void OnTalkingBegin(UAudioComponent* AudioComponent) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:

	/** The voice is at full volume up to this distance, in cm */
	UPROPERTY(EditAnywhere, Category="Proximity", meta=(ClampMin="0"))
	float FullVolumeDistance = 700.0f;

	/** The voice cannot be heard beyond this distance, in cm. Less than from the map of the cellar to the maze, which needs the radio */
	UPROPERTY(EditAnywhere, Category="Proximity", meta=(ClampMin="1"))
	float MaxHearingDistance = 2700.0f;

	/** Volume multiplier when something stands between the two players */
	UPROPERTY(EditAnywhere, Category="Proximity", meta=(ClampMin="0", ClampMax="1"))
	float OccludedVolume = 0.65f;

	/** The lower the frequency, the more muffled the voice is behind a wall, in Hz */
	UPROPERTY(EditAnywhere, Category="Proximity", meta=(ClampMin="20", ClampMax="20000"))
	float OccludedFrequency = 900.0f;

private:

	/** Applies the volume picked by the local player */
	void ApplyVolume() const;

	/** In the air, in the radio, or everywhere in the lobby */
	USoundAttenuation* ChooseAttenuation() const;
	void ApplyAttenuation();

	/** True if the player of this machine hears this voice in their walkie-talkie */
	bool IsHeardOnRadio() const;

	/** Plays the voice, owned by the engine */
	TWeakObjectPtr<UAudioComponent> VoiceAudio;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> VoiceAttenuation;

	/** No distance and no walls, but the sound of a cheap speaker */
	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> RadioAttenuation;

	/** The players hear each other in the lobby, wherever they will start */
	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> LobbyAttenuation;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> AppliedAttenuation;

	FUniqueNetIdRepl RegisteredId;
};
