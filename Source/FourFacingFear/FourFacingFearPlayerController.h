// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Players/PlayerLook.h"
#include "FourFacingFearPlayerController.generated.h"

class ALookStage;
class UInputMappingContext;
class ULobbyWidget;
class UPauseMenuWidget;
class UPlayerListWidget;
class UUserWidget;
class UWalkieTalkieComponent;
enum class EWrestlingAnswer : uint8;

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
	bool IsMenuOpen() const { return PauseMenu != nullptr || IsLobbyOpen(); }

	/** True while the host has not started the run */
	bool IsLobbyOpen() const { return Lobby != nullptr; }

	virtual void PlayerTick(float DeltaTime) override;

	/** Asks for a new face or a new color. The server does not listen anymore once the run has started */
	UFUNCTION(Server, Reliable)
	void ServerSetLook(const FPlayerLook& NewLook);

	/** Tells the server how the player dealt with a move of the boar */
	UFUNCTION(Server, Reliable)
	void ServerAnswerBoar(int32 MoveId, EWrestlingAnswer Answer);

	/** Progress of the player in the beer duel, in mugs */
	UFUNCTION(Server, Reliable)
	void ServerReportDrinking(float Progress, bool bPouring, bool bCaught);

	/** Shows a big text in the middle of the screen for a few seconds */
	UFUNCTION(Client, Reliable)
	void ClientShowMessage(const FString& Text, FLinearColor Color);

	/** Tells everybody that this player talks in their walkie-talkie, or stops */
	UFUNCTION(Server, Reliable)
	void ServerSetOnRadio(bool bNewOnRadio);

	/** Plays a sound of the Audio folder for this player only */
	UFUNCTION(Client, Unreliable)
	void ClientPlaySoundByName(const FString& SoundName, float Volume);

	/** Shows what someone says at the bottom of the screen. Local to this machine */
	void ShowSubtitle(const FString& Text);

	/** Empty once it has been shown long enough */
	FString GetMessage() const;
	FString GetSubtitle() const;
	FLinearColor GetMessageColor() const { return MessageColor; }

	/** Seconds since the last message */
	float GetMessageAge() const;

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

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UWalkieTalkieComponent> WalkieTalkie;

	/** Shortcuts for the tests. They do nothing in a Shipping build */
	void PressSkipPuzzle() { ServerSkipPuzzle(); }
	void PressLeaveDen() { ServerLeaveDen(); }

	UFUNCTION(Server, Reliable)
	void ServerSkipPuzzle();

	UFUNCTION(Server, Reliable)
	void ServerLeaveDen();

	void ShowPlayerList();
	void HidePlayerList();

	/** Names of the players, shown while the key is held */
	UPROPERTY(Transient)
	TObjectPtr<UPlayerListWidget> PlayerList;

	/** In-game menu, only valid while it is open */
	UPROPERTY(Transient)
	TObjectPtr<UPauseMenuWidget> PauseMenu;

	/** Shown before the run, with the players on their stage */
	UPROPERTY(Transient)
	TObjectPtr<ULobbyWidget> Lobby;

	UPROPERTY(Transient)
	TObjectPtr<ALookStage> LobbyStage;

	void OpenLobby();
	void CloseLobby();

	FString Message;
	FLinearColor MessageColor = FLinearColor::White;
	float MessageEndTime = 0.0f;
	static constexpr float MessageDuration = 4.5f;

	FString Subtitle;
	float SubtitleEndTime = 0.0f;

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
