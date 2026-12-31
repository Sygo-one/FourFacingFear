// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "Interaction/Interactable.h"
#include "BetGame.generated.h"

class AFourFacingFearCharacter;
class AInteractiveSpot;
class APlayerState;

/**
 *  Game of the den for one player at a time: they put chips in a circle, then play for them.
 */
UCLASS(Abstract, NotPlaceable)
class FOURFACINGFEAR_API ABetGame : public ADenActor
{
	GENERATED_BODY()

public:

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual int32 GetChipsOf(const APawn* Player) const override;

	/** True from the start of a game until the table is free again */
	virtual bool IsPlaying() const { return false; }
	virtual bool IsNoisy() const override { return IsPlaying(); }

protected:

	/** A forgotten bet is given back after this long, in seconds */
	static constexpr float BetTimeout = 45.0f;

	/** Circle where the chips go. Only in a constructor */
	void AddBetCircle(const FVector& Location);

	/** Only place to look at for this game: the players bet there, then start with the interact key (server only) */
	void SpawnBetSpot(const FString& GameName, const FVector& Location, const FVector& Size);
	AInteractiveSpot* GetBetSpot() const { return BetSpot; }

	/** Interact key: starts the game. Can be used for something else once it has started (server only) */
	virtual void HandlePlay(AInteractiveSpot* Spot, APawn* Player) {}

	/** Other keys, when nobody can bet (server only) */
	virtual void HandleAction(AInteractiveSpot* Spot, APawn* Player, EActionKey Key);

	/** Seconds before the game starts: more for the first one of each player, who has to read the rules (server only) */
	float PickCountdown(const APawn* Player);

	/** The player will be able to do the same bet again. Called when a game starts (server only) */
	void RememberBet();

	/** Texts of the spots, after each change of the bet or of the state (server only) */
	virtual void RefreshPrompts();

	/** True if this player can start with their own chips. Tells them what is wrong otherwise (server only) */
	bool CanStart(APawn* Player) const;

	/** True if the player of the current game is still in the den */
	bool IsOwnerHere() const;
	AFourFacingFearCharacter* GetBetOwner() const { return BetOwner.Get(); }

	/** More chips from the player during the game. False if they cannot pay (server only) */
	bool RaiseBet(int32 Amount);

	/** Gives an amount to the player, then empties the circle (server only) */
	void FinishBet(int32 Payment);

	/** Empties the circle once the player has been paid, without forgetting who they are (server only) */
	void ClearChips();

	/** Shows the result to the player (server only) */
	void TellResult(const FString& Text, bool bGood) const;

	UFUNCTION()
	void OnRep_Bet();

	UPROPERTY()
	FChipPile BetPile;

	UPROPERTY(ReplicatedUsing=OnRep_Bet)
	int32 Bet = 0;

private:

	/** Puts the same bet, and starts right away */
	void BetAgain(APawn* Player);

	/** 0 takes the bet back */
	void HandleBet(AInteractiveSpot* Spot, APawn* Player, int32 Amount);

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> BetSpot;

	FVector BetLocation = FVector::ZeroVector;
	FString Name;
	TWeakObjectPtr<AFourFacingFearCharacter> BetOwner;
	float BetAge = 0.0f;

	/** Server only */
	TMap<TWeakObjectPtr<APlayerState>, int32> LastBets;
	TSet<TWeakObjectPtr<APlayerState>> KnowTheRules;

	/** To hear the chips when there are more of them */
	int32 ShownBet = 0;
};
