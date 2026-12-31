// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "StageMenuWidget.h"
#include "MainMenuWidget.generated.h"

/**
 *  Host, join or quit. The player can already change their look, for example before coming back in a game.
 */
UCLASS()
class FOURFACINGFEAR_API UMainMenuWidget : public UStageMenuWidget
{
	GENERATED_BODY()

protected:

	virtual void BuildMenu() override;
	virtual void NativeDestruct() override;

private:

	UFUNCTION()
	void HandleHostClicked();

	UFUNCTION()
	void HandleJoinClicked();

	void HandleStatusChanged(const FText& NewStatus);
	void HandleGamesFound(const TArray<FString>& HostNames);
	void HandleGameClicked(int32 Index);

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> GameList;
};
