// Copyright Epic Games, Inc. All Rights Reserved.


#include "FourFacingFearPlayerController.h"
#include "Den/ArmWrestling.h"
#include "Den/CaptivityComponent.h"
#include "Den/DrinkingDuel.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "FourFacingFearCameraManager.h"
#include "Blueprint/UserWidget.h"
#include "FourFacingFear.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearGameMode.h"
#include "FourFacingFearGameState.h"
#include "FourFacingFearPlayerState.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "Components/InputComponent.h"
#include "Engine/GameInstance.h"
#include "EnhancedInputComponent.h"
#include "Horror/HouseAmbience.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Players/LookStage.h"
#include "Settings/FourFacingFearSettings.h"
#include "Sound/SoundWave.h"
#include "UI/LobbyWidget.h"
#include "UI/PauseMenuWidget.h"
#include "UI/PlayerListWidget.h"
#include "Voice/WalkieTalkieComponent.h"

AFourFacingFearPlayerController::AFourFacingFearPlayerController()
{
	// set the player camera manager class
	PlayerCameraManagerClass = AFourFacingFearCameraManager::StaticClass();

	WalkieTalkie = CreateDefaultSubobject<UWalkieTalkieComponent>(TEXT("WalkieTalkie"));
}

void AFourFacingFearPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// the main menu leaves the cursor visible
	if (IsLocalPlayerController())
	{
		SetShowMouseCursor(false);
		SetInputMode(FInputModeGameOnly());

		const UFourFacingFearSettings* GameSettings = GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();
		GameSettings->ApplyMainVolume();
		ServerSetLook(GameSettings->GetLook());
	}

	// only spawn touch controls on local player controllers
	if (ShouldUseTouchControls() && IsLocalPlayerController())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogFourFacingFear, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void AFourFacingFearPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Escape stops the game in the editor, so P does the same thing
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AFourFacingFearPlayerController::TogglePauseMenu);
		InputComponent->BindKey(EKeys::P, IE_Pressed, this, &AFourFacingFearPlayerController::TogglePauseMenu);

#if !UE_BUILD_SHIPPING
		InputComponent->BindKey(EKeys::F6, IE_Pressed, this, &AFourFacingFearPlayerController::PressSkipPuzzle);
		InputComponent->BindKey(EKeys::F7, IE_Pressed, this, &AFourFacingFearPlayerController::PressLeaveDen);
#endif

		UFourFacingFearSettings* GameSettings = GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();

		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
		{
			EnhancedInputComponent->BindAction(GameSettings->GetPlayerListAction(), ETriggerEvent::Started, this, &AFourFacingFearPlayerController::ShowPlayerList);
			EnhancedInputComponent->BindAction(GameSettings->GetPlayerListAction(), ETriggerEvent::Completed, this, &AFourFacingFearPlayerController::HidePlayerList);

			EnhancedInputComponent->BindAction(GameSettings->GetRadioAction(), ETriggerEvent::Started, WalkieTalkie.Get(), &UWalkieTalkieComponent::StartTalking);
			EnhancedInputComponent->BindAction(GameSettings->GetRadioAction(), ETriggerEvent::Completed, WalkieTalkie.Get(), &UWalkieTalkieComponent::StopTalking);
			EnhancedInputComponent->BindAction(GameSettings->GetRadioAction(), ETriggerEvent::Canceled, WalkieTalkie.Get(), &UWalkieTalkieComponent::StopTalking);
		}

		GameSettings->OnKeysChanged.RemoveAll(this);
		GameSettings->OnKeysChanged.AddUObject(this, &AFourFacingFearPlayerController::ApplyKeys);
		ApplyKeys();
	}
}

void AFourFacingFearPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (UFourFacingFearSettings* GameSettings = GameInstance ? GameInstance->GetSubsystem<UFourFacingFearSettings>() : nullptr)
	{
		GameSettings->OnKeysChanged.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AFourFacingFearPlayerController::ApplyKeys()
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Subsystem)
	{
		return;
	}

	for (const UInputMappingContext* OldContext : AppliedContexts)
	{
		Subsystem->RemoveMappingContext(OldContext);
	}
	AppliedContexts.Reset();

	UFourFacingFearSettings* GameSettings = GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();

	for (const UInputMappingContext* CurrentContext : DefaultMappingContexts)
	{
		if (CurrentContext)
		{
			AppliedContexts.Add(GameSettings->MakeMappingContext(CurrentContext));
		}
	}

	// only add these IMCs if we're not using mobile touch input
	if (!ShouldUseTouchControls())
	{
		for (const UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
		{
			if (CurrentContext)
			{
				AppliedContexts.Add(GameSettings->MakeMappingContext(CurrentContext));
			}
		}
	}

	AppliedContexts.Add(GameSettings->MakeExtraMappingContext());

	for (const UInputMappingContext* NewContext : AppliedContexts)
	{
		Subsystem->AddMappingContext(NewContext, 0);
	}
}

void AFourFacingFearPlayerController::ShowPlayerList()
{
	if (!PlayerList)
	{
		PlayerList = CreateWidget<UPlayerListWidget>(this);
	}

	if (PlayerList && !PlayerList->IsInViewport())
	{
		PlayerList->AddToViewport(5);

		// Top left corner, as big as its content
		PlayerList->SetAnchorsInViewport(FAnchors(0.0f, 0.0f));
		PlayerList->SetAlignmentInViewport(FVector2D::ZeroVector);
		PlayerList->SetPositionInViewport(FVector2D(40.0, 40.0), false);
	}
}

