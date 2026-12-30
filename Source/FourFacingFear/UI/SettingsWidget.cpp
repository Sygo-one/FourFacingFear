// Four Facing Fear

#include "SettingsWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/GameInstance.h"
#include "IndexedButton.h"
#include "MicrophoneWidget.h"
#include "Settings/FourFacingFearSettings.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "SettingsMenu"

namespace FourFacingFearSettingsMenu
{
	const FLinearColor ActiveColor(0.2f, 1.0f, 0.3f);
	const FLinearColor NormalColor(0.6f, 0.6f, 0.6f);
}

UFourFacingFearSettings* USettingsWidget::GetSettings() const
{
	return GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();
}

void USettingsWidget::BuildMenu()
{
	AddText(LOCTEXT("Title", "SETTINGS"), 36.0f);

	UHorizontalBox* PageRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(PageRow)->SetHorizontalAlignment(HAlign_Center);

	const FText PageNames[] = { LOCTEXT("Audio", "Audio"), LOCTEXT("Controls", "Controls") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(PageNames); ++Index)
	{
		UIndexedButton* Button = MakeButton(MakeLabel(PageNames[Index], 22.0f, FLinearColor::Black), Index, &USettingsWidget::HandlePageClicked);
		PageButtons.Add(Button);
		AddToRow(PageRow, Button, 220.0f);
	}

	// Always as big as the biggest page, so the screen does not move
	Pages = WidgetTree->ConstructWidget<UWidgetSwitcher>();
	USizeBox* PageSize = WidgetTree->ConstructWidget<USizeBox>();
	PageSize->SetWidthOverride(660.0f);
	PageSize->SetHeightOverride(630.0f);
	PageSize->AddChild(Pages);
	Column->AddChildToVerticalBox(PageSize)->SetPadding(FMargin(0.0f, 16.0f));

	UVerticalBox* AudioPage = WidgetTree->ConstructWidget<UVerticalBox>();
	Pages->AddChild(AudioPage);
	BuildAudioPage(AudioPage);

	UVerticalBox* ControlsPage = WidgetTree->ConstructWidget<UVerticalBox>();
	Pages->AddChild(ControlsPage);
	BuildControlsPage(ControlsPage);

	AddButton(LOCTEXT("Back", "Back"))->OnClicked.AddDynamic(this, &USettingsWidget::HandleBackClicked);

	Refresh();
}

void USettingsWidget::NativeDestruct()
{
	if (GetGameInstance())
	{
		GetSettings()->Save();
	}

	Super::NativeDestruct();
}

USlider* USettingsWidget::AddVolumeRow(UVerticalBox* Page, const FText& Name, float Volume, TObjectPtr<UTextBlock>& OutText)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Page->AddChildToVerticalBox(Row);
	AddToRow(Row, MakeLabel(Name, 18.0f, FLinearColor::White), 180.0f);

	USlider* VolumeSlider = WidgetTree->ConstructWidget<USlider>();
	VolumeSlider->SetValue(Volume);
	AddToRow(Row, VolumeSlider, 340.0f);

	OutText = MakeLabel(FText::GetEmpty(), 18.0f, FLinearColor::White);
	AddToRow(Row, OutText, 80.0f);
	return VolumeSlider;
}

void USettingsWidget::BuildAudioPage(UVerticalBox* Page)
{
	AddVolumeRow(Page, LOCTEXT("MainVolume", "Main volume"), GetSettings()->GetMainVolume(), VolumeText)
		->OnValueChanged.AddDynamic(this, &USettingsWidget::HandleVolumeChanged);
	AddVolumeRow(Page, LOCTEXT("MusicVolume", "Music volume"), GetSettings()->GetMusicVolume(), MusicVolumeText)
		->OnValueChanged.AddDynamic(this, &USettingsWidget::HandleMusicVolumeChanged);
	UpdateVolumeTexts();

	Page->AddChildToVerticalBox(CreateWidget<UMicrophoneWidget>(this));
}

void USettingsWidget::BuildControlsPage(UVerticalBox* Page)
{
	UHorizontalBox* LayoutRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Page->AddChildToVerticalBox(LayoutRow)->SetHorizontalAlignment(HAlign_Center);

	// Same order as EKeyLayout
	const FText LayoutNames[] = { LOCTEXT("Qwerty", "QWERTY"), LOCTEXT("Azerty", "AZERTY"), LOCTEXT("Custom", "Custom") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(LayoutNames); ++Index)
	{
		UIndexedButton* Button = MakeButton(MakeLabel(LayoutNames[Index], 16.0f, FLinearColor::Black), Index, &USettingsWidget::HandleLayoutClicked);
		LayoutButtons.Add(Button);
		AddToRow(LayoutRow, Button, 160.0f);
	}

	for (int32 Index = 0; Index < static_cast<int32>(EGameKey::Count); ++Index)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		Page->AddChildToVerticalBox(Row)->SetHorizontalAlignment(HAlign_Center);

		AddToRow(Row, MakeLabel(UFourFacingFearSettings::GetKeyLabel(static_cast<EGameKey>(Index)), 16.0f, FLinearColor::White), 260.0f);

		UTextBlock* KeyText = MakeLabel(FText::GetEmpty(), 16.0f, FLinearColor::Black);
		KeyTexts.Add(KeyText);
		AddToRow(Row, MakeButton(KeyText, Index, &USettingsWidget::HandleKeyClicked), 220.0f);
	}

	UTextBlock* Help = MakeLabel(LOCTEXT("Help", "Click a key to change it.\nMouse: look around   -   Arrows: also move   -   Escape: menu"), 14.0f, FLinearColor(0.6f, 0.6f, 0.6f));
	Help->SetJustification(ETextJustify::Center);
	Page->AddChildToVerticalBox(Help)->SetPadding(FMargin(0.0f, 14.0f));
}

