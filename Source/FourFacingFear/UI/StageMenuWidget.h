// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "MenuWidgetBase.h"
#include "StageMenuWidget.generated.h"

/**
 *  Menu under the stage where the players are shown: a big title at the top, then the look of the player
 *  and the buttons side by side at the bottom.
 */
UCLASS(Abstract)
class FOURFACINGFEAR_API UStageMenuWidget : public UMenuWidgetBase
{
	GENERATED_BODY()

protected:

	virtual void BuildFrame() override;
	virtual FSlateFontInfo GetTextFont(float FontSize, bool bBig) const override;

	virtual FText GetTitle() const;

	/** The clicks beside the buttons never reach the game */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
};
