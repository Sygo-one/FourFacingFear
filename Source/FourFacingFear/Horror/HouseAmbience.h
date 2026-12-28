// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "HouseAmbience.generated.h"

class AApparition;
class UAudioComponent;
class UPostProcessComponent;
class USoundAttenuation;
class USoundWave;

/** How the house answers a mistake, from the softest to the scariest */
UENUM()
enum class EHouseReaction : uint8
{
	None,
	Flicker,
	LightsOut,
	Apparition,

	/** The drone stops, and nothing happens. Teaches the players to fear the silence */
	Silence
};

/**
 *  Mood of the house: darkness, background sounds, and reactions to the players' mistakes.
 *  Place one per level. The daylight is only removed in game, so the level stays easy to edit.
 */
UCLASS()
class FOURFACINGFEAR_API AHouseAmbience : public AActor
{
	GENERATED_BODY()

public:

	AHouseAmbience();

	/** Returns the ambience of the level, if there is one */
	static AHouseAmbience* Get(const UWorld* World);

	/** Plays a sound of the Audio folder that fades with distance, on this machine only */
	static void PlayWorldSound(const UObject* WorldContext, const TCHAR* Name, const FVector& Location, float Volume = 1.0f);
	static void PlayWorldSound(const UObject* WorldContext, USoundWave* Sound, const FVector& Location, float Volume = 1.0f, float Pitch = 1.0f);

	/** Loads a sound of the Audio folder, or returns null with a warning */
	static USoundWave* LoadSound(const TCHAR* Name);

	/** From 0 to 1 */
	float GetAnger() const { return Anger; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Makes the house angrier and picks a reaction (server only) */
	void ReactToMistake();

	/** The house notices a player who shouts, and gets closer to them each time (server only) */
	void HearShout(APawn* Shouter);

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** If a player is given, only this one sees and hears the reaction */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastReact(EHouseReaction NewReaction, APawn* OnlyFor);

	/** A knock close to the player who shouted */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastAnswerShout(FVector_NetQuantize Location);

	/** Breaks the drone from time to time (server only) */
	void UpdateFalseSilence(float DeltaSeconds);

	/** True while the house holds its breath */
	bool IsSilent() const;

	void HideDaylight();
	void LoadSounds();

	/** Updates the current reaction, and returns the brightness of the lamps and flashlights */
	void UpdateReaction(float DeltaSeconds, float& OutLamps, float& OutFlashlights);

	void UpdateRandomNoises(float DeltaSeconds);
	void ShowApparition();
	void HideApparition();

	APawn* GetLocalPawn() const;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPostProcessComponent> PostProcess;

	/** The higher the value, the darker the image */
	UPROPERTY(EditAnywhere, Category="Ambience", meta=(ClampMin="-5", ClampMax="10"))
	float Darkness = 1.0f;

	UPROPERTY(EditAnywhere, Category="Ambience", meta=(ClampMin="0", ClampMax="1"))
	float DroneVolume = 0.35f;

	/** Shortest and longest time between two background noises, in seconds */
	UPROPERTY(EditAnywhere, Category="Ambience")
	FVector2D NoiseInterval = FVector2D(25.0, 60.0);

	/** Added to the anger at each mistake. The house is at its worst at 1 */
	UPROPERTY(EditAnywhere, Category="Reactions", meta=(ClampMin="0", ClampMax="1"))
	float AngerPerMistake = 0.12f;

	/** Fewest and most mistakes between two apparitions */
	UPROPERTY(EditAnywhere, Category="Reactions")
	FIntPoint MistakesPerApparition = FIntPoint(3, 5);

	/** Shortest and longest time between two silences that lead to nothing, in seconds */
	UPROPERTY(EditAnywhere, Category="Ambience")
	FVector2D FalseSilenceInterval = FVector2D(150.0, 300.0);

	/** If false, the players can shout as much as they want */
	UPROPERTY(EditAnywhere, Category="Listening")
	bool bListensToShouts = true;

	/** Added to the attention at each shout. The shouter gets an apparition at 1 */
	UPROPERTY(EditAnywhere, Category="Listening", meta=(ClampMin="0", ClampMax="1"))
	float AttentionPerShout = 0.34f;

	/** Attention lost every second without a shout */
	UPROPERTY(EditAnywhere, Category="Listening", meta=(ClampMin="0"))
	float AttentionDecay = 0.005f;

	/** Time during which the shouts are ignored after a reaction: screaming when scared is allowed */
	UPROPERTY(EditAnywhere, Category="Listening", meta=(ClampMin="0", Units="s"))
	float ShoutCooldown = 16.0f;

	/** From 0 to 1. Dims the lamps for good and makes the drone louder */
	UPROPERTY(Replicated)
	float Anger = 0.0f;

private:

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Drone;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> NoiseAttenuation;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundWave>> NoiseSounds;

	UPROPERTY(Transient)
	TObjectPtr<USoundWave> KnockSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundWave> PowerDownSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundWave> StingerSound;

	/** Long tail that plays behind the stinger */
	UPROPERTY(Transient)
	TObjectPtr<USoundWave> DreadSound;

	UPROPERTY(Transient)
	TObjectPtr<AApparition> Apparition;

	EHouseReaction Reaction = EHouseReaction::None;
	float ReactionTime = 0.0f;
	bool bApparitionDone = false;
	float TimeToNextNoise = 0.0f;

	/** From 0 to 1, cut quickly and brought back slowly */
	float DroneFade = 1.0f;

	/** Server only */
	int32 NumMistakes = 0;
	int32 MistakesBeforeApparition = 0;
	float Attention = 0.0f;
	float LastShoutTime = 0.0f;
	float LastReactionTime = -100.0f;
	float TimeToFalseSilence = 0.0f;
};
