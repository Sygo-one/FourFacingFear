// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "MenuWidgetBase.h"
#include "SettingsWidget.generated.h"

class UFourFacingFearSettings;
class UHorizontalBox;
class UIndexedButton;
class USlider;
class UWidgetSwitcher;

/**
 *  Settings screen, with an Audio page and a Controls page.
 */
UCLASS()
class FOURFACINGFEAR_API USettingsWidget : public UMenuWidgetBase
{
	GENERATED_BODY()

protected:

	virtual void BuildMenu() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:

	void BuildAudioPage(UVerticalBox* Page);
	void BuildControlsPage(UVerticalBox* Page);

	UTextBlock* MakeLabel(const FText& Text, float FontSize, const FLinearColor& Color);
	UIndexedButton* MakeButton(UTextBlock* Label, int32 Index, void (USettingsWidget::*Handler)(int32));

	/** Adds a widget with a fixed width to a row */
	void AddToRow(UHorizontalBox* Row, UWidget* Content, float ContentWidth);

	void HandlePageClicked(int32 Index);
	void HandleLayoutClicked(int32 Index);
	void HandleKeyClicked(int32 Index);

	/** Name, slider and percentage */
	USlider* AddVolumeRow(UVerticalBox* Page, const FText& Name, float Volume, TObjectPtr<UTextBlock>& OutText);

	UFUNCTION()
	void HandleVolumeChanged(float Value);

	UFUNCTION()
	void HandleMusicVolumeChanged(float Value);

	UFUNCTION()
	void HandleBackClicked();

	/** Shows the current page, layout and keys */
	void Refresh();
	void UpdateVolumeTexts();

	UFourFacingFearSettings* GetSettings() const;

	UPROPERTY(Transient)
	TObjectPtr<UWidgetSwitcher> Pages;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UIndexedButton>> PageButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UIndexedButton>> LayoutButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> KeyTexts;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> VolumeText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MusicVolumeText;

	/** Action waiting for its new key */
	int32 WaitingKey = INDEX_NONE;
};
