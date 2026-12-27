// Copyright Epic Games, Inc. All Rights Reserved.

#include "FourFacingFearGameMode.h"
#include "FourFacingFearGameState.h"
#include "FourFacingFearHUD.h"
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

void AFourFacingFearGameMode::HandleTimeUp()
{
	if (AFourFacingFearGameState* EscapeState = GetGameState<AFourFacingFearGameState>())
	{
		EscapeState->NotifyTimeUp();
	}
}
