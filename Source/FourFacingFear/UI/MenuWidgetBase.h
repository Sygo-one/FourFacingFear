// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MenuWidgetBase.generated.h"

class UButton;
class UFourFacingFearSessionSubsystem;
class UPanelWidget;
class USettingsWidget;
class UTextBlock;
class UVerticalBox;

/**
 *  Base of the placeholder menus: a dark screen with a centered column, built entirely in C++.
 */
UCLASS(Abstract)
class FOURFACINGFEAR_API UMenuWidgetBase : public UUserWidget
{
	GENERATED_BODY()

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	/** Fills the column. Called once */
	virtual void BuildMenu() {}

	UTextBlock* AddText(const FText& Text, float FontSize);
	UButton* AddButton(const FText& Label);

	UFourFacingFearSessionSubsystem* GetSessionSubsystem() const;

	/** Opens the settings on top of this menu */
	UFUNCTION()
	void HandleSettingsClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Column;

private:

	UPROPERTY(Transient)
	TObjectPtr<USettingsWidget> SettingsMenu;
};
