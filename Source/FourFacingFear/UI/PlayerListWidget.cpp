// Four Facing Fear

#include "PlayerListWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/VoiceInterface.h"
#include "Online/FourFacingFearSessionSubsystem.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "PlayerList"

void UPlayerListWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f));
	Background->SetPadding(FMargin(20.0f, 12.0f));
	WidgetTree->RootWidget = Background;

	ListText = WidgetTree->ConstructWidget<UTextBlock>();
	ListText->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 18.0f));
	Background->SetContent(ListText);
}

bool UPlayerListWidget::IsTalking(const APlayerState& PlayerState) const
{
	const IOnlineSubsystem* OnlineSubsystem = Online::GetSubsystem(GetWorld());
	const IOnlineVoicePtr Voice = OnlineSubsystem ? OnlineSubsystem->GetVoiceInterface() : nullptr;

	if (!Voice.IsValid() || !PlayerState.GetUniqueId().IsValid())
	{
		return false;
	}

	return &PlayerState == GetOwningPlayerState()
		? Voice->IsLocalPlayerTalking(0)
		: Voice->IsRemotePlayerTalking(*PlayerState.GetUniqueId());
}

void UPlayerListWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return;
	}

	FString List = FString::Printf(TEXT("PLAYERS  %d / %d"), GameState->PlayerArray.Num(), UFourFacingFearSessionSubsystem::MaxPlayers);

	for (const APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (PlayerState)
		{
			List += LINE_TERMINATOR + PlayerState->GetPlayerName();

			if (PlayerState == GetOwningPlayerState())
			{
				List += TEXT("  (you)");
			}
			if (IsTalking(*PlayerState))
			{
				List += TEXT("  - talking");
			}
		}
	}

	ListText->SetText(FText::FromString(List));
}

#undef LOCTEXT_NAMESPACE
