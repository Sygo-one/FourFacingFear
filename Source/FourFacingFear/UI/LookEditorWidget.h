// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Players/PlayerLook.h"
#include "LookEditorWidget.generated.h"

class AFourFacingFearPlayerState;
class UFourFacingFearSettings;
class UHorizontalBox;
class UIndexedButton;
class UTextBlock;
class UVerticalBox;

/**
 *  Changes the look of the player: color, eyes, mouth and hair, or everything at random.
 *  The result is shown by the stage behind the menu.
 */
UCLASS()
class FOURFACINGFEAR_API ULookEditorWidget : public UUserWidget
{
	GENERATED_BODY()

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

private:

	UTextBlock* MakeLabel(const FText& Text, float FontSize, const FLinearColor& Color);
	UIndexedButton* MakeButton(UTextBlock* Label, int32 Index, void (ULookEditorWidget::*Handler)(int32));
	UHorizontalBox* AddRow(UVerticalBox& Rows, ELookPart Part);
	void AddToRow(UHorizontalBox& Row, UWidget* Content, float ContentWidth);

	void HandleColorClicked(int32 Color);

	/** Two buttons for each part: the previous choice, then the next one */
	void HandleArrowClicked(int32 Index);
	void HandleRandomClicked(int32 Index);

	/** Saves the look, and sends it to the server if there is a game */
	void Apply(const FPlayerLook& NewLook, bool bNewColor);

	/** Shows the choices, and who has each color */
	void Refresh();

	UFourFacingFearSettings* GetSettings() const;

	/** Null in the main menu */
	const AFourFacingFearPlayerState* GetPlayerInfo() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UIndexedButton>> ColorButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> ColorTexts;

	/** One for each part. Null for the color */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> ChoiceTexts;
};
