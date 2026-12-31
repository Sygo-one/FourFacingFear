// Four Facing Fear

#include "StageMenuWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/Font.h"
#include "HandFonts.h"
#include "LookEditorWidget.h"

#define LOCTEXT_NAMESPACE "StageMenu"

FText UStageMenuWidget::GetTitle() const
{
	return LOCTEXT("Title", "FOUR FACING FEAR");
}

FSlateFontInfo UStageMenuWidget::GetTextFont(float FontSize, bool bBig) const
{
	const UFont* Font = bBig ? FHandFonts::GetTitle() : FHandFonts::GetText();
	return Font ? FSlateFontInfo(Font, FontSize, TEXT("Default")) : Super::GetTextFont(FontSize, bBig);
}

FReply UStageMenuWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return FReply::Handled();
}

void UStageMenuWidget::BuildFrame()
{
	// Invisible, but it receives the clicks
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor::Transparent);
	Background->SetPadding(FMargin(0.0f));
	Background->SetHorizontalAlignment(HAlign_Fill);
	Background->SetVerticalAlignment(VAlign_Fill);
	WidgetTree->RootWidget = Background;

	UOverlay* Screen = WidgetTree->ConstructWidget<UOverlay>();
	Background->SetContent(Screen);

	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>();
	Title->SetText(GetTitle());
	Title->SetFont(GetTextFont(54.0f, true));
	Title->SetColorAndOpacity(FSlateColor(FLinearColor(0.90f, 0.76f, 0.46f)));
	Title->SetShadowOffset(FVector2D(4.0, 4.0));
	Title->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.9f));
	UOverlaySlot* TitleSlot = Screen->AddChildToOverlay(Title);
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	TitleSlot->SetVerticalAlignment(VAlign_Top);
	TitleSlot->SetPadding(FMargin(0.0f, 14.0f));

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
	Panel->SetPadding(FMargin(26.0f, 14.0f));
	UOverlaySlot* PanelSlot = Screen->AddChildToOverlay(Panel);
	PanelSlot->SetHorizontalAlignment(HAlign_Center);
	PanelSlot->SetVerticalAlignment(VAlign_Bottom);
	PanelSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));

	UHorizontalBox* Sides = WidgetTree->ConstructWidget<UHorizontalBox>();
	Panel->SetContent(Sides);

	ULookEditorWidget* LookEditor = CreateWidget<ULookEditorWidget>(this);
	UHorizontalBoxSlot* EditorSlot = Sides->AddChildToHorizontalBox(LookEditor);
	EditorSlot->SetVerticalAlignment(VAlign_Center);
	EditorSlot->SetPadding(FMargin(0.0f, 0.0f, 34.0f, 0.0f));

	USizeBox* ColumnSize = WidgetTree->ConstructWidget<USizeBox>();
	ColumnSize->SetWidthOverride(330.0f);
	Sides->AddChildToHorizontalBox(ColumnSize)->SetVerticalAlignment(VAlign_Center);

	Column = WidgetTree->ConstructWidget<UVerticalBox>();
	ColumnSize->AddChild(Column);
}

#undef LOCTEXT_NAMESPACE
