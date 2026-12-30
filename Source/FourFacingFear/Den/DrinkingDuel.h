// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "BetGame.h"
#include "DrinkingDuel.generated.h"

class ABoar;
struct FMinimalViewInfo;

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

/**
 *  Three mugs against the boar: the first one who empties them all wins. Holding the key drinks, and
 *  fills the belly at the same time. A full belly burps, which wastes a lot of time. The belly gets
 *  empty when the key is released.
 *  Each mug has its own trick: nothing, hiccups, then a limit that moves.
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
	void HandleReport(const APawn* Player, float NewProgress, bool bNewDrinking, bool bBurp);

	/** The room is not as stable as it was */
	void AddSway(FMinimalViewInfo& OutView) const;

	EDrinkingState GetState() const { return State; }
	float GetCountdown() const { return FMath::Max(0.0f, CountdownDuration - StateAge); }

	/** Mugs emptied by each one, with the current one. From 0 to 3 */
	float GetPlayerProgress() const;
	float GetBoarProgress() const { return ShownBoarProgress; }

	/** Belly of the player of this machine, from 0 to 1, and how much it can take */
	float GetBelly() const { return Belly; }
	float GetBellyLimit() const;
	bool IsBurping() const { return BurpTime > 0.0f; }
	int32 GetMugIndex() const { return FMath::Min(NumMugs - 1, FMath::FloorToInt32(GetPlayerProgress())); }

	/** What is special about the current mug. Empty after a moment */
	FString GetHint() const;

protected:

	static constexpr float CountdownDuration = 5.0f;
	static constexpr float OverDuration = 3.0f;

	virtual void BeginPlay() override;
	virtual void RefreshPrompts() override;

	void HandleStart(AInteractiveSpot* Spot, APawn* Player);

	/** Everything below is for the server */
	void SetState(EDrinkingState NewState);
	void UpdateDuel(float DeltaSeconds);
	void UpdateBoar(float DeltaSeconds);
	void Finish(bool bPlayerWins);
	void LeaveTable();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastBurp();

	UFUNCTION()
	void OnRep_State();

	bool IsLocalDuel() const;

	/** The player of this machine drinks */
	void UpdateDrinking(float DeltaSeconds);
	void Report(bool bBurp);

	/** Places the mugs, the arm of the player and the boar, on every machine */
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

	UPROPERTY(ReplicatedUsing=OnRep_State)
	EDrinkingState State = EDrinkingState::Idle;

	UPROPERTY(Replicated)
	TObjectPtr<AFourFacingFearCharacter> Drinker;

	UPROPERTY(Replicated)
	float PlayerProgress = 0.0f;

	UPROPERTY(Replicated)
	bool bPlayerDrinking = false;

	UPROPERTY(Replicated)
	float BoarProgress = 0.0f;

	UPROPERTY(Replicated)
	bool bBoarDrinking = false;

private:

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> StartSpot;

	UPROPERTY(Transient)
	TObjectPtr<ABoar> Boar;

	/** Server only */
	float BoarSpeed = 0.3f;
	float TimeToBoarChange = 0.0f;

	/** Player of this machine */
	bool bHolding = false;
	bool bDrinking = false;
	float LocalProgress = 0.0f;
	float Belly = 0.0f;
	float BurpTime = 0.0f;
	float ChangeTime = 0.0f;
	float TimeToHiccup = 0.0f;
	float HiccupAge = 100.0f;
	float LimitTime = 0.0f;
	float HintAge = 100.0f;
	float TimeToReport = 0.0f;
	bool bHidesOwnArms = false;

	/** On every machine */
	float StateAge = 0.0f;
	int32 LastTick = 0;
	float ShownBoarProgress = 0.0f;
	float ShownPlayerProgress = 0.0f;
	float PlayerRaise = 0.0f;
	float BoarRaise = 0.0f;
	float PlayerGulpTime = 0.0f;
	float BoarGulpTime = 0.0f;
	int32 ShownPlayerMugs = 0;
	int32 ShownBoarMugs = 0;
};
