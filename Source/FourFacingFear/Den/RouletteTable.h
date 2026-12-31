// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "Interaction/Interactable.h"
#include "RouletteTable.generated.h"

class AFourFacingFearPlayerState;
class AInteractiveSpot;

UENUM()
enum class ERouletteColor : uint8
{
	Red,
	Black,
	Green,
	Count UMETA(Hidden)
};

/** What a player has put on a color. Only exists on the server */
struct FRouletteBet
{
	TWeakObjectPtr<AFourFacingFearPlayerState> Player;
	ERouletteColor Color = ERouletteColor::Red;
	int32 Amount = 0;
};

/**
 *  Roulette without numbers: nine red pockets, nine black ones and a very small green one.
 *  The chance of each pocket is its size. Several players can bet on the same spin.
 */
UCLASS()
class FOURFACINGFEAR_API ARouletteTable : public ADenActor
{
	GENERATED_BODY()

public:

	ARouletteTable();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual int32 GetChipsOf(const APawn* Player) const override;
	virtual bool IsNoisy() const override { return bSpinning; }

protected:

	static constexpr int32 NumPockets = 19;

	/** The green pocket is worth one share, and the others two */
	static constexpr int32 NumShares = 37;
	static constexpr int32 NumColors = static_cast<int32>(ERouletteColor::Count);
	static constexpr float SpinDuration = 4.4f;

	virtual void BeginPlay() override;

	static int32 PickPocket();

	/** Center of a pocket on the wheel, in degrees */
	static float GetPocketYaw(int32 PocketIndex);
	static ERouletteColor GetPocketColor(int32 PocketIndex);
	static const TCHAR* GetColorName(ERouletteColor Color);

	/** What a bet is multiplied by when it wins */
	static int32 GetPayout(ERouletteColor Color);

	/** A player can only bet on one color at a time. 0 takes everything back */
	void HandleBet(AInteractiveSpot* Spot, APawn* Player, int32 Amount);
	void HandleSpin(AInteractiveSpot* Spot, APawn* Player);
	void FinishSpin();

	/** Same amount on the same color, and spins right away */
	void HandleAction(AInteractiveSpot* Spot, APawn* Player, EActionKey Key);

	/** Gives a bet back, and removes it */
	void Refund(int32 BetIndex);

	/** Gives the bets back to the players who have left the den */
	void RefundMissingPlayers();

	/** Updates the totals written on the table, and what the spots say */
	void RefreshBets();

	UFUNCTION()
	void OnRep_Totals();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastChip(int32 ColorIndex);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastSpin(int32 NewPocket);

	/** Places the wheel and the ball */
	void UpdateWheel(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Wheel;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Ball;

	/** One per color */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UPaintedTextComponent>> PriceTexts;

	/** Chips on each color */
	UPROPERTY()
	TArray<FChipPile> Piles;

	/** Money on each color, all players together */
	UPROPERTY(ReplicatedUsing=OnRep_Totals)
	TArray<int32> Totals;

private:

	/** One per color, only filled on the server */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AInteractiveSpot>> BetSpots;

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> SpinSpot;

	TArray<FRouletteBet> Bets;

	/** One per player, from the last spin they have played */
	TArray<FRouletteBet> LastBets;
	bool bSpinning = false;
	FTimerHandle SpinTimerHandle;

	/** Animation, on every machine */
	int32 Pocket = 0;
	float SpinTime = 100.0f;
	float WheelYaw = 0.0f;
};
