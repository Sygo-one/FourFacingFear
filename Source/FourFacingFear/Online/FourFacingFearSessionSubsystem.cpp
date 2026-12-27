// Four Facing Fear

#include "FourFacingFearSessionSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "FourFacingFear.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/OnlineExternalUIInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Online/OnlineSessionNames.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"

#define LOCTEXT_NAMESPACE "Session"

namespace FourFacingFearSession
{
	const FName GameLevel(TEXT("/Game/Maps/Lvl_Greybox"));
	const FName MenuLevel(TEXT("/Game/Maps/Lvl_MainMenu"));

	// The Steam test app is shared by many developers: this key tells our games apart
	const FName GameKey(TEXT("FFFGAME"));
	const FString GameValue(TEXT("FourFacingFear"));
}

void UFourFacingFearSessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (GEngine)
	{
		NetworkFailureHandle = GEngine->OnNetworkFailure().AddUObject(this, &UFourFacingFearSessionSubsystem::HandleNetworkFailure);
	}
}

void UFourFacingFearSessionSubsystem::Deinitialize()
{
	if (GEngine)
	{
		GEngine->OnNetworkFailure().Remove(NetworkFailureHandle);
	}

	Super::Deinitialize();
}

IOnlineSessionPtr UFourFacingFearSessionSubsystem::GetSessions()
{
	IOnlineSessionPtr Sessions = Online::GetSessionInterface(GetWorld());

	if (Sessions.IsValid() && !bDelegatesBound)
	{
		bDelegatesBound = true;
		Sessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this, &UFourFacingFearSessionSubsystem::HandleCreateSessionComplete));
		Sessions->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateUObject(this, &UFourFacingFearSessionSubsystem::HandleFindSessionsComplete));
		Sessions->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this, &UFourFacingFearSessionSubsystem::HandleJoinSessionComplete));
		Sessions->AddOnSessionUserInviteAcceptedDelegate_Handle(FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &UFourFacingFearSessionSubsystem::HandleInviteAccepted));
	}

	return Sessions;
}

bool UFourFacingFearSessionSubsystem::IsUsingSteam() const
{
	const IOnlineSubsystem* OnlineSubsystem = Online::GetSubsystem(GetWorld());
	return OnlineSubsystem && OnlineSubsystem->GetSubsystemName() == STEAM_SUBSYSTEM;
}

void UFourFacingFearSessionSubsystem::SetStatus(const FText& NewStatus)
{
	Status = NewStatus;
	UE_LOG(LogFourFacingFear, Log, TEXT("Session status: %s"), *Status.ToString());
	OnStatusChanged.Broadcast(Status);
}

void UFourFacingFearSessionSubsystem::HandleMainMenuOpened()
{
	CloseSessionThen([](){});

	if (!IsUsingSteam() && Status.IsEmpty())
	{
		SetStatus(LOCTEXT("NoSteam", "Steam not detected: local network only"));
	}
}

void UFourFacingFearSessionSubsystem::CloseSessionThen(TFunction<void()> Callback)
{
	IOnlineSessionPtr Sessions = GetSessions();

	if (!Sessions.IsValid())
	{
		SetStatus(LOCTEXT("NoService", "Online service not available"));
		return;
	}

	if (!Sessions->GetNamedSession(NAME_GameSession))
	{
		Callback();
		return;
	}

	Sessions->DestroySession(NAME_GameSession, FOnDestroySessionCompleteDelegate::CreateWeakLambda(this,
		[this, Callback](FName SessionName, bool bWasSuccessful)
		{
			if (bWasSuccessful)
			{
				Callback();
			}
			else
			{
				SetStatus(LOCTEXT("CloseFailed", "Could not close the previous game, try again"));
			}
		}));
}

void UFourFacingFearSessionSubsystem::HostGame()
{
	SetStatus(LOCTEXT("Hosting", "Creating the game..."));
	CloseSessionThen([this]() { CreateGame(); });
}

void UFourFacingFearSessionSubsystem::CreateGame()
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid())
	{
		return;
	}

	const bool bSteam = IsUsingSteam();

	FOnlineSessionSettings Settings;
	Settings.NumPublicConnections = MaxPlayers;
	Settings.bIsLANMatch = !bSteam;
	Settings.bShouldAdvertise = true;
	Settings.bAllowJoinInProgress = true;
	Settings.bAllowInvites = true;
	Settings.bAllowJoinViaPresence = true;

	// Steam requires these two to have the same value
	Settings.bUsesPresence = bSteam;
	Settings.bUseLobbiesIfAvailable = bSteam;

	Settings.Set(FourFacingFearSession::GameKey, FourFacingFearSession::GameValue, EOnlineDataAdvertisementType::ViaOnlineService);

	Sessions->CreateSession(0, NAME_GameSession, Settings);
}

void UFourFacingFearSessionSubsystem::HandleCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (SessionName != NAME_GameSession)
	{
		return;
	}

	if (bWasSuccessful)
	{
		SetStatus(FText::GetEmpty());
		UGameplayStatics::OpenLevel(this, FourFacingFearSession::GameLevel, true, FString::Printf(TEXT("listen?MaxPlayers=%d"), MaxPlayers));
	}
	else
	{
		SetStatus(LOCTEXT("HostFailed", "Could not create the game"));
	}
}

