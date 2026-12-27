// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "PuzzleBase.h"
#include "SimultaneousButtonsPuzzle.generated.h"

class APuzzleButton;

/**
 *  Placeholder puzzle: solved when all the linked buttons are pressed at the same time.
 */
UCLASS()
class FOURFACINGFEAR_API ASimultaneousButtonsPuzzle : public APuzzleBase
{
	GENERATED_BODY()

protected:

	virtual void BeginPlay() override;

	void HandleButtonPressed();

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Puzzle")
	TArray<TObjectPtr<APuzzleButton>> Buttons;
};