void AFourFacingFearPlayerController::HidePlayerList()
{
	if (PlayerList)
	{
		PlayerList->RemoveFromParent();
	}
}

void AFourFacingFearPlayerController::ServerAnswerBoar_Implementation(int32 MoveId, EWrestlingAnswer Answer)
{
	if (AArmWrestling* Match = AArmWrestling::GetMatchOf(GetPawn()))
	{
		Match->HandleAnswer(GetPawn(), MoveId, Answer);
	}
}

void AFourFacingFearPlayerController::ServerReportDrinking_Implementation(float Progress, bool bPouring, bool bCaught)
{
	if (ADrinkingDuel* Duel = ADrinkingDuel::GetDuelOf(GetPawn()))
	{
		Duel->HandleReport(GetPawn(), Progress, bPouring, bCaught);
	}
}

void AFourFacingFearPlayerController::ServerSkipPuzzle_Implementation()
{
#if !UE_BUILD_SHIPPING
	const AFourFacingFearGameState* EscapeState = GetWorld()->GetGameState<AFourFacingFearGameState>();
	UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	if (Captivity && EscapeState && EscapeState->IsRunInProgress())
	{
		Captivity->SkipPuzzle();
	}
#endif
}

void AFourFacingFearPlayerController::ServerLeaveDen_Implementation()
{
#if !UE_BUILD_SHIPPING
	if (UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld()))
	{
		Captivity->ReleasePlayer(Cast<AFourFacingFearCharacter>(GetPawn()), TEXT("TEST: YOU ARE OUT."));
	}
#endif
}

void AFourFacingFearPlayerController::ServerSetOnRadio_Implementation(bool bNewOnRadio)
{
	if (AFourFacingFearPlayerState* PlayerInfo = GetPlayerState<AFourFacingFearPlayerState>())
	{
		PlayerInfo->SetOnRadio(bNewOnRadio);
	}
}

void AFourFacingFearPlayerController::ClientShowMessage_Implementation(const FString& Text, FLinearColor Color)
{
	Message = Text;
	MessageColor = Color;
	MessageEndTime = GetWorld()->GetTimeSeconds() + MessageDuration;
}

void AFourFacingFearPlayerController::ClientPlaySoundByName_Implementation(const FString& SoundName, float Volume)
{
	if (USoundWave* Sound = AHouseAmbience::LoadSound(*SoundName))
	{
		UGameplayStatics::PlaySound2D(this, Sound, Volume);
	}
}

void AFourFacingFearPlayerController::ShowSubtitle(const FString& Text)
{
	Subtitle = Text;
	SubtitleEndTime = GetWorld()->GetTimeSeconds() + 4.0f;
}

FString AFourFacingFearPlayerController::GetMessage() const
{
	return GetWorld()->GetTimeSeconds() < MessageEndTime ? Message : FString();
}

float AFourFacingFearPlayerController::GetMessageAge() const
{
	return GetWorld()->GetTimeSeconds() - (MessageEndTime - MessageDuration);
}

FString AFourFacingFearPlayerController::GetSubtitle() const
{
	return GetWorld()->GetTimeSeconds() < SubtitleEndTime ? Subtitle : FString();
}

void AFourFacingFearPlayerController::ServerSetLook_Implementation(const FPlayerLook& NewLook)
{
	const AFourFacingFearGameMode* GameMode = GetWorld()->GetAuthGameMode<AFourFacingFearGameMode>();
	AFourFacingFearPlayerState* PlayerInfo = GetPlayerState<AFourFacingFearPlayerState>();
	if (GameMode && PlayerInfo)
	{
		GameMode->ChooseLook(*PlayerInfo, NewLook);
	}
}

void AFourFacingFearPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	const AFourFacingFearGameState* EscapeState = GetWorld()->GetGameState<AFourFacingFearGameState>();
	const bool bWaiting = EscapeState && EscapeState->GetPhase() == EEscapePhase::WaitingToStart;
	if (bWaiting && !Lobby)
	{
		OpenLobby();
	}
	else if (EscapeState && !bWaiting && Lobby)
	{
		CloseLobby();
	}
}

void AFourFacingFearPlayerController::OpenLobby()
{
	Lobby = CreateWidget<ULobbyWidget>(this, ULobbyWidget::StaticClass());
	if (Lobby)
	{
		Lobby->AddToViewport(10);
		LobbyStage = ALookStage::Open(*this);

		SetShowMouseCursor(true);
		SetInputMode(FInputModeGameAndUI());
	}
}

void AFourFacingFearPlayerController::CloseLobby()
{
	Lobby->RemoveFromParent();
	Lobby = nullptr;

	if (LobbyStage)
	{
		LobbyStage->Close();
		LobbyStage = nullptr;
	}

	SetShowMouseCursor(false);
	SetInputMode(FInputModeGameOnly());
}

void AFourFacingFearPlayerController::TogglePauseMenu()
{
	// The lobby has everything the menu has
	if (Lobby)
	{
		return;
	}

	if (PauseMenu)
	{
		PauseMenu->RemoveFromParent();
		PauseMenu = nullptr;

		SetShowMouseCursor(false);
		SetInputMode(FInputModeGameOnly());
		return;
	}

	PauseMenu = CreateWidget<UPauseMenuWidget>(this, UPauseMenuWidget::StaticClass());

	if (PauseMenu)
	{
		PauseMenu->AddToViewport(10);

		SetShowMouseCursor(true);
		SetInputMode(FInputModeGameAndUI());
	}
}

bool AFourFacingFearPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
