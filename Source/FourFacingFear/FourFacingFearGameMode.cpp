// Copyright Epic Games, Inc. All Rights Reserved.

#include "FourFacingFearGameMode.h"
#include "FourFacingFearGameState.h"
#include "FourFacingFearHUD.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerStart.h"
#include "TimerManager.h"

AFourFacingFearGameMode::AFourFacingFearGameMode()
{
	GameStateClass = AFourFacingFearGameState::StaticClass();
	HUDClass = AFourFacingFearHUD::StaticClass();
}

void AFourFacingFearGameMode::StartPlay()
{
	Super::StartPlay();

	if (AFourFacingFearGameState* EscapeState = GetGameState<AFourFacingFearGameState>())
	{
		EscapeState->StartCountdown(RunDuration);
		GetWorldTimerManager().SetTimer(RunTimerHandle, this, &AFourFacingFearGameMode::HandleTimeUp, RunDuration, false);
	}
}

void AFourFacingFearGameMode::Logout(AController* Exiting)
{
	AssignedStarts.Remove(Exiting);

	Super::Logout(Exiting);
}

AActor* AFourFacingFearGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// Keep the same start if the player already has one
	if (const TWeakObjectPtr<APlayerStart>* Assigned = AssignedStarts.Find(Player))
	{
		if (Assigned->IsValid())
		{
			return Assigned->Get();
		}
	}

	// Count the players already sent to each zone
	TMap<FName, int32> PlayersPerZone;
	TSet<const APlayerStart*> UsedStarts;
	for (const auto& Pair : AssignedStarts)
	{
		if (const APlayerStart* Start = Pair.Value.Get())
		{
			PlayersPerZone.FindOrAdd(Start->PlayerStartTag)++;
			UsedStarts.Add(Start);
		}
	}

	// Pick a free start in the emptiest zone
	APlayerStart* BestStart = nullptr;
	int32 BestCount = MAX_int32;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (It->PlayerStartTag.IsNone() || UsedStarts.Contains(*It))
		{
			continue;
		}

		const int32 Count = PlayersPerZone.FindRef(It->PlayerStartTag);
		if (Count < BestCount)
		{
			BestCount = Count;
			BestStart = *It;
		}
	}

	if (BestStart && Player)
	{
		AssignedStarts.Add(Player, BestStart);
		return BestStart;
	}

	// Levels without zones use the default behavior
	return Super::ChoosePlayerStart_Implementation(Player);
}

void AFourFacingFearGameMode::HandleTimeUp()
{
	if (AFourFacingFearGameState* EscapeState = GetGameState<AFourFacingFearGameState>())
	{
		EscapeState->NotifyTimeUp();
	}
}
