// Four Facing Fear

#include "LookEditorWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "HandFonts.h"
#include "IndexedButton.h"
#include "Settings/FourFacingFearSettings.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "LookEditor"

namespace FourFacingFearLookEditor
{
	const FLinearColor ButtonColor(0.75f, 0.63f, 0.40f);
	const FLinearColor RandomColor(0.95f, 0.48f, 0.05f);
	constexpr float LabelWidth = 118.0f;
	constexpr float ArrowWidth = 46.0f;
	constexpr float ChoiceWidth = 170.0f;
	constexpr float ColorWidth = 50.0f;
}

UFourFacingFearSettings* ULookEditorWidget::GetSettings() const
{
	return GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();
}

const AFourFacingFearPlayerState* ULookEditorWidget::GetPlayerInfo() const
{
	return Cast<AFourFacingFearPlayerState>(GetOwningPlayerState());
}

void ULookEditorWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	using namespace FourFacingFearLookEditor;

	UVerticalBox* Rows = WidgetTree->ConstructWidget<UVerticalBox>();
	WidgetTree->RootWidget = Rows;

	for (int32 PartIndex = 0; PartIndex < FPlayerLook::NumParts; ++PartIndex)
	{
		const ELookPart Part = static_cast<ELookPart>(PartIndex);
		UHorizontalBox* Row = AddRow(*Rows, Part);
		if (Part == ELookPart::Color)
		{
			ChoiceTexts.Add(nullptr);
			for (int32 Color = 0; Color < FPlayerLook::NumColors; ++Color)
			{
				UTextBlock* Label = MakeLabel(FText::GetEmpty(), 17.0f, FLinearColor::White);
				Label->SetShadowOffset(FVector2D(1.5, 1.5));
				Label->SetShadowColorAndOpacity(FLinearColor::Black);
				UIndexedButton* Button = MakeButton(Label, Color, &ULookEditorWidget::HandleColorClicked);
				Button->SetBackgroundColor(FPlayerLook::GetScreenColor(Color));
				ColorTexts.Add(Label);
				ColorButtons.Add(Button);
				AddToRow(*Row, Button, ColorWidth);
			}
			continue;
		}

		UTextBlock* ChoiceText = MakeLabel(FText::GetEmpty(), 21.0f, FLinearColor::White);
		ChoiceTexts.Add(ChoiceText);
		AddToRow(*Row, MakeButton(MakeLabel(INVTEXT("<"), 19.0f, FLinearColor::Black), PartIndex * 2, &ULookEditorWidget::HandleArrowClicked), ArrowWidth);
		AddToRow(*Row, ChoiceText, ChoiceWidth);
		AddToRow(*Row, MakeButton(MakeLabel(INVTEXT(">"), 19.0f, FLinearColor::Black), PartIndex * 2 + 1, &ULookEditorWidget::HandleArrowClicked), ArrowWidth);
	}

	UIndexedButton* RandomButton = MakeButton(MakeLabel(LOCTEXT("Randomize", "Randomize"), 24.0f, FLinearColor::Black), 0, &ULookEditorWidget::HandleRandomClicked);
	RandomButton->SetBackgroundColor(RandomColor);
	Rows->AddChildToVerticalBox(RandomButton)->SetPadding(FMargin(4.0f, 8.0f, 4.0f, 0.0f));

	Refresh();
}

void ULookEditorWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// The teammates change their color too
	Refresh();
}

void ULookEditorWidget::NativeDestruct()
{
	if (GetGameInstance())
	{
		GetSettings()->Save();
	}

	Super::NativeDestruct();
}

UTextBlock* ULookEditorWidget::MakeLabel(const FText& Text, float FontSize, const FLinearColor& Color)
{
	const UFont* Font = FHandFonts::GetText();
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
	Label->SetText(Text);
	Label->SetFont(Font ? FSlateFontInfo(Font, FontSize, TEXT("Default")) : FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), FontSize));
	Label->SetColorAndOpacity(FSlateColor(Color));
	Label->SetJustification(ETextJustify::Center);
	return Label;
}

UIndexedButton* ULookEditorWidget::MakeButton(UTextBlock* Label, int32 Index, void (ULookEditorWidget::*Handler)(int32))
{
	UIndexedButton* Button = WidgetTree->ConstructWidget<UIndexedButton>();
	Button->Setup(Index, FOnIndexedButtonClicked::CreateUObject(this, Handler));
	Button->SetBackgroundColor(FourFacingFearLookEditor::ButtonColor);
	Button->AddChild(Label);
	return Button;
}

