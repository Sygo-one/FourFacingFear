// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FourFacingFearGameMode.generated.h"

/**
 *  GameMode of an escape run.
 *  Exists on the server only: starts the countdown and decides when the run is over.
 */
UCLASS(abstract)
class AFourFacingFearGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFourFacingFearGameMode();

	virtual void StartPlay() override;

protected:

	/** Called when the countdown reaches zero */
	void HandleTimeUp();

	/** Duration of a run, in seconds */
	UPROPERTY(EditDefaultsOnly, Category="Escape", meta=(ClampMin="1", Units="s"))
	float RunDuration = 1500.0f;

	FTimerHandle RunTimerHandle;
};
