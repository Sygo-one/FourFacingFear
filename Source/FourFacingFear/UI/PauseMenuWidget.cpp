// Four Facing Fear

#include "PauseMenuWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "FourFacingFearPlayerController.h"
#include "Online/FourFacingFearSessionSubsystem.h"
#include "PlayerListWidget.h"
#include "PlayerVolumeWidget.h"

#define LOCTEXT_NAMESPACE "PauseMenu"

void UPauseMenuWidget::BuildMenu()
{
	Column->AddChildToVerticalBox(CreateWidget<UPlayerListWidget>(this))->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
	Column->AddChildToVerticalBox(CreateWidget<UPlayerVolumeWidget>(this))->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));

	AddButton(LOCTEXT("Resume", "Resume"))->OnClicked.AddDynamic(this, &UPauseMenuWidget::HandleResumeClicked);
	AddButton(LOCTEXT("Invite", "Invite a friend"))->OnClicked.AddDynamic(this, &UPauseMenuWidget::HandleInviteClicked);
	AddButton(LOCTEXT("Settings", "Settings"))->OnClicked.AddDynamic(this, &UPauseMenuWidget::HandleSettingsClicked);
	AddButton(LOCTEXT("Leave", "Leave the game"))->OnClicked.AddDynamic(this, &UPauseMenuWidget::HandleLeaveClicked);
	AddButton(LOCTEXT("Quit", "Quit to desktop"))->OnClicked.AddDynamic(this, &UPauseMenuWidget::HandleQuitClicked);
	MessageText = AddText(FText::GetEmpty(), 18.0f);
}

void UPauseMenuWidget::HandleResumeClicked()
{
	if (AFourFacingFearPlayerController* PlayerController = GetOwningPlayer<AFourFacingFearPlayerController>())
	{
		PlayerController->TogglePauseMenu();
	}
}

void UPauseMenuWidget::HandleInviteClicked()
{
	if (!GetSessionSubsystem()->ShowInviteUI())
	{
		MessageText->SetText(LOCTEXT("NoInvite", "Use your Steam friends list to send an invitation"));
	}
}

void UPauseMenuWidget::HandleLeaveClicked()
{
	GetSessionSubsystem()->ReturnToMainMenu();
}

#undef LOCTEXT_NAMESPACE
