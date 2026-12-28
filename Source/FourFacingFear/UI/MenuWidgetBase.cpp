// Four Facing Fear

#include "MenuWidgetBase.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Online/FourFacingFearSessionSubsystem.h"
#include "SettingsWidget.h"
#include "Styling/CoreStyle.h"

void UMenuWidgetBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;

	Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Column);

	BuildMenu();
}

UTextBlock* UMenuWidgetBase::AddText(const FText& Text, float FontSize)
{
	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>();
	TextBlock->SetText(Text);
	TextBlock->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), FontSize));
	TextBlock->SetJustification(ETextJustify::Center);

	Column->AddChildToVerticalBox(TextBlock)->SetPadding(FMargin(0.0f, 10.0f));
	return TextBlock;
}

UButton* UMenuWidgetBase::AddButton(const FText& Label)
{
	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>();
	TextBlock->SetText(Label);
	TextBlock->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 24.0f));
	TextBlock->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
	TextBlock->SetJustification(ETextJustify::Center);

	UButton* Button = WidgetTree->ConstructWidget<UButton>();
	Button->AddChild(TextBlock);

	Column->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 6.0f));
	return Button;
}

UFourFacingFearSessionSubsystem* UMenuWidgetBase::GetSessionSubsystem() const
{
	return GetGameInstance()->GetSubsystem<UFourFacingFearSessionSubsystem>();
}

void UMenuWidgetBase::NativeDestruct()
{
	// Never leave the settings open without their menu
	if (SettingsMenu)
	{
		SettingsMenu->RemoveFromParent();
		SettingsMenu = nullptr;
	}

	Super::NativeDestruct();
}

void UMenuWidgetBase::HandleSettingsClicked()
{
	SettingsMenu = CreateWidget<USettingsWidget>(GetOwningPlayer());

	if (SettingsMenu)
	{
		SettingsMenu->AddToViewport(20);
	}
}

void UMenuWidgetBase::HandleQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
