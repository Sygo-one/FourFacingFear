// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FourFacingFearGameMode.generated.h"

class APlayerStart;
class UCaptivityComponent;

/**
 *  GameMode of an escape run.
 *  Exists on the server only: splits players between the two zones, starts the run
 *  and decides when the run is over.
 */
UCLASS(abstract)
class AFourFacingFearGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFourFacingFearGameMode();

	virtual void StartPlay() override;
	virtual void Logout(AController* Exiting) override;

	/** Sends each new player to the zone with the fewest players. A zone is a Player Start Tag */
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	/** Ends the run as a victory */
	void NotifyEscaped();

	/** Removes time from the countdown, typically when a puzzle is failed */
	void ApplyTimePenalty(float Seconds);

	/** Plunges every player into darkness, then slowly brings the light back */
	void BlackoutAllPlayers(float Seconds);

protected:

	/** Called when the countdown reaches zero */
	void HandleTimeUp();

	/** Ends the run, won or lost, and freezes every player */
	void EndRun(bool bEscaped);

	/** Players taken by the monster, and their rescue */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UCaptivityComponent> Captivity;

	/** Time limit of a run, in seconds. 0 means no limit */
	UPROPERTY(EditDefaultsOnly, Category="Escape", meta=(ClampMin="0", Units="s"))
	float RunTimeLimit = 0.0f;

	FTimerHandle RunTimerHandle;

	/** Player start given to each connected player */
	TMap<TWeakObjectPtr<AController>, TWeakObjectPtr<APlayerStart>> AssignedStarts;
};
