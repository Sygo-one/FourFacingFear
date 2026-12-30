// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "ArmWrestling.generated.h"

class ABoar;
class AFourFacingFearCharacter;
class AInteractiveSpot;

UENUM()
enum class EWrestlingState : uint8
{
	Idle,

	/** The rules are on the screen */
	Countdown,
	Fight,

	/** Someone's hand is on the table */
	Over
};

/** What the boar does during the fight. Each one has its own pose */
UENUM()
enum class EBoarMove : uint8
{
	None,

	/** Pushes hard: press when the line crosses the green zone */
	Push,

	/** Out of breath: press as fast as possible */
	Tired
};

/** How the line moves during a push. Always visible, but never expected */
UENUM()
enum class EPushRhythm : uint8
{
	Steady,
	Accelerate,
	Brake,

	/** Stops halfway, then rushes to the end */
	Hesitate,
	Count UMETA(Hidden)
};

/** How the player dealt with a move. Decided on their own machine, so that the network delay does not matter */
UENUM()
enum class EWrestlingAnswer : uint8
{
	Blocked,
	Missed,
	Pressed
};

/**
 *  Arm wrestling match against the boar, on his table. The player bets chips and doubles them
 *  if they win. The boar is as strong whatever the bet.
 *  The pushes change speed, rhythm and direction, and can come several in a row.
 *  Spawned by the table, at the same place.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API AArmWrestling : public ADenActor
{
	GENERATED_BODY()

public:

	AArmWrestling();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual int32 GetChipsOf(const APawn* Player) const override;

	/** Match that a character is playing right now, or null */
	static AArmWrestling* GetMatchOf(const APawn* Pawn);

	/** The player of this machine has pressed the jump key, the only one used during a match */
	void PressLocally();

	/** Answer sent by the player (server only) */
	void HandleAnswer(const APawn* Player, int32 MoveId, EWrestlingAnswer Answer);

	EWrestlingState GetState() const { return State; }

	/** From -1, the boar wins, to 1, the player wins */
	float GetShownBalance() const { return ShownBalance; }
	EBoarMove GetMove() const { return Move; }

	/** Place of the line on the bar, from 0 to 1, when the boar pushes. It can be asked for a moment ago, in seconds */
	float GetMoveProgress(float SecondsAgo = 0.0f) const { return GetShownProgress((MoveAge - SecondsAgo) / MoveDuration); }

	/** Part of the bar where the push can be blocked */
	FVector2D GetWindow() const;

	/** True once the player has dealt with the current move */
	bool IsAnswered() const { return bAnswered; }

	/** Seconds left before the fight */
	float GetCountdown() const { return FMath::Max(0.0f, CountdownDuration - StateAge); }

	/** Short text about the last answer. Empty after a moment */
	FString GetOutcomeText() const;
	bool IsOutcomeGood() const { return LastAnswer != EWrestlingAnswer::Missed; }

protected:

	static constexpr float CountdownDuration = 5.0f;
	static constexpr float OverDuration = 2.4f;

	/** Tolerance after the green zone, in seconds */
	static constexpr float Grace = 0.03f;

	/** Presses that were meant for the previous move */
	static constexpr float IgnoredDuration = 0.14f;

	/** A forgotten bet is given back after this long, in seconds */
	static constexpr float BetTimeout = 45.0f;

	virtual void BeginPlay() override;

	void HandleStart(AInteractiveSpot* Spot, APawn* Player);
	/** 0 takes the bet back */
	void HandleBet(AInteractiveSpot* Spot, APawn* Player, int32 Amount);
	void RefundBet();

	/** Gives the chips back if their owner has left, or does not play */
	void UpdateBet(float DeltaSeconds);
	void RefreshPrompts();

	/** Everything below is for the server */
	void SetState(EWrestlingState NewState);
	void UpdateMatch(float DeltaSeconds);
	void StartMove();
	void AddBalance(float Amount);
	void FinishMatch(bool bPlayerWins);
	void LeaveTable();
	float GetPause();

	/** Place on the bar for a part of the duration of the move */
	float GetShownProgress(float TimeAlpha) const;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastMove(EBoarMove NewMove, int32 NewMoveId, float NewDuration, FVector2D NewWindow, EPushRhythm NewRhythm, bool bNewReversed);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastOutcome(EWrestlingAnswer Answer);

	UFUNCTION()
	void OnRep_State();

	UFUNCTION()
	void OnRep_Bet();

	/** The boar strains from time to time. Not synchronized */
	void UpdateEffortSounds(float DeltaSeconds);

	/** Does nothing if the boar made another sound less than MinSilence seconds ago */
	void PlayBoarSound(const TCHAR* SoundName, float MinSilence, float Volume = 1.0f);

	/** Sends the answer of the player of this machine */
	void AnswerLocally(EWrestlingAnswer Answer);
	bool IsLocalMatch() const;

	/** Places the arms and the boar, on every machine */
	void UpdatePose(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> PlayerGrip;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> PlayerSleeve;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> BoarGrip;

	UPROPERTY()
	FChipPile BetPile;

	UPROPERTY(ReplicatedUsing=OnRep_State)
	EWrestlingState State = EWrestlingState::Idle;

	UPROPERTY(Replicated)
	TObjectPtr<AFourFacingFearCharacter> Wrestler;

	UPROPERTY(Replicated)
	float Balance = 0.0f;

	UPROPERTY(ReplicatedUsing=OnRep_Bet)
	int32 Bet = 0;

private:

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> StartSpot;

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> BetSpot;

	UPROPERTY(Transient)
	TObjectPtr<ABoar> Boar;

	/** Server only */
	TWeakObjectPtr<AFourFacingFearCharacter> BetOwner;
	float BetAge = 0.0f;
	int32 LastMoveId = 0;
	bool bMoveOpen = false;
	float TimeToNextMove = 0.0f;
	EBoarMove PreviousMove = EBoarMove::None;

	/** Pushes that follow the current one almost without a pause */
	int32 ComboLeft = 0;

	/** On every machine */
	float StateAge = 0.0f;
	EBoarMove Move = EBoarMove::None;
	int32 CurrentMoveId = 0;
	float MoveAge = 0.0f;
	float MoveDuration = 1.0f;

	/** Parts of the duration, not places on the bar: the rhythm never makes it shorter */
	FVector2D MoveWindow = FVector2D(0.6, 0.8);
	EPushRhythm MoveRhythm = EPushRhythm::Steady;

	/** The line comes from the right */
	bool bMoveReversed = false;
	float TimeToNextSound = 0.0f;
	float SilenceAge = 0.0f;
	bool bAnswered = true;
	EWrestlingAnswer LastAnswer = EWrestlingAnswer::Pressed;
	float OutcomeAge = 100.0f;
	float ShownBalance = 0.0f;
	bool bHidesOwnArms = false;
	int32 LastTick = 0;
};
