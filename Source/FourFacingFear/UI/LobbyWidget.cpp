// Four Facing Fear

#include "LobbyWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "FourFacingFearGameMode.h"
#include "GameFramework/GameStateBase.h"
#include "Online/FourFacingFearSessionSubsystem.h"

#define LOCTEXT_NAMESPACE "Lobby"

FText ULobbyWidget::GetTitle() const
{
	return LOCTEXT("Title", "GET READY");
}

void ULobbyWidget::BuildMenu()
{
	CountText = AddText(FText::GetEmpty(), 22.0f);

	// Only the machine of the host has a game mode
	const bool bHost = GetWorld()->GetAuthGameMode() != nullptr;
	if (bHost)
	{
		UButton* StartButton = AddButton(LOCTEXT("Start", "Start the game"));
		StartButton->SetBackgroundColor(FLinearColor(0.2f, 1.0f, 0.3f));
		StartButton->OnClicked.AddDynamic(this, &ULobbyWidget::HandleStartClicked);
	}
	AddButton(LOCTEXT("Invite", "Invite a friend"))->OnClicked.AddDynamic(this, &ULobbyWidget::HandleInviteClicked);
	AddButton(LOCTEXT("Settings", "Settings"))->OnClicked.AddDynamic(this, &ULobbyWidget::HandleSettingsClicked);
	AddButton(LOCTEXT("Leave", "Leave the game"))->OnClicked.AddDynamic(this, &ULobbyWidget::HandleLeaveClicked);

	HelpText = AddText(bHost ? LOCTEXT("HostHelp", "Your friends can join at any time") : LOCTEXT("GuestHelp", "Waiting for the host to start"), 14.0f);
	HelpText->SetAutoWrapText(true);
}

void ULobbyWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (const AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		CountText->SetText(FText::Format(LOCTEXT("Count", "Players  {0} / {1}"), GameState->PlayerArray.Num(), UFourFacingFearSessionSubsystem::MaxPlayers));
	}
}

void ULobbyWidget::HandleStartClicked()
{
	if (AFourFacingFearGameMode* GameMode = GetWorld()->GetAuthGameMode<AFourFacingFearGameMode>())
	{
		GameMode->BeginRun();
	}
}

void ULobbyWidget::HandleInviteClicked()
{
	if (!GetSessionSubsystem()->ShowInviteUI())
	{
		HelpText->SetText(LOCTEXT("NoInvite", "Use your Steam friends list to send an invitation"));
	}
}

void ULobbyWidget::HandleLeaveClicked()
{
	GetSessionSubsystem()->ReturnToMainMenu();
}

#undef LOCTEXT_NAMESPACE
