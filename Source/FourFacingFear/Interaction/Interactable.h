// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interactable.generated.h"

class APawn;

UINTERFACE(MinimalAPI, Blueprintable)
class UInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 *  Anything a player can use with the interact key: doors, buttons, puzzle pieces...
 *  Can be implemented in C++ or in Blueprint.
 */
class FOURFACINGFEAR_API IInteractable
{
	GENERATED_BODY()

public:

	/** Called on the server only, after the request has been validated */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
	void Interact(APawn* InstigatorPawn);

	/** What the interact key does, shown to the players. Empty to show nothing */
	virtual FString GetPrompt() const { return FString(); }

	/** What the second key does, the one that bets everything. Empty if there is only one key */
	virtual FString GetSecondPrompt() const { return FString(); }

	/** Second key. Called on the server only, after the request has been validated */
	virtual void InteractSecond(APawn* InstigatorPawn) {}

	/** What the key for the objects does: take something, or put it down. Empty if there is nothing to take */
	virtual FString GetGrabPrompt() const { return FString(); }

	/** Key for the objects. Called on the server only, after the request has been validated */
	virtual void Grab(APawn* InstigatorPawn) {}

	/** What the key that takes the bets back does on something that is not a bet. Empty most of the time */
	virtual FString GetTakeBackPrompt() const { return FString(); }

	/** Same key. Called on the server only, after the request has been validated */
	virtual void TakeBack(APawn* InstigatorPawn) {}

	/** False when the key does nothing right now, so that it is not shown */
	virtual bool IsUsable() const { return !GetPrompt().IsEmpty(); }

	/** True to show a small dot on it when a player comes close */
	virtual bool HasMarker() const { return true; }

	/** Where the key is shown, from the middle of the actor, in world space */
	virtual FVector GetMarkerOffset() const { return FVector::ZeroVector; }
};
