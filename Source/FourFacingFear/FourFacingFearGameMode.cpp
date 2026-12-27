// Copyright Epic Games, Inc. All Rights Reserved.

#include "FourFacingFearGameMode.h"
#include "FourFacingFearGameState.h"
#include "FourFacingFearHUD.h"
#include "FourFacingFearPlayerController.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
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
		EscapeState->StartRun(RunTimeLimit);

		if (RunTimeLimit > 0.0f)
		{
			GetWorldTimerManager().SetTimer(RunTimerHandle, this, &AFourFacingFearGameMode::HandleTimeUp, RunTimeLimit, false);
		}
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
	EndRun(false);
}

void AFourFacingFearGameMode::NotifyEscaped()
{
	EndRun(true);
}

void AFourFacingFearGameMode::ApplyTimePenalty(float Seconds)
{
	AFourFacingFearGameState* EscapeState = GetGameState<AFourFacingFearGameState>();

	if (!EscapeState || !EscapeState->IsRunInProgress() || !EscapeState->HasTimeLimit() || Seconds <= 0.0f)
	{
		return;
	}

	EscapeState->RemoveTime(Seconds);

	const float RemainingTime = EscapeState->GetRemainingTime();
	if (RemainingTime > 0.0f)
	{
		GetWorldTimerManager().SetTimer(RunTimerHandle, this, &AFourFacingFearGameMode::HandleTimeUp, RemainingTime, false);
	}
	else
	{
		HandleTimeUp();
	}
}

void AFourFacingFearGameMode::MuteRandomPlayer(float Seconds)
{
	const AFourFacingFearGameState* EscapeState = GetGameState<AFourFacingFearGameState>();
	if (!EscapeState || !EscapeState->IsRunInProgress() || Seconds <= 0.0f)
	{
		return;
	}

	TArray<AFourFacingFearPlayerController*> Candidates;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (AFourFacingFearPlayerController* PlayerController = Cast<AFourFacingFearPlayerController>(It->Get()))
		{
			Candidates.Add(PlayerController);
		}
	}

	if (!Candidates.IsEmpty())
	{
		Candidates[FMath::RandHelper(Candidates.Num())]->MuteVoiceFor(Seconds);
	}
}

void AFourFacingFearGameMode::BlackoutAllPlayers(float Seconds)
{
	if (Seconds <= 0.0f)
	{
		return;
	}

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PlayerController = It->Get())
		{
			PlayerController->ClientSetCameraFade(true, FColor::Black, FVector2D(1.0, 0.0), Seconds);
		}
	}
}

void AFourFacingFearGameMode::EndRun(bool bEscaped)
{
	AFourFacingFearGameState* EscapeState = GetGameState<AFourFacingFearGameState>();

	if (!EscapeState || !EscapeState->IsRunInProgress())
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(RunTimerHandle);
	EscapeState->EndRun(bEscaped);

	// Players can still look around, but not move anymore
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PlayerController = It->Get())
		{
			PlayerController->ClientIgnoreMoveInput(true);
		}

		// Everyone can talk about it once the run is over
		if (AFourFacingFearPlayerController* PlayerController = Cast<AFourFacingFearPlayerController>(It->Get()))
		{
			PlayerController->RestoreVoice();
		}
	}
}
