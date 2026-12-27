// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "MenuWidgetBase.h"
#include "PauseMenuWidget.generated.h"

/**
 *  In-game menu. The game keeps running behind it, as in any online game.
 */
UCLASS()
class FOURFACINGFEAR_API UPauseMenuWidget : public UMenuWidgetBase
{
	GENERATED_BODY()

protected:

	virtual void BuildMenu() override;

private:

	UFUNCTION()
	void HandleResumeClicked();

	UFUNCTION()
	void HandleInviteClicked();

	UFUNCTION()
	void HandleLeaveClicked();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MessageText;
};
