// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "InteractiveSpot.generated.h"

class AInteractiveSpot;
class APlayerState;
class UBoxComponent;
class UPaintedTextComponent;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnSpotUsed, AInteractiveSpot*, APawn*);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnSpotBet, AInteractiveSpot*, APawn*, int32);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnSpotAction, AInteractiveSpot*, APawn*, EActionKey);

/** Text that only one player sees */
USTRUCT()
struct FPersonalPrompt
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<APlayerState> Player;

	UPROPERTY()
	FString Text;
};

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
	virtual FString GetTitle() const override { return bAlternating ? Prompt : Title; }
	virtual FString GetActionPrompt(EActionKey Key) const override;
	virtual void UseAction(EActionKey Key, APawn* InstigatorPawn) override;
	virtual bool IsUsable() const override;
	virtual bool CanInteract() const override { return !Prompt.IsEmpty() && !IsExplanation() && !bAlternating; }
	virtual bool HasMarker() const override { return !bQuiet; }

	/** Spawns a spot. The location and the size are relative to its owner (server only) */
	static AInteractiveSpot* SpawnOn(AActor* SpotOwner, const FVector& Location, const FVector& SpotSize, const FString& SpotPrompt);

	/** What the interact key does. After a !, the text only explains why it is not possible (server only) */
	void SetPrompt(const FString& NewPrompt);
	void SetTitle(const FString& NewTitle);

	/** What another key does, empty for nothing (server only) */
	void SetActionPrompt(EActionKey Key, const FString& Text);

	/** Bet that a player can do again, empty for nothing (server only) */
	void SetAgainPrompt(APlayerState* Player, const FString& Text);

	/** The left click bets 10 on this spot, and the right one takes the bet back (server only) */
	void SetBetting(bool bNewBetting = true);
	bool IsBetting() const { return bBetting; }

	/** Nothing on the screen while it can be used: the object below shows it by itself (server only) */
	void SetQuiet();
	bool IsQuiet() const { return bQuiet; }

	/**
	 *  Its keys are painted in the world instead of on the screen, only for the player who looks at it.
	 *  The place is the bottom of the text, relative to the owner of the spot. It faces +X when the yaw is 0 (server only)
	 */
	void SetBoard(const FVector& Place, double Yaw, float LetterSize = 6.0f);
	bool HasBoard() const { return BoardLetterSize > 0.0f; }

	/** On this machine. An empty text hides it */
	void ShowBoard(const FString& Text);

	/** Used with a left click and a right one in turn (server only) */
	void SetAlternating();
	bool IsAlternating() const { return bAlternating; }
	bool IsSecondKeyNext() const { return bSecondKeyNext; }

	/** Broadcast on the server */
	FOnSpotUsed OnUsed;
	FOnSpotAction OnAction;

	/** The amount is 0 when the player takes the bet back */
	FOnSpotBet OnBet;

protected:

	static constexpr int32 BetStep = 10;

	bool IsExplanation() const { return Prompt.StartsWith(TEXT("!")); }

	UFUNCTION()
	void OnRep_Size();

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(ReplicatedUsing=OnRep_Size)
	FVector Size = FVector(40.0, 40.0, 40.0);

	UPROPERTY(Replicated)
	FString Prompt;

	UPROPERTY(Replicated)
	FString Title;

	/** One per action key */
	UPROPERTY(Replicated)
	TArray<FString> ActionPrompts;

	UPROPERTY(Replicated)
	TArray<FPersonalPrompt> AgainPrompts;

	UPROPERTY(Replicated)
	bool bBetting = false;

	UPROPERTY(Replicated)
	bool bQuiet = false;

	/** In the world */
	UPROPERTY(Replicated)
	FVector BoardLocation = FVector::ZeroVector;

	UPROPERTY(Replicated)
	float BoardYaw = 0.0f;

	UPROPERTY(Replicated)
	float BoardLetterSize = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<UPaintedTextComponent> Board;

	UPROPERTY(Replicated)
	bool bAlternating = false;

	UPROPERTY(Replicated)
	bool bSecondKeyNext = false;
};
