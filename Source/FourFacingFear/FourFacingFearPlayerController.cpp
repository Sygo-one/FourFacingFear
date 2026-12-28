// Copyright Epic Games, Inc. All Rights Reserved.


#include "FourFacingFearPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "FourFacingFearCameraManager.h"
#include "Blueprint/UserWidget.h"
#include "FourFacingFear.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "Components/InputComponent.h"
#include "Engine/GameInstance.h"
#include "EnhancedInputComponent.h"
#include "Horror/HouseAmbience.h"
#include "InputCoreTypes.h"
#include "Settings/FourFacingFearSettings.h"
#include "TimerManager.h"
#include "UI/PauseMenuWidget.h"
#include "UI/PlayerListWidget.h"
#include "Voice/ShoutDetectorComponent.h"

AFourFacingFearPlayerController::AFourFacingFearPlayerController()
{
	// set the player camera manager class
	PlayerCameraManagerClass = AFourFacingFearCameraManager::StaticClass();

	ShoutDetector = CreateDefaultSubobject<UShoutDetectorComponent>(TEXT("ShoutDetector"));
}

void AFourFacingFearPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// the main menu leaves the cursor visible
	if (IsLocalPlayerController())
	{
		SetShowMouseCursor(false);
		SetInputMode(FInputModeGameOnly());

		GetGameInstance()->GetSubsystem<UFourFacingFearSettings>()->ApplyMainVolume();
		ShoutDetector->OnShout.AddUObject(this, &AFourFacingFearPlayerController::HandleShout);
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

		UFourFacingFearSettings* GameSettings = GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();

		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
		{
			EnhancedInputComponent->BindAction(GameSettings->GetPlayerListAction(), ETriggerEvent::Started, this, &AFourFacingFearPlayerController::ShowPlayerList);
			EnhancedInputComponent->BindAction(GameSettings->GetPlayerListAction(), ETriggerEvent::Completed, this, &AFourFacingFearPlayerController::HidePlayerList);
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

void AFourFacingFearPlayerController::HandleShout()
{
	ServerReportShout();
}

void AFourFacingFearPlayerController::ServerReportShout_Implementation()
{
	AHouseAmbience* Ambience = AHouseAmbience::Get(GetWorld());
	if (Ambience && GetPawn())
	{
		Ambience->HearShout(GetPawn());
	}
}

void AFourFacingFearPlayerController::MuteVoiceFor(float Seconds)
{
	if (!HasAuthority() || Seconds <= 0.0f)
	{
		return;
	}

	// a shorter mute never replaces a longer one
	if (GetWorldTimerManager().GetTimerRemaining(MuteTimerHandle) < Seconds)
	{
		ClientSetVoiceEnabled(false);
		GetWorldTimerManager().SetTimer(MuteTimerHandle, this, &AFourFacingFearPlayerController::RestoreVoice, Seconds, false);
	}
}

void AFourFacingFearPlayerController::RestoreVoice()
{
	if (HasAuthority())
	{
		GetWorldTimerManager().ClearTimer(MuteTimerHandle);
		ClientSetVoiceEnabled(true);
	}
}

void AFourFacingFearPlayerController::ClientSetVoiceEnabled_Implementation(bool bEnabled)
{
	UE_LOG(LogFourFacingFear, Log, TEXT("Voice of the local player: %s"), bEnabled ? TEXT("on") : TEXT("off"));
	ToggleSpeaking(bEnabled);
}

void AFourFacingFearPlayerController::TogglePauseMenu()
{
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
