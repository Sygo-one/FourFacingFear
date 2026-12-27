// Four Facing Fear

#include "FourFacingFearGameState.h"
#include "Net/UnrealNetwork.h"

void AFourFacingFearGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFourFacingFearGameState, Phase);
	DOREPLIFETIME(AFourFacingFearGameState, EndServerTime);
	DOREPLIFETIME(AFourFacingFearGameState, FinalRemainingTime);
}

void AFourFacingFearGameState::StartRun(float DurationSeconds)
{
	if (HasAuthority())
	{
		EndServerTime = DurationSeconds > 0.0f ? GetServerWorldTimeSeconds() + DurationSeconds : 0.0;
		Phase = EEscapePhase::InProgress;
	}
}

void AFourFacingFearGameState::RemoveTime(float Seconds)
{
	if (HasAuthority() && IsRunInProgress() && HasTimeLimit())
	{
		EndServerTime -= Seconds;
	}
}

void AFourFacingFearGameState::EndRun(bool bEscaped)
{
	if (HasAuthority() && IsRunInProgress())
	{
		FinalRemainingTime = bEscaped ? GetRemainingTime() : 0.0f;
		Phase = bEscaped ? EEscapePhase::Escaped : EEscapePhase::TimeUp;
	}
}

float AFourFacingFearGameState::GetRemainingTime() const
{
	if (!IsRunInProgress() || !HasTimeLimit())
	{
		return FinalRemainingTime;
	}

	return static_cast<float>(FMath::Max(0.0, EndServerTime - GetServerWorldTimeSeconds()));
}
