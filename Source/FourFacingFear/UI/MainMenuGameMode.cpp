// Four Facing Fear

#include "MainMenuGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Engine/GameInstance.h"
#include "MainMenuWidget.h"
#include "Online/FourFacingFearSessionSubsystem.h"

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

	SetShowMouseCursor(true);
	SetInputMode(FInputModeGameAndUI());

	GetGameInstance()->GetSubsystem<UFourFacingFearSessionSubsystem>()->HandleMainMenuOpened();
}

AMainMenuGameMode::AMainMenuGameMode()
{
	PlayerControllerClass = AMainMenuPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
}
