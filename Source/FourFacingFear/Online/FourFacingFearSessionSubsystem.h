// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FourFacingFearSessionSubsystem.generated.h"

class UNetDriver;
class UWorld;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnSessionStatusChanged, const FText&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnGamesFound, const TArray<FString>&);

/**
 *  Everything related to the online service lives here: hosting, searching, joining and leaving.
 *  Uses Steam in a standalone game, and falls back to the local network in the editor.
 */
UCLASS()
class FOURFACINGFEAR_API UFourFacingFearSessionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	static constexpr int32 MaxPlayers = 4;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Creates a session, then opens the game level as a listen server */
	void HostGame();

	/** Looks for running games. The result is sent through OnGamesFound */
	void FindGames();

	/** Joins a game from the last search */
	void JoinFoundGame(int32 Index);

	/** Opens the Steam overlay to invite friends. Returns false if it is not available */
	bool ShowInviteUI();

	/** Leaves the current game and goes back to the main menu */
	void ReturnToMainMenu();

	/** Called by the main menu: closes any session left over from a previous game */
	void HandleMainMenuOpened();

	/** Last message for the player, such as the reason of a disconnection */
	const FText& GetStatus() const { return Status; }

	FOnSessionStatusChanged OnStatusChanged;
	FOnGamesFound OnGamesFound;

private:

	/** Returns the session interface, and binds its delegates the first time */
	IOnlineSessionPtr GetSessions();

	bool IsUsingSteam() const;
	void SetStatus(const FText& NewStatus);

	void CreateGame();
	void JoinGame(const FOnlineSessionSearchResult& SearchResult);

	/** Closes the current session if there is one, then runs the callback */
	void CloseSessionThen(TFunction<void()> Callback);

	void HandleCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void HandleFindSessionsComplete(bool bWasSuccessful);
	void HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	void HandleInviteAccepted(const bool bWasSuccessful, const int32 ControllerId, FUniqueNetIdPtr UserId, const FOnlineSessionSearchResult& InviteResult);
	void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);

	TSharedPtr<FOnlineSessionSearch> SessionSearch;
	FText Status;
	bool bDelegatesBound = false;
	FDelegateHandle NetworkFailureHandle;
};