UTextBlock* USettingsWidget::MakeLabel(const FText& Text, float FontSize, const FLinearColor& Color)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
	Label->SetText(Text);
	Label->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), FontSize));
	Label->SetColorAndOpacity(FSlateColor(Color));
	return Label;
}

UIndexedButton* USettingsWidget::MakeButton(UTextBlock* Label, int32 Index, void (USettingsWidget::*Handler)(int32))
{
	UIndexedButton* Button = WidgetTree->ConstructWidget<UIndexedButton>();
	Button->Setup(Index, FOnIndexedButtonClicked::CreateUObject(this, Handler));
	Button->SetBackgroundColor(FourFacingFearSettingsMenu::NormalColor);
	Button->AddChild(Label);
	return Button;
}

void USettingsWidget::AddToRow(UHorizontalBox* Row, UWidget* Content, float ContentWidth)
{
	USizeBox* ContentSize = WidgetTree->ConstructWidget<USizeBox>();
	ContentSize->SetWidthOverride(ContentWidth);
	ContentSize->AddChild(Content);

	UHorizontalBoxSlot* RowSlot = Row->AddChildToHorizontalBox(ContentSize);
	RowSlot->SetPadding(FMargin(6.0f, 4.0f));
	RowSlot->SetVerticalAlignment(VAlign_Center);
}

void USettingsWidget::HandlePageClicked(int32 Index)
{
	WaitingKey = INDEX_NONE;
	Pages->SetActiveWidgetIndex(Index);
	Refresh();
}

void USettingsWidget::HandleLayoutClicked(int32 Index)
{
	WaitingKey = INDEX_NONE;
	GetSettings()->SetKeyLayout(static_cast<EKeyLayout>(Index));
	Refresh();
}

void USettingsWidget::HandleKeyClicked(int32 Index)
{
	// The clicked button has the focus, so the next key goes through this widget first
	WaitingKey = Index;
	Refresh();
}

FReply USettingsWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (WaitingKey == INDEX_NONE)
	{
		return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
	}

	// These keys always do the same thing
	const FKey NewKey = InKeyEvent.GetKey();
	const bool bReserved = NewKey == EKeys::Up || NewKey == EKeys::Down || NewKey == EKeys::Left || NewKey == EKeys::Right;

	if (!bReserved)
	{
		// Escape cancels
		if (NewKey != EKeys::Escape)
		{
			GetSettings()->SetKey(static_cast<EGameKey>(WaitingKey), NewKey);
		}
		WaitingKey = INDEX_NONE;
		Refresh();
	}
	return FReply::Handled();
}

void USettingsWidget::HandleVolumeChanged(float Value)
{
	GetSettings()->SetMainVolume(Value);
	UpdateVolumeTexts();
}

void USettingsWidget::HandleMusicVolumeChanged(float Value)
{
	GetSettings()->SetMusicVolume(Value);
	UpdateVolumeTexts();
}

void USettingsWidget::HandleBackClicked()
{
	RemoveFromParent();
}

void USettingsWidget::UpdateVolumeTexts()
{
	const auto ShowPercent = [](UTextBlock* TextBlock, float Volume)
	{
		TextBlock->SetText(FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt32(Volume * 100.0f))));
	};
	ShowPercent(VolumeText, GetSettings()->GetMainVolume());
	ShowPercent(MusicVolumeText, GetSettings()->GetMusicVolume());
}

void USettingsWidget::Refresh()
{
	using namespace FourFacingFearSettingsMenu;

	const UFourFacingFearSettings* GameSettings = GetSettings();

	for (int32 Index = 0; Index < PageButtons.Num(); ++Index)
	{
		PageButtons[Index]->SetBackgroundColor(Index == Pages->GetActiveWidgetIndex() ? ActiveColor : NormalColor);
	}
	for (int32 Index = 0; Index < LayoutButtons.Num(); ++Index)
	{
		LayoutButtons[Index]->SetBackgroundColor(Index == static_cast<int32>(GameSettings->GetKeyLayout()) ? ActiveColor : NormalColor);
	}
	for (int32 Index = 0; Index < KeyTexts.Num(); ++Index)
	{
		KeyTexts[Index]->SetText(Index == WaitingKey
			? LOCTEXT("PressKey", "Press a key...")
			: GameSettings->GetKey(static_cast<EGameKey>(Index)).GetDisplayName());
	}
}

#undef LOCTEXT_NAMESPACE
