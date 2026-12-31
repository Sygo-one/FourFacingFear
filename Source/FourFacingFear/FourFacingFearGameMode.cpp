// Copyright Epic Games, Inc. All Rights Reserved.

#include "FourFacingFearGameMode.h"
#include "Den/CaptivityComponent.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearGameState.h"
#include "FourFacingFearHUD.h"
#include "FourFacingFearPlayerState.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Players/PlayerLook.h"
#include "TimerManager.h"

AFourFacingFearGameMode::AFourFacingFearGameMode()
{
	GameStateClass = AFourFacingFearGameState::StaticClass();
	HUDClass = AFourFacingFearHUD::StaticClass();
	PlayerStateClass = AFourFacingFearPlayerState::StaticClass();

	Captivity = CreateDefaultSubobject<UCaptivityComponent>(TEXT("Captivity"));
}

void AFourFacingFearGameMode::StartPlay()
{
	Super::StartPlay();

	// Nobody can come in a level tested alone in the editor: there is no lobby
	if (GetNetMode() == NM_Standalone)
	{
		BeginRun();
	}
}

void AFourFacingFearGameMode::BeginRun()
{
	AFourFacingFearGameState* EscapeState = GetGameState<AFourFacingFearGameState>();
	if (!EscapeState || EscapeState->GetPhase() != EEscapePhase::WaitingToStart)
	{
		return;
	}

	// Some may have left the lobby since the others came: both zones must have players
	AssignedStarts.Reset();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PlayerController = It->Get();
		APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		const AActor* Start = Pawn ? ChoosePlayerStart(PlayerController) : nullptr;
		if (Start)
		{
			Pawn->TeleportTo(Start->GetActorLocation(), Start->GetActorRotation(), false, true);
			PlayerController->SetControlRotation(Start->GetActorRotation());
			PlayerController->ClientSetRotation(Start->GetActorRotation());
		}
	}

	EscapeState->StartRun(RunTimeLimit);
	if (RunTimeLimit > 0.0f)
	{
		GetWorldTimerManager().SetTimer(RunTimerHandle, this, &AFourFacingFearGameMode::HandleTimeUp, RunTimeLimit, false);
	}
	BlackoutAllPlayers(2.5f);
}

void AFourFacingFearGameMode::ChooseLook(AFourFacingFearPlayerState& Player, FPlayerLook Look) const
{
	const AFourFacingFearGameState* EscapeState = GetGameState<AFourFacingFearGameState>();
	const bool bWaiting = EscapeState && EscapeState->GetPhase() == EEscapePhase::WaitingToStart;
	if (!EscapeState || (Player.HasLook() && !bWaiting))
	{
		return;
	}

	bool bTaken[FPlayerLook::NumColors] = {};
	for (const APlayerState* Other : EscapeState->PlayerArray)
	{
		const AFourFacingFearPlayerState* OtherInfo = Cast<AFourFacingFearPlayerState>(Other);
		if (OtherInfo && OtherInfo != &Player && OtherInfo->HasLook())
		{
			bTaken[OtherInfo->GetLook().Get(ELookPart::Color)] = true;
		}
	}

	// Keeps the color they have, or gets the next free one if they have just arrived
	Look.Fix();
	if (bTaken[Look.Get(ELookPart::Color)] && Player.HasLook())
	{
		Look.Set(ELookPart::Color, Player.GetLook().Get(ELookPart::Color));
	}
	for (int32 Try = 0; Try < FPlayerLook::NumColors && bTaken[Look.Get(ELookPart::Color)]; ++Try)
	{
		Look.Set(ELookPart::Color, Look.Get(ELookPart::Color) + 1);
	}
	Player.SetLook(Look);
}

void AFourFacingFearGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	Super::HandleStartingNewPlayer_Implementation(NewPlayer);

	// Once their machine has loaded the level
	FTimerHandle JoinTimerHandle;
	GetWorldTimerManager().SetTimer(JoinTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this, WeakPlayer = TWeakObjectPtr<APlayerController>(NewPlayer)]()
	{
		const AFourFacingFearGameState* EscapeState = GetGameState<AFourFacingFearGameState>();
		if (WeakPlayer.IsValid() && EscapeState && EscapeState->IsRunInProgress())
		{
			Captivity->JoinOthers(Cast<AFourFacingFearCharacter>(WeakPlayer->GetPawn()));
		}
	}), 1.0f, false);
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
	}
}
