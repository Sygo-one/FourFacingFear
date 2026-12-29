// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GlyphTile.h"
#include "Puzzles/PuzzleBase.h"
#include "GlyphPuzzle.generated.h"

class AGlyphPanel;
class AGlyphTile;

/**
 *  Communication puzzle played on two panels, one per zone.
 *  Each round, one panel shows a sequence of glyphs that the players of the other zone must
 *  press in the same order. The panels swap roles every round, each one adds a glyph to the
 *  sequence and more keys look alike. After a mistake, the round starts again with other glyphs.
 *  After the first round, the tiles also misbehave, in a different way each time.
 */
UCLASS()
class FOURFACINGFEAR_API AGlyphPuzzle : public APuzzleBase
{
	GENERATED_BODY()

public:

	/** Someone must stand in front of each panel */
	virtual bool CanBeSolvedBy(const TArray<AFourFacingFearCharacter*>& Players) const override;

	virtual void Skip() override;

protected:

	virtual void BeginPlay() override;

	void StartRound();

	/** Never the same twice in a row */
	EGlyphTwist PickTwist();

	/** Musical chairs: the music plays, stops, and the keys run to another place */
	void StartMusic();
	void StopMusic();

	/** The tiles behave again */
	void EndTwist();

	/** Stops the rounds and solves the puzzle */
	void Finish();
	void HandleKeyPressed(AGlyphTile* Key);

	/** Panel that shows the sequence during the current round */
	AGlyphPanel* GetDisplayPanel() const;

	/** Panel whose keys are used during the current round */
	AGlyphPanel* GetInputPanel() const;

	/** Random glyph, symmetrical so that it looks like a sign or a face */
	static int32 MakeRandomGlyph();

	/** Same glyph with one detail changed */
	static int32 MakeLookalike(int32 Glyph);

	/** Exactly two panels, one in each zone */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Puzzle")
	TArray<TObjectPtr<AGlyphPanel>> Panels;

	/** Number of rounds to win. Each round has as many glyphs as its number, up to the size of the panel */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Puzzle", meta=(ClampMin="1", ClampMax="20"))
	int32 NumRounds = 5;

private:

	/** Glyphs to press, in order */
	TArray<int32> Sequence;

	int32 Round = 0;
	int32 NumPressed = 0;
	bool bAcceptsInput = false;

	FTimerHandle RoundTimerHandle;

	EGlyphTwist Twist = EGlyphTwist::None;

	/** The ones that were not used yet */
	TArray<EGlyphTwist> TwistBag;
	FTimerHandle MusicTimerHandle;
};
