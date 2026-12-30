// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "BetGame.generated.h"

class AFourFacingFearCharacter;
class AInteractiveSpot;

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

protected:

	/** A forgotten bet is given back after this long, in seconds */
	static constexpr float BetTimeout = 45.0f;

	/** Circle where the chips go. Only in a constructor */
	void AddBetCircle(const FVector& Location);

	/** Lets the players bet in the circle (server only) */
	void SpawnBetSpot(const FString& Prompt);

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

	/** 0 takes the bet back */
	void HandleBet(AInteractiveSpot* Spot, APawn* Player, int32 Amount);

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> BetSpot;

	FVector BetLocation = FVector::ZeroVector;
	FString BetPrompt;
	TWeakObjectPtr<AFourFacingFearCharacter> BetOwner;
	float BetAge = 0.0f;

	/** To hear the chips when there are more of them */
	int32 ShownBet = 0;
};
