// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interactable.generated.h"

class APawn;

/** Keys next to the interact one, for the objects with several uses */
UENUM()
enum class EActionKey : uint8
{
	/** Left click: acts, bets */
	Primary,

	/** Right click: the opposite */
	Secondary,

	/** Same thing as the last time */
	Again,
	Count UMETA(Hidden)
};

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

	/** Name shown above the keys, when they are not enough to understand */
	virtual FString GetTitle() const { return FString(); }

	/** What another key does. Empty most of the time */
	virtual FString GetActionPrompt(EActionKey Key) const { return FString(); }

	/** Another key. Called on the server only, after the request has been validated */
	virtual void UseAction(EActionKey Key, APawn* InstigatorPawn) {}

	/** False when no key does anything right now, so that it is not shown */
	virtual bool IsUsable() const { return !GetPrompt().IsEmpty(); }

	/** False when the text of the interact key only explains why it does nothing */
	virtual bool CanInteract() const { return IsUsable() && !GetPrompt().IsEmpty(); }

	/** True to show a small dot on it when a player comes close */
	virtual bool HasMarker() const { return true; }

	/** Where the key is shown, from the middle of the actor, in world space */
	virtual FVector GetMarkerOffset() const { return FVector::ZeroVector; }
};
