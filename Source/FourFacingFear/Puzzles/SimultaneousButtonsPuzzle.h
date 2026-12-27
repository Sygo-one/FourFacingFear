// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "PuzzleBase.h"
#include "SimultaneousButtonsPuzzle.generated.h"

class APuzzleButton;

/**
 *  Placeholder puzzle: solved when all the linked buttons are pressed at the same time,
 *  failed when a button pops back out before that.
 */
UCLASS()
class FOURFACINGFEAR_API ASimultaneousButtonsPuzzle : public APuzzleBase
{
	GENERATED_BODY()

protected:

	virtual void BeginPlay() override;

	void HandleButtonPressed();
	void HandleButtonReleased();

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Puzzle")
	TArray<TObjectPtr<APuzzleButton>> Buttons;
};
