// Four Facing Fear

#include "GlyphPuzzle.h"
#include "FourFacingFear.h"
#include "FourFacingFearCharacter.h"
#include "GlyphPanel.h"
#include "GlyphTile.h"
#include "TimerManager.h"
#include "World/Manor.h"

bool AGlyphPuzzle::CanBeSolvedBy(const TArray<AFourFacingFearCharacter*>& Players) const
{
	if (Panels.Num() != 2 || !IsValid(Panels[0]) || !IsValid(Panels[1]))
	{
		return true;
	}

	// The players cannot leave their zone, which is the one of the closest panel
	int32 NumOnFirst = 0;
	for (const AFourFacingFearCharacter* Player : Players)
	{
		NumOnFirst += Player->GetDistanceTo(Panels[0]) < Player->GetDistanceTo(Panels[1]) ? 1 : 0;
	}
	return NumOnFirst > 0 && NumOnFirst < Players.Num();
}

void AGlyphPuzzle::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		return;
	}

	// The puzzle floats between the two rooms. The house also moves the panels: it comes before the tiles
	GetWorld()->SpawnActor<AManor>(GetActorLocation() - FVector(0.0, 0.0, 100.0), GetActorRotation());

	if (Panels.Num() != 2 || !IsValid(Panels[0]) || !IsValid(Panels[1]) || Panels[0] == Panels[1])
	{
		UE_LOG(LogFourFacingFear, Error, TEXT("'%s' needs two different glyph panels."), *GetNameSafe(this));
		return;
	}

	for (AGlyphPanel* Panel : Panels)
	{
		Panel->SpawnTiles();

		for (AGlyphTile* Key : Panel->GetKeys())
		{
			Key->OnPressed.AddUObject(this, &AGlyphPuzzle::HandleKeyPressed);
		}
	}

	StartRound();
}

AGlyphPanel* AGlyphPuzzle::GetDisplayPanel() const
{
	return Panels[Round % 2];
}

AGlyphPanel* AGlyphPuzzle::GetInputPanel() const
{
	return Panels[(Round + 1) % 2];
}

void AGlyphPuzzle::StartRound()
{
	const int32 SequenceLength = FMath::Min(1 + Round, AGlyphPanel::NumDisplays);

	TArray<int32> KeyGlyphs;
	while (KeyGlyphs.Num() < SequenceLength)
	{
		KeyGlyphs.AddUnique(MakeRandomGlyph());
	}
	Sequence = KeyGlyphs;

	// Every round adds one more key that looks like a glyph of the sequence
	const int32 NumWithLookalikes = FMath::Min(SequenceLength + Round, AGlyphPanel::NumKeys);
	while (KeyGlyphs.Num() < NumWithLookalikes)
	{
		KeyGlyphs.AddUnique(MakeLookalike(Sequence[FMath::RandHelper(Sequence.Num())]));
	}
	while (KeyGlyphs.Num() < AGlyphPanel::NumKeys)
	{
		KeyGlyphs.AddUnique(MakeRandomGlyph());
	}

	// Shuffle the keys
	for (int32 Index = KeyGlyphs.Num() - 1; Index > 0; --Index)
	{
		KeyGlyphs.Swap(Index, FMath::RandRange(0, Index));
	}

	Twist = Round == 0 ? EGlyphTwist::None : PickTwist();
	const TCHAR* const TwistNames[] = { TEXT(""), TEXT("<br>MUSICAL CHAIRS!"), TEXT("<br>DRUNK SYMBOLS!"), TEXT("<br>UPSIDE DOWN!"), TEXT("<br>SHY SYMBOLS!") };
	static_assert(UE_ARRAY_COUNT(TwistNames) == static_cast<int32>(EGlyphTwist::Count), "One name for each twist");

	const FString NewProgressText = FString::Printf(TEXT("%d / %d%s"), Round + 1, NumRounds, TwistNames[static_cast<int32>(Twist)]);
	for (AGlyphPanel* Panel : Panels)
	{
		Panel->Clear();
		Panel->SetProgressText(NewProgressText);
	}

	GetDisplayPanel()->ShowDisplays(Sequence);
	GetInputPanel()->ShowKeys(KeyGlyphs);

	// Only the keys play musical chairs, and only the sequence is hard to read
	GetDisplayPanel()->SetTwists(Twist == EGlyphTwist::Chairs ? EGlyphTwist::None : Twist, EGlyphTwist::None);
	GetInputPanel()->SetTwists(EGlyphTwist::None, Twist == EGlyphTwist::Chairs || Twist == EGlyphTwist::Drunk ? Twist : EGlyphTwist::None);

	if (Twist == EGlyphTwist::Chairs)
	{
		StartMusic();
	}
	else if (Twist != EGlyphTwist::None)
	{
		for (AGlyphPanel* Panel : Panels)
		{
			Panel->MulticastPlaySound(Twist == EGlyphTwist::UpsideDown ? TEXT("S_SlideDown") : Twist == EGlyphTwist::Shy ? TEXT("S_Giggle") : TEXT("S_Hiccup"), 0.7f);
		}
	}

	NumPressed = 0;
	bAcceptsInput = true;
}

