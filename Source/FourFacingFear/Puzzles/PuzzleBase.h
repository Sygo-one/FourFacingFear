// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleBase.generated.h"

class AInteractiveDoor;
class USceneComponent;

/**
 *  Common base of every puzzle: holds the solved state and opens doors once solved.
 *  Child classes only have to call Solve() on the server.
 */
UCLASS(Abstract)
class FOURFACINGFEAR_API APuzzleBase : public AActor
{
	GENERATED_BODY()

public:

	APuzzleBase();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category="Puzzle")
	bool IsSolved() const { return bIsSolved; }

protected:

	/** Marks the puzzle as solved and opens the linked doors (server only) */
	UFUNCTION(BlueprintCallable, Category="Puzzle")
	void Solve();

	UFUNCTION()
	void OnRep_IsSolved();

	/** Called on every machine once solved: sounds, lights... */
	UFUNCTION(BlueprintImplementableEvent, Category="Puzzle", meta=(DisplayName="On Solved"))
	void ReceiveSolved();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> PuzzleRoot;

	/** Doors unlocked and opened when the puzzle is solved */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Puzzle")
	TArray<TObjectPtr<AInteractiveDoor>> DoorsToOpen;

	UPROPERTY(ReplicatedUsing=OnRep_IsSolved)
	bool bIsSolved = false;
};
