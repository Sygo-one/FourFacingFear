// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "FourFacingFearGameState.generated.h"

/** Current phase of an escape run */
UENUM(BlueprintType)
enum class EEscapePhase : uint8
{
	WaitingToStart,
	InProgress,
	TimeUp,
	Escaped
};

/**
 *  Holds the state of the run shared by every player: phase and optional countdown.
 *  Only the end time is replicated, each client computes the remaining time locally.
 */
UCLASS()
class FOURFACINGFEAR_API AFourFacingFearGameState : public AGameStateBase
{
	GENERATED_BODY()

public:

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Starts the run. A duration of 0 means no time limit (server only) */
	void StartRun(float DurationSeconds);

	/** Removes time from the countdown (server only) */
	void RemoveTime(float Seconds);

	/** Ends the run, won or lost, and stops the countdown (server only) */
	void EndRun(bool bEscaped);

	/** Seconds left before the end of the run, never negative. Frozen once the run is over */
	UFUNCTION(BlueprintPure, Category="Escape")
	float GetRemainingTime() const;

	UFUNCTION(BlueprintPure, Category="Escape")
	EEscapePhase GetPhase() const { return Phase; }

	UFUNCTION(BlueprintPure, Category="Escape")
	bool HasTimeLimit() const { return EndServerTime > 0.0; }

	UFUNCTION(BlueprintPure, Category="Escape")
	bool IsRunInProgress() const { return Phase == EEscapePhase::InProgress; }

protected:

	UPROPERTY(Replicated)
	EEscapePhase Phase = EEscapePhase::WaitingToStart;

	/** Server world time at which the run ends, in seconds. 0 without a time limit */
	UPROPERTY(Replicated)
	double EndServerTime = 0.0;

	/** Time that was left when the run ended, in seconds */
	UPROPERTY(Replicated)
	float FinalRemainingTime = 0.0f;
};
