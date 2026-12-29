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
};
