// Four Facing Fear

#include "FourFacingFearGameState.h"
#include "Net/UnrealNetwork.h"

void AFourFacingFearGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFourFacingFearGameState, Phase);
	DOREPLIFETIME(AFourFacingFearGameState, EndServerTime);
}

void AFourFacingFearGameState::StartCountdown(float DurationSeconds)
{
	if (HasAuthority())
	{
		EndServerTime = GetServerWorldTimeSeconds() + DurationSeconds;
		Phase = EEscapePhase::InProgress;
	}
}

void AFourFacingFearGameState::NotifyTimeUp()
{
	if (HasAuthority() && Phase == EEscapePhase::InProgress)
	{
		Phase = EEscapePhase::TimeUp;
	}
}

float AFourFacingFearGameState::GetRemainingTime() const
{
	if (Phase != EEscapePhase::InProgress)
	{
		return 0.0f;
	}

	return static_cast<float>(FMath::Max(0.0, EndServerTime - GetServerWorldTimeSeconds()));
}
