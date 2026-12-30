// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HouseAmbience.generated.h"

class AApparition;
class AFourFacingFearCharacter;
class UAudioComponent;
class UPostProcessComponent;
class USoundAttenuation;
class USoundWave;
enum class EApparitionFigure : uint8;

/** How the house answers a mistake, from the softest to the scariest */
UENUM()
enum class EHouseReaction : uint8
{
	None,
	Flicker,
	LightsOut,
	Apparition,

	/** The drone stops, and nothing happens. Teaches the players to fear the silence */
	Silence,

	/** A creature got a player: no warning at all */
	Caught,

	/** Everything goes dark for a moment, then nothing happens */
	Blackout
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

	/** Same thing, but follows the volume of the music */
	static void PlayWorldMusic(const UObject* WorldContext, const TCHAR* Name, const FVector& Location, float Volume);

	/** Loads a sound of the Audio folder, or returns null with a warning */
	static USoundWave* LoadSound(const TCHAR* Name);

	/** From 0 to 1 */
	float GetAnger() const { return Anger; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Makes the house angrier and picks a reaction (server only) */
	void ReactToMistake();

	/** The monster jumps on a player and takes them to the boar (server only) */
	void Catch(AFourFacingFearCharacter* Player);

	/** Turns off the lamps and the flashlights for two seconds (server only) */
	void StartBlackout();

	/** Same thing for this machine only, without a sound and for as long as needed */
	void StartLocalBlackout(float Duration);

	/** The monster jumps at the player of this machine, without taking them. Only in the house, false anywhere else */
	bool ScareLocalPlayer();

	/** True while everything is dark on this machine */
	bool IsBlackout() const { return Reaction == EHouseReaction::Blackout; }

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Every player of the house sees and hears the reaction. The victim is only used by the apparition */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastReact(EHouseReaction NewReaction, APawn* NewVictim, bool bNewMomo);

	/** The monster leaves with the victim (server only) */
	void TakeVictim();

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
	EApparitionFigure GetFigure() const;
	void HideApparition();

	APawn* GetLocalPawn() const;

	/** True if the player of this machine is in the house */
	bool IsLocalPlayerHome() const;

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
	FIntPoint MistakesPerApparition = FIntPoint(2, 4);

	/** Shortest and longest time between two silences that lead to nothing, in seconds */
	UPROPERTY(EditAnywhere, Category="Ambience")
	FVector2D FalseSilenceInterval = FVector2D(150.0, 300.0);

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

	/** Kept in memory from the start */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> ApparitionAssets;

	EHouseReaction Reaction = EHouseReaction::None;
	float ReactionTime = 0.0f;
	bool bApparitionDone = false;

	/** The cat comes instead of the monster, and cannot help making some noise in the dark */
	bool bMomo = false;
	bool bMomoHeard = false;
	float BlackoutDuration = 1.0f;
	float TimeToNextNoise = 0.0f;

	/** From 0 to 1, cut quickly and brought back slowly */
	float DroneFade = 1.0f;

	/** Player that the monster is after */
	TWeakObjectPtr<APawn> Victim;

	/** Server only */
	FTimerHandle VictimTimerHandle;
	int32 NumMistakes = 0;
	int32 MistakesBeforeApparition = 0;

	/** They take turns */
	bool bMomoNext = true;
	float TimeToFalseSilence = 0.0f;
};
