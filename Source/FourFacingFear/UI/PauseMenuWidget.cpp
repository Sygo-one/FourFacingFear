// Four Facing Fear

#include "PauseMenuWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "FourFacingFearPlayerController.h"
#include "Online/FourFacingFearSessionSubsystem.h"

#define LOCTEXT_NAMESPACE "PauseMenu"

void UPauseMenuWidget::BuildMenu()
{
	AddButton(LOCTEXT("Resume", "Resume"))->OnClicked.AddDynamic(this, &UPauseMenuWidget::HandleResumeClicked);
	AddButton(LOCTEXT("Invite", "Invite a friend"))->OnClicked.AddDynamic(this, &UPauseMenuWidget::HandleInviteClicked);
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
