// Four Facing Fear

#include "MainMenuGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Engine/GameInstance.h"
#include "MainMenuWidget.h"
#include "Online/FourFacingFearSessionSubsystem.h"
#include "Players/LookStage.h"
#include "Settings/FourFacingFearSettings.h"

void AMainMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	if (UMainMenuWidget* Menu = CreateWidget<UMainMenuWidget>(this, UMainMenuWidget::StaticClass()))
	{
		Menu->AddToViewport();
	}
	ALookStage::Open(*this);

	GetGameInstance()->GetSubsystem<UFourFacingFearSettings>()->ApplyMainVolume();

	SetShowMouseCursor(true);
	SetInputMode(FInputModeGameAndUI());

	GetGameInstance()->GetSubsystem<UFourFacingFearSessionSubsystem>()->HandleMainMenuOpened();
}

AMainMenuGameMode::AMainMenuGameMode()
{
	PlayerControllerClass = AMainMenuPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
}
