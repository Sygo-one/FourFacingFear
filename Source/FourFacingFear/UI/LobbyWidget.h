// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "StageMenuWidget.h"
#include "LobbyWidget.generated.h"

/**
 *  Before the run: the players change their look and invite their friends, until the host starts.
 */
UCLASS()
class FOURFACINGFEAR_API ULobbyWidget : public UStageMenuWidget
{
	GENERATED_BODY()

protected:

	virtual void BuildMenu() override;
	virtual FText GetTitle() const override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:

	UFUNCTION()
	void HandleStartClicked();

	UFUNCTION()
	void HandleInviteClicked();

	UFUNCTION()
	void HandleLeaveClicked();

	/** Number of players, then what everybody is waiting for */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HelpText;
};
