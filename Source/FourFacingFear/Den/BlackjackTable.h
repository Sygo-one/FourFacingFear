// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "BetGame.h"
#include "BlackjackTable.generated.h"

class UMaterialInstanceDynamic;

UENUM()
enum class EBlackjackState : uint8
{
	Idle,

	/** The first four cards */
	Deal,
	PlayerTurn,
	BoarTurn,

	/** The result is on the table */
	Over
};

/** Cards of the player. There are several after a split */
USTRUCT()
struct FBlackjackHand
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<uint8> Cards;

	UPROPERTY()
	int32 Bet = 0;

	/** The last card lies across the other ones */
	UPROPERTY()
	bool bDoubled = false;

	/** No more cards */
	UPROPERTY()
	bool bDone = false;
};

/**
 *  Blackjack against the boar. The player takes a card with the interact key, and stops with the second one.
 *  They can also double their bet for a single card, or split two cards of the same value.
 *  The boar stops at 17. The cards move on their own, he only comments.
 *  The player stands on the -X side.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API ABlackjackTable : public ABetGame
{
	GENERATED_BODY()

public:

	ABlackjackTable();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool IsPlaying() const override { return State != EBlackjackState::Idle; }

	/** Best value of a hand: an ace is 11, or 1 when that would be too much */
	static int32 GetTotal(const TArray<uint8>& Cards);

protected:

	static constexpr int32 NumCards = 52;
	static constexpr int32 MaxHands = 4;

	/** Someone who does not choose anymore stops there, in seconds */
	static constexpr float TurnTimeout = 40.0f;

	virtual void BeginPlay() override;
	virtual void RefreshPrompts() override;

	/** Starts the game, or takes a card */
	void HandleMain(AInteractiveSpot* Spot, APawn* Player);
	void HandleStand(AInteractiveSpot* Spot, APawn* Player);
	void HandleDouble(AInteractiveSpot* Spot, APawn* Player);
	void HandleSplit(AInteractiveSpot* Spot, APawn* Player);

	/** True if this player can choose something now. Tells the others why they cannot (server only) */
	bool CanChoose(const APawn* Player) const;
	bool CanDouble() const;
	bool CanSplit() const;

	/** Twenty-one with the first two cards */
	bool IsNatural(const FBlackjackHand& Hand) const;

	/** Everything below is for the server */
	void SetState(EBlackjackState NewState);
	void UpdateGame();
	void DrawCard(TArray<uint8>& Cards);

	/** Goes to the next hand that can still take a card, or to the boar */
	void PlayNextHand();
	void StartBoarTurn();
	void Finish();

	/** Moves the cards, on every machine */
	void UpdateCards(float DeltaSeconds);
	void PlaceCard(int32 Card, const FVector& Target, const FQuat& Turned, bool bFaceDown, float DeltaSeconds);
	void UpdateSign();

	/** One for each card of the deck */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> CardMeshes;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UTextRenderComponent> Sign;

	UPROPERTY(Replicated)
	EBlackjackState State = EBlackjackState::Idle;

	/** From 0 to 51: 13 cards of each suit, starting with the ace */
	UPROPERTY(Replicated)
	TArray<FBlackjackHand> Hands;

	/** Hand that takes the cards now */
	UPROPERTY(Replicated)
	int32 ActiveHand = 0;

	UPROPERTY(Replicated)
	TArray<uint8> BoarCards;

	/** The second card of the boar is face down until his turn */
	UPROPERTY(Replicated)
	bool bSecondHidden = true;

private:

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> CardMaterials;

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> MainSpot;

	/** Server only */
	TArray<uint8> Deck;
	float StateAge = 0.0f;
	float TimeToNextCard = 0.0f;

	/** On every machine. Age of each card on the table, or negative */
	TArray<float> CardAges;
	TArray<FVector> CardLocations;
	TArray<bool> CardsInPlay;
	float RevealAge = 0.0f;
	FString SignText;
};
