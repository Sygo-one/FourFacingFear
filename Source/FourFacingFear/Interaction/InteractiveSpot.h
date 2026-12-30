// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "InteractiveSpot.generated.h"

class AInteractiveSpot;
class UBoxComponent;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnSpotUsed, AInteractiveSpot*, APawn*);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnSpotBet, AInteractiveSpot*, APawn*, int32);

/**
 *  Invisible box that players can use, with a text that says what it does.
 *  Spawned by the server on top of the parts of a bigger object.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API AInteractiveSpot : public AActor, public IInteractable
{
	GENERATED_BODY()

public:

	AInteractiveSpot();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FString GetPrompt() const override;
	virtual FString GetGrabPrompt() const override { return bGrab && IsUsable() ? Prompt : GrabPrompt; }
	virtual FString GetTakeBackPrompt() const override { return TakeBackPrompt; }
	virtual void TakeBack(APawn* InstigatorPawn) override;
	virtual void Grab(APawn* InstigatorPawn) override;
	virtual bool IsUsable() const override { return !Prompt.IsEmpty() && !Prompt.StartsWith(TEXT("!")); }
	virtual bool HasMarker() const override { return !bQuiet; }
	virtual FString GetSecondPrompt() const override { return SecondPrompt; }
	virtual void InteractSecond(APawn* InstigatorPawn) override;

	/** Spawns a spot. The location and the size are relative to its owner (server only) */
	static AInteractiveSpot* SpawnOn(AActor* SpotOwner, const FVector& Location, const FVector& SpotSize, const FString& SpotPrompt);

	/** A spot without a text cannot be used. After a !, the text only explains why it is not possible (server only) */
	void SetPrompt(const FString& NewPrompt);

	/** What the second key does, when there is a choice (server only) */
	void SetSecondPrompt(const FString& NewPrompt);

	/** Two more actions, for the games with a lot of choices (server only) */
	void SetExtraPrompts(const FString& NewGrabPrompt, const FString& NewTakeBackPrompt);

	/** Something to take: used with the key for the objects instead of the interact key (server only) */
	void SetGrab();

	/** The interact key bets 10 on this spot, and two other keys bet everything or take the bet back (server only) */
	void SetBetting();
	bool IsBetting() const { return bBetting; }

	/** Amount asked by a player to bet all their money */
	static constexpr int32 AllIn = -1;

	/** Asked by a player. 0 takes the bet back (server only) */
	void Bet(APawn* Player, int32 Amount);

	/** No dot when a player comes close, for the places with too many spots (server only) */
	void SetQuiet();

	/** Used by pressing the interact key and the second one in turn (server only) */
	void SetAlternating();
	bool IsAlternating() const { return bAlternating; }
	bool IsSecondKeyNext() const { return bSecondKeyNext; }

	/** Asked by a player. The wrong key does nothing (server only) */
	void PressKey(APawn* Player, bool bSecondKey);

	/** Broadcast on the server */
	FOnSpotUsed OnUsed;
	FOnSpotUsed OnSecondUsed;
	FOnSpotUsed OnGrabUsed;
	FOnSpotUsed OnTakeBackUsed;

	/** Used instead of the other one on the spots for betting */
	FOnSpotBet OnBet;

protected:

	UFUNCTION()
	void OnRep_Size();

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(ReplicatedUsing=OnRep_Size)
	FVector Size = FVector(40.0, 40.0, 40.0);

	UPROPERTY(Replicated)
	FString Prompt;

	UPROPERTY(Replicated)
	FString SecondPrompt;

	UPROPERTY(Replicated)
	FString GrabPrompt;

	UPROPERTY(Replicated)
	FString TakeBackPrompt;

	UPROPERTY(Replicated)
	bool bBetting = false;

	UPROPERTY(Replicated)
	bool bGrab = false;

	UPROPERTY(Replicated)
	bool bQuiet = false;

	UPROPERTY(Replicated)
	bool bAlternating = false;

	UPROPERTY(Replicated)
	bool bSecondKeyNext = false;
};