EGlyphTwist AGlyphPuzzle::PickTwist()
{
	if (TwistBag.IsEmpty())
	{
		for (int32 Index = 1; Index < static_cast<int32>(EGlyphTwist::Count); ++Index)
		{
			if (static_cast<EGlyphTwist>(Index) != Twist)
			{
				TwistBag.Add(static_cast<EGlyphTwist>(Index));
			}
		}
	}

	const int32 Index = FMath::RandHelper(TwistBag.Num());
	const EGlyphTwist Picked = TwistBag[Index];
	TwistBag.RemoveAt(Index);
	return Picked;
}

void AGlyphPuzzle::StartMusic()
{
	GetInputPanel()->MulticastSetMusic(true);
	GetWorldTimerManager().SetTimer(MusicTimerHandle, this, &AGlyphPuzzle::StopMusic, 6.0f, false);
}

void AGlyphPuzzle::StopMusic()
{
	GetInputPanel()->ShuffleKeys();
	GetInputPanel()->MulticastPlaySound(TEXT("S_SlideUp"), 0.6f);
	GetWorldTimerManager().SetTimer(MusicTimerHandle, this, &AGlyphPuzzle::StartMusic, 1.5f, false);
}

void AGlyphPuzzle::EndTwist()
{
	GetWorldTimerManager().ClearTimer(MusicTimerHandle);
	for (AGlyphPanel* Panel : Panels)
	{
		if (IsValid(Panel))
		{
			Panel->MulticastSetMusic(false);
			Panel->SetTwists(EGlyphTwist::None, EGlyphTwist::None);
		}
	}
}

void AGlyphPuzzle::HandleKeyPressed(AGlyphTile* Key)
{
	// Pressing a validated key again is not a mistake
	if (!bAcceptsInput || IsSolved() || Key->GetState() == EGlyphTileState::Correct)
	{
		return;
	}

	if (Key->GetGlyph() != Sequence[NumPressed])
	{
		bAcceptsInput = false;
		EndTwist();
		for (AGlyphPanel* Panel : Panels)
		{
			Panel->SetWrong();
			Panel->MulticastPlaySound(TEXT("S_Honk"), 0.8f);
		}
		Fail();

		GetWorldTimerManager().SetTimer(RoundTimerHandle, this, &AGlyphPuzzle::StartRound, 3.0f, false);
		return;
	}

	Key->SetState(EGlyphTileState::Correct);
	GetDisplayPanel()->SetDisplayCorrect(NumPressed);
	++NumPressed;

	if (NumPressed < Sequence.Num())
	{
		return;
	}

	bAcceptsInput = false;
	++Round;
	EndTwist();
	for (AGlyphPanel* Panel : Panels)
	{
		Panel->MulticastPlaySound(TEXT("S_Tada"), 0.6f);
	}

	if (Round < NumRounds)
	{
		GetWorldTimerManager().SetTimer(RoundTimerHandle, this, &AGlyphPuzzle::StartRound, 1.5f, false);
		return;
	}

	Finish();
}

void AGlyphPuzzle::Skip()
{
	if (!IsSolved())
	{
		Finish();
	}
}

void AGlyphPuzzle::Finish()
{
	GetWorldTimerManager().ClearTimer(RoundTimerHandle);
	EndTwist();
	bAcceptsInput = false;

	for (AGlyphPanel* Panel : Panels)
	{
		if (IsValid(Panel))
		{
			Panel->SetProgressText(TEXT("OPEN"));
		}
	}
	Solve();
}

int32 AGlyphPuzzle::MakeRandomGlyph()
{
	const int32 GridSize = AGlyphTile::GridSize;

	while (true)
	{
		int32 Glyph = 0;
		int32 NumCells = 0;

		for (int32 Row = 0; Row < GridSize; ++Row)
		{
			// Draw the left half and the middle, then mirror it
			for (int32 Column = 0; Column <= GridSize / 2; ++Column)
			{
				if (FMath::RandBool())
				{
					const int32 MirroredColumn = GridSize - 1 - Column;
					Glyph |= 1 << (Row * GridSize + Column);
					Glyph |= 1 << (Row * GridSize + MirroredColumn);
					NumCells += Column == MirroredColumn ? 1 : 2;
				}
			}
		}

		// Reject glyphs that are almost empty or almost full
		if (NumCells >= 9 && NumCells <= 17)
		{
			return Glyph;
		}
	}
}

int32 AGlyphPuzzle::MakeLookalike(int32 Glyph)
{
	const int32 GridSize = AGlyphTile::GridSize;
	const int32 Row = FMath::RandHelper(GridSize);
	const int32 Column = FMath::RandHelper(GridSize / 2 + 1);

	// Flip one cell and its mirror, which are the same one in the middle column
	const int32 Mask = (1 << (Row * GridSize + Column)) | (1 << (Row * GridSize + GridSize - 1 - Column));
	return Glyph ^ Mask;
}
