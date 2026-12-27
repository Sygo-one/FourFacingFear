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
	TimeUp
};

/**
 *  Holds the state of the run shared by every player: phase and countdown.
 *  Only the end time is replicated, each client computes the remaining time locally.
 */
UCLASS()
class FOURFACINGFEAR_API AFourFacingFearGameState : public AGameStateBase
{
	GENERATED_BODY()

public:

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Starts the countdown (server only) */
	void StartCountdown(float DurationSeconds);

	/** Ends the run because the countdown reached zero (server only) */
	void NotifyTimeUp();

	/** Seconds left before the end of the run, never negative */
	UFUNCTION(BlueprintPure, Category="Escape")
	float GetRemainingTime() const;

	UFUNCTION(BlueprintPure, Category="Escape")
	EEscapePhase GetPhase() const { return Phase; }

protected:

	UPROPERTY(Replicated)
	EEscapePhase Phase = EEscapePhase::WaitingToStart;

	/** Server world time at which the run ends, in seconds */
	UPROPERTY(Replicated)
	double EndServerTime = 0.0;
};