UHorizontalBox* ULookEditorWidget::AddRow(UVerticalBox& Rows, ELookPart Part)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Rows.AddChildToVerticalBox(Row);
	AddToRow(*Row, MakeLabel(FPlayerLook::GetPartName(Part), 21.0f, FLinearColor(0.90f, 0.76f, 0.46f)), FourFacingFearLookEditor::LabelWidth);
	return Row;
}

void ULookEditorWidget::AddToRow(UHorizontalBox& Row, UWidget* Content, float ContentWidth)
{
	USizeBox* ContentSize = WidgetTree->ConstructWidget<USizeBox>();
	ContentSize->SetWidthOverride(ContentWidth);
	ContentSize->AddChild(Content);

	UHorizontalBoxSlot* RowSlot = Row.AddChildToHorizontalBox(ContentSize);
	RowSlot->SetPadding(FMargin(4.0f, 3.0f));
	RowSlot->SetVerticalAlignment(VAlign_Center);
}

void ULookEditorWidget::HandleColorClicked(int32 Color)
{
	FPlayerLook Look = GetSettings()->GetLook();
	Look.Set(ELookPart::Color, Color);
	Apply(Look, true);
}

void ULookEditorWidget::HandleArrowClicked(int32 Index)
{
	const ELookPart Part = static_cast<ELookPart>(Index / 2);
	FPlayerLook Look = GetSettings()->GetLook();
	Look.Set(Part, Look.Get(Part) + (Index % 2 == 0 ? -1 : 1));
	Apply(Look, false);
}

void ULookEditorWidget::HandleRandomClicked(int32 Index)
{
	Apply(FPlayerLook::MakeRandom(), true);
}

void ULookEditorWidget::Apply(const FPlayerLook& NewLook, bool bNewColor)
{
	GetSettings()->SetLook(NewLook);

	AFourFacingFearPlayerController* PlayerController = GetOwningPlayer<AFourFacingFearPlayerController>();
	const AFourFacingFearPlayerState* PlayerInfo = GetPlayerInfo();
	if (PlayerController && PlayerInfo)
	{
		// The color they had to take keeps being theirs, until they ask for another one
		FPlayerLook Asked = NewLook;
		if (!bNewColor)
		{
			Asked.Set(ELookPart::Color, PlayerInfo->GetLook().Get(ELookPart::Color));
		}
		PlayerController->ServerSetLook(Asked);
	}
	Refresh();
}

void ULookEditorWidget::Refresh()
{
	const FPlayerLook& Look = GetSettings()->GetLook();
	for (int32 Index = 0; Index < ChoiceTexts.Num(); ++Index)
	{
		if (ChoiceTexts[Index])
		{
			const ELookPart Part = static_cast<ELookPart>(Index);
			ChoiceTexts[Index]->SetText(FPlayerLook::GetChoiceName(Part, Look.Get(Part)));
		}
	}

	// Who has each color?
	const AFourFacingFearPlayerState* PlayerInfo = GetPlayerInfo();
	const int32 OwnColor = PlayerInfo ? PlayerInfo->GetLook().Get(ELookPart::Color) : Look.Get(ELookPart::Color);
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	for (int32 Color = 0; Color < ColorButtons.Num(); ++Color)
	{
		FString Holder;
		if (PlayerInfo && GameState)
		{
			for (const APlayerState* PlayerState : GameState->PlayerArray)
			{
				const AFourFacingFearPlayerState* Other = Cast<AFourFacingFearPlayerState>(PlayerState);
				if (Other && Other != PlayerInfo && Other->HasLook() && Other->GetLook().Get(ELookPart::Color) == Color)
				{
					Holder = Other->GetPlayerName().Left(3).ToUpper();
				}
			}
		}
		ColorButtons[Color]->SetIsEnabled(Holder.IsEmpty());
		ColorTexts[Color]->SetText(Color == OwnColor ? LOCTEXT("You", "YOU") : FText::FromString(Holder.IsEmpty() ? TEXT(" ") : Holder));
	}
}

#undef LOCTEXT_NAMESPACE
