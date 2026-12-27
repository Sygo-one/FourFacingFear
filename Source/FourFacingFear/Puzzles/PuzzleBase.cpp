// Four Facing Fear

#include "PuzzleBase.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "FourFacingFearGameMode.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveDoor.h"
#include "Net/UnrealNetwork.h"

APuzzleBase::APuzzleBase()
{
	bReplicates = true;
	bAlwaysRelevant = true;

	PuzzleRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PuzzleRoot"));
	SetRootComponent(PuzzleRoot);

#if WITH_EDITORONLY_DATA
	// Show an icon in the editor, puzzles have no mesh of their own
	PuzzleRoot->bVisualizeComponent = true;
#endif
}

void APuzzleBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(APuzzleBase, bIsSolved);
}

void APuzzleBase::Solve()
{
	if (!HasAuthority() || bIsSolved)
	{
		return;
	}

	bIsSolved = true;

	for (AInteractiveDoor* Door : DoorsToOpen)
	{
		if (IsValid(Door))
		{
			Door->UnlockAndOpen();
		}
	}

	OnRep_IsSolved();
}

void APuzzleBase::Fail()
{
	if (!HasAuthority() || bIsSolved)
	{
		return;
	}

	if (AFourFacingFearGameMode* GameMode = GetWorld()->GetAuthGameMode<AFourFacingFearGameMode>())
	{
		GameMode->ApplyTimePenalty(FailTimePenalty);
		GameMode->MuteRandomPlayer(FailMuteDuration);

		if (AHouseAmbience* Ambience = AHouseAmbience::Get(GetWorld()))
		{
			Ambience->ReactToMistake();
		}
		else
		{
			GameMode->BlackoutAllPlayers(FailBlackoutDuration);
		}
	}
}

void APuzzleBase::OnRep_IsSolved()
{
	if (bIsSolved)
	{
		ReceiveSolved();
	}
}
