// Four Facing Fear

#include "MainMenuWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "MicrophoneWidget.h"
#include "Online/FourFacingFearSessionSubsystem.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "MainMenu"

void UGameListButton::Setup(int32 InIndex, FOnGameButtonClicked InOnGameClicked)
{
	Index = InIndex;
	OnGameClicked = InOnGameClicked;
	OnClicked.AddDynamic(this, &UGameListButton::HandleClicked);
}

void UGameListButton::HandleClicked()
{
	OnGameClicked.ExecuteIfBound(Index);
}

void UMainMenuWidget::BuildMenu()
{
	AddText(LOCTEXT("Title", "FOUR FACING FEAR"), 48.0f);

	AddButton(LOCTEXT("Host", "Host"))->OnClicked.AddDynamic(this, &UMainMenuWidget::HandleHostClicked);
	AddButton(LOCTEXT("Join", "Join"))->OnClicked.AddDynamic(this, &UMainMenuWidget::HandleJoinClicked);
	AddButton(LOCTEXT("Quit", "Quit"))->OnClicked.AddDynamic(this, &UMainMenuWidget::HandleQuitClicked);

	Column->AddChildToVerticalBox(CreateWidget<UMicrophoneWidget>(this));

	UFourFacingFearSessionSubsystem* Sessions = GetSessionSubsystem();
	StatusText = AddText(Sessions->GetStatus(), 18.0f);

	GameList = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(GameList);

	Sessions->OnStatusChanged.AddUObject(this, &UMainMenuWidget::HandleStatusChanged);
	Sessions->OnGamesFound.AddUObject(this, &UMainMenuWidget::HandleGamesFound);
}

void UMainMenuWidget::NativeDestruct()
{
	if (UFourFacingFearSessionSubsystem* Sessions = GetGameInstance() ? GetSessionSubsystem() : nullptr)
	{
		Sessions->OnStatusChanged.RemoveAll(this);
		Sessions->OnGamesFound.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UMainMenuWidget::HandleHostClicked()
{
	GetSessionSubsystem()->HostGame();
}

void UMainMenuWidget::HandleJoinClicked()
{
	GameList->ClearChildren();
	GetSessionSubsystem()->FindGames();
}

void UMainMenuWidget::HandleStatusChanged(const FText& NewStatus)
{
	StatusText->SetText(NewStatus);
}

void UMainMenuWidget::HandleGamesFound(const TArray<FString>& HostNames)
{
	GameList->ClearChildren();

	for (int32 Index = 0; Index < HostNames.Num(); ++Index)
	{
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
		Label->SetText(FText::Format(LOCTEXT("GameOf", "{0}'s game"), FText::FromString(HostNames[Index])));
		Label->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 20.0f));
		Label->SetColorAndOpacity(FSlateColor(FLinearColor::Black));

		UGameListButton* Button = WidgetTree->ConstructWidget<UGameListButton>();
		Button->Setup(Index, FOnGameButtonClicked::CreateUObject(this, &UMainMenuWidget::HandleGameClicked));
		Button->AddChild(Label);

		GameList->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 4.0f));
	}
}

void UMainMenuWidget::HandleGameClicked(int32 Index)
{
	GetSessionSubsystem()->JoinFoundGame(Index);
}

#undef LOCTEXT_NAMESPACE