void UFourFacingFearSessionSubsystem::FindGames()
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid())
	{
		SetStatus(LOCTEXT("NoService", "Online service not available"));
		return;
	}

	// One search at a time
	if (SessionSearch.IsValid() && SessionSearch->SearchState == EOnlineAsyncTaskState::InProgress)
	{
		return;
	}

	const bool bSteam = IsUsingSteam();

	SessionSearch = MakeShared<FOnlineSessionSearch>();
	SessionSearch->MaxSearchResults = 20;
	SessionSearch->bIsLanQuery = !bSteam;

	if (bSteam)
	{
		SessionSearch->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);
		SessionSearch->QuerySettings.Set(FourFacingFearSession::GameKey, FourFacingFearSession::GameValue, EOnlineComparisonOp::Equals);
	}

	SetStatus(LOCTEXT("Searching", "Searching for games..."));

	if (!Sessions->FindSessions(0, SessionSearch.ToSharedRef()))
	{
		SetStatus(LOCTEXT("SearchFailed", "The search failed"));
	}
}

void UFourFacingFearSessionSubsystem::HandleFindSessionsComplete(bool bWasSuccessful)
{
	if (!SessionSearch.IsValid())
	{
		return;
	}

	TArray<FString> HostNames;
	for (const FOnlineSessionSearchResult& SearchResult : SessionSearch->SearchResults)
	{
		HostNames.Add(SearchResult.Session.OwningUserName);
	}

	if (!bWasSuccessful)
	{
		SetStatus(LOCTEXT("SearchFailed", "The search failed"));
	}
	else if (HostNames.IsEmpty())
	{
		SetStatus(LOCTEXT("NoGame", "No game found"));
	}
	else
	{
		SetStatus(LOCTEXT("PickGame", "Pick a game"));
	}

	OnGamesFound.Broadcast(HostNames);
}

void UFourFacingFearSessionSubsystem::JoinFoundGame(int32 Index)
{
	if (SessionSearch.IsValid() && SessionSearch->SearchResults.IsValidIndex(Index))
	{
		JoinGame(SessionSearch->SearchResults[Index]);
	}
}

void UFourFacingFearSessionSubsystem::JoinGame(const FOnlineSessionSearchResult& SearchResult)
{
	SetStatus(LOCTEXT("Joining", "Joining the game..."));

	FOnlineSessionSearchResult DesiredResult = SearchResult;
	if (IsUsingSteam())
	{
		// Steam refuses to join when these two do not match
		DesiredResult.Session.SessionSettings.bUsesPresence = true;
		DesiredResult.Session.SessionSettings.bUseLobbiesIfAvailable = true;
	}

	CloseSessionThen([this, DesiredResult]()
	{
		if (IOnlineSessionPtr Sessions = GetSessions())
		{
			Sessions->JoinSession(0, NAME_GameSession, DesiredResult);
		}
	});
}

void UFourFacingFearSessionSubsystem::HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (SessionName != NAME_GameSession)
	{
		return;
	}

	IOnlineSessionPtr Sessions = GetSessions();
	APlayerController* PlayerController = GetGameInstance()->GetFirstLocalPlayerController();
	FString ConnectString;

	if (Result == EOnJoinSessionCompleteResult::Success && Sessions.IsValid() && PlayerController
		&& Sessions->GetResolvedConnectString(NAME_GameSession, ConnectString))
	{
		UE_LOG(LogFourFacingFear, Log, TEXT("Connecting to %s"), *ConnectString);
		SetStatus(FText::GetEmpty());
		PlayerController->ClientTravel(ConnectString, TRAVEL_Absolute);
	}
	else if (Result == EOnJoinSessionCompleteResult::SessionIsFull)
	{
		SetStatus(LOCTEXT("GameFull", "This game is full"));
	}
	else
	{
		SetStatus(LOCTEXT("JoinFailed", "Could not join the game"));
	}
}

void UFourFacingFearSessionSubsystem::HandleInviteAccepted(const bool bWasSuccessful, const int32 ControllerId, FUniqueNetIdPtr UserId, const FOnlineSessionSearchResult& InviteResult)
{
	if (bWasSuccessful && InviteResult.IsValid())
	{
		JoinGame(InviteResult);
	}
	else
	{
		SetStatus(LOCTEXT("InviteFailed", "This invitation is not valid anymore"));
	}
}

bool UFourFacingFearSessionSubsystem::ShowInviteUI()
{
	const IOnlineSubsystem* OnlineSubsystem = Online::GetSubsystem(GetWorld());
	const IOnlineExternalUIPtr ExternalUI = OnlineSubsystem ? OnlineSubsystem->GetExternalUIInterface() : nullptr;

	return ExternalUI.IsValid() && ExternalUI->ShowInviteUI(0, NAME_GameSession);
}

void UFourFacingFearSessionSubsystem::ReturnToMainMenu()
{
	// The session is closed once the menu opens, see HandleMainMenuOpened
	SetStatus(FText::GetEmpty());
	UGameplayStatics::OpenLevel(this, FourFacingFearSession::MenuLevel);
}

void UFourFacingFearSessionSubsystem::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString)
{
	UE_LOG(LogFourFacingFear, Warning, TEXT("Network failure %s: %s"), ENetworkFailure::ToString(FailureType), *ErrorString);

	// The engine sends clients back to the default level, which is the main menu
	if (World && World->GetGameInstance() == GetGameInstance() && World->GetNetMode() != NM_ListenServer)
	{
		SetStatus(LOCTEXT("ConnectionLost", "The connection to the host was lost"));
	}
}

#undef LOCTEXT_NAMESPACE
