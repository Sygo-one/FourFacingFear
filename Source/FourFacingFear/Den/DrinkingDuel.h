// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "BetGame.h"
#include "DrinkingDuel.generated.h"

class ABoar;

UENUM()
enum class EDrinkingState : uint8
{
	Idle,

	/** The rules are on the screen */
	Countdown,
	Drink,

	/** Someone has finished */
	Over
};

/** What the boar does with his own mug */
UENUM()
enum class EBoarGaze : uint8
{
	/** Head back: he sees nothing */
	Drinking,

	/** Lowers his mug: either he looks, or it was nothing */
	Suspicious,
	Looking
};

/**
 *  Three mugs against the boar, and no way to win honestly: the player pours their beer on a cactus while
 *  he drinks, and pretends to drink when he looks. He fills the mug again when he notices.
 *  The screen only tells what he does for the first mug. Then the player must watch him, he starts to have
 *  doubts for nothing, and with the last mug he does not make a sound anymore.
 *  Spawned by the table of the boar, at the same place.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API ADrinkingDuel : public ABetGame
{
	GENERATED_BODY()

public:

	static constexpr int32 NumMugs = 3;

	ADrinkingDuel();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool IsPlaying() const override { return State != EDrinkingState::Idle; }

	/** Duel that a character is playing right now, or null */
	static ADrinkingDuel* GetDuelOf(const APawn* Pawn);

	/** The player of this machine holds the jump key, or releases it */
	void SetHoldingLocally(bool bNewHolding) { bHolding = bNewHolding; }

	/** Sent by the player, who plays on their own machine so that the network delay does not matter (server only) */
	void HandleReport(const APawn* Player, float NewProgress, bool bNewPouring, bool bCaught);

	/** Stops the duel and gives the chips back (server only) */
	void Interrupt();

	EDrinkingState GetState() const { return State; }

	/** Also true during the end of the duel, while the player is already free */
	bool IsAtTable(const APawn* Pawn) const;
	EBoarGaze GetGaze() const { return Gaze; }
	float GetCountdown() const { return FMath::Max(0.0f, CountdownTime - StateAge); }

	/** Mugs emptied by each one, with the current one. From 0 to 3 */
	float GetPlayerProgress() const;
	float GetBoarProgress() const { return ShownBoarProgress; }

	/** True for a moment after the boar has noticed, for the player of this machine */
	bool IsStunned() const { return StunTime > 0.0f; }

protected:

	static constexpr float OverDuration = 1.5f;

	virtual void BeginPlay() override;
	virtual void HandlePlay(AInteractiveSpot* Spot, APawn* Player) override;

	/** Everything below is for the server */
	void SetState(EDrinkingState NewState);

	/** The player can walk again */
	void FreePlayer() const;
	void SetGaze(EBoarGaze NewGaze, float Duration);
	void UpdateDuel(float DeltaSeconds);
	void UpdateBoar(float DeltaSeconds);
	void Finish(bool bPlayerWins);
	void LeaveTable();

	UFUNCTION()
	void OnRep_State();

	UFUNCTION()
	void OnRep_Gaze();

	bool IsLocalDuel() const;

	/** The player of this machine pours */
	void UpdatePouring(float DeltaSeconds);
	void Report(bool bCaught);

	/** Places the mugs, the arm of the player, the boar and the cactus, on every machine */
	void UpdatePose(float DeltaSeconds);
	void UpdateSounds(float DeltaSeconds);

	/** Fills a mug, from 0 to 1 */
	static void ShowBeer(UStaticMeshComponent* Beer, float Level, bool bVisible);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> TrayMugs;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> PlayerMug;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> PlayerBeer;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> BoarMug;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> BoarBeer;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> PlayerGrip;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> PlayerSleeve;

	/** Gets bigger with each mug */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Cactus;

	/** Beer between the mug and the cactus */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Stream;

	UPROPERTY(ReplicatedUsing=OnRep_State)
	EDrinkingState State = EDrinkingState::Idle;

	UPROPERTY(ReplicatedUsing=OnRep_Gaze)
	EBoarGaze Gaze = EBoarGaze::Looking;

	UPROPERTY(Replicated)
	TObjectPtr<AFourFacingFearCharacter> Drinker;

	/** In seconds */
	UPROPERTY(Replicated)
	float CountdownTime = 5.0f;

	UPROPERTY(Replicated)
	float PlayerProgress = 0.0f;

	UPROPERTY(Replicated)
	bool bPlayerPouring = false;

	UPROPERTY(Replicated)
	float BoarProgress = 0.0f;

private:

	UPROPERTY(Transient)
	TObjectPtr<ABoar> Boar;

	/** Server only */
	float TimeToNextGaze = 0.0f;
	bool bFalseAlarm = false;

	/** Player of this machine */
	bool bHolding = false;
	bool bPouring = false;
	float LocalProgress = 0.0f;
	float StunTime = 0.0f;
	float ChangeTime = 0.0f;
	float TimeToReport = 0.0f;
	bool bHidesOwnArms = false;

	/** On every machine */
	float StateAge = 0.0f;
	float GazeAge = 0.0f;
	int32 LastTick = 0;
	float ShownBoarProgress = 0.0f;
	float ShownPlayerProgress = 0.0f;
	float PourWeight = 0.0f;
	float PretendWeight = 0.0f;
	float BoarRaise = 0.0f;
	float CactusSize = 1.0f;
	float PourSoundTime = 0.0f;
	float GulpSoundTime = 0.0f;
	int32 ShownPlayerMugs = 0;
	int32 ShownBoarMugs = 0;
};
