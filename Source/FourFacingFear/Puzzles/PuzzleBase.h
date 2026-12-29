// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleBase.generated.h"

class AFourFacingFearCharacter;
class AInteractiveDoor;
class USceneComponent;

/**
 *  Common base of every puzzle: holds the solved state and opens doors once solved.
 *  Child classes only have to call Solve() and Fail() on the server.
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

	/** False if the puzzle needs more players than those, or players somewhere else */
	virtual bool CanBeSolvedBy(const TArray<AFourFacingFearCharacter*>& Players) const { return true; }

	/** Solves the puzzle at once, to test what comes next (server only) */
	virtual void Skip() { Solve(); }

protected:

	/** Marks the puzzle as solved and opens the linked doors (server only) */
	UFUNCTION(BlueprintCallable, Category="Puzzle")
	void Solve();

	/** Applies the penalties. The puzzle can be attempted again (server only) */
	UFUNCTION(BlueprintCallable, Category="Puzzle")
	void Fail();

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

	/** Time removed from the countdown at each failure. Ignored without a time limit */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Puzzle", meta=(ClampMin="0", Units="s"))
	float FailTimePenalty = 10.0f;

	/** How long the darkness takes to fade at each failure. Only used in levels without a House Ambience */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Puzzle", meta=(ClampMin="0", Units="s"))
	float FailBlackoutDuration = 2.0f;

	UPROPERTY(ReplicatedUsing=OnRep_IsSolved)
	bool bIsSolved = false;
};
