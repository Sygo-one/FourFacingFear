// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "FourFacingFearPlayerController.generated.h"

class UInputMappingContext;
class UPauseMenuWidget;
class UPlayerListWidget;
class UShoutDetectorComponent;
class UUserWidget;

/**
 *  Simple first person Player Controller
 *  Manages the input mapping context.
 *  Overrides the Player Camera Manager class.
 */
UCLASS(abstract, config="Game")
class FOURFACINGFEAR_API AFourFacingFearPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:

	/** Constructor */
	AFourFacingFearPlayerController();

	/** Opens or closes the in-game menu */
	void TogglePauseMenu();

	/** Cuts the microphone of this player for a while. The player is not told about it (server only) */
	void MuteVoiceFor(float Seconds);

	/** Gives the voice back right away (server only) */
	void RestoreVoice();

protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	void ShowPlayerList();
	void HidePlayerList();

	/** Names of the players, shown while the key is held */
	UPROPERTY(Transient)
	TObjectPtr<UPlayerListWidget> PlayerList;

	/** In-game menu, only valid while it is open */
	UPROPERTY(Transient)
	TObjectPtr<UPauseMenuWidget> PauseMenu;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UShoutDetectorComponent> ShoutDetector;

	void HandleShout();

	/** Tells the house that this player is shouting */
	UFUNCTION(Server, Reliable)
	void ServerReportShout();

	/** Turns the microphone of the owning player on or off */
	UFUNCTION(Client, Reliable)
	void ClientSetVoiceEnabled(bool bEnabled);

	FTimerHandle MuteTimerHandle;

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Stops listening to the settings */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Uses the keys picked in the settings */
	void ApplyKeys();

	/** Mapping contexts currently in use, made from the ones above */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputMappingContext>> AppliedContexts;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;
};
