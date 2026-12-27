// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "MenuWidgetBase.h"
#include "MainMenuWidget.generated.h"

DECLARE_DELEGATE_OneParam(FOnGameButtonClicked, int32);

/** Button of the game list, which knows its position in the list */
UCLASS()
class FOURFACINGFEAR_API UGameListButton : public UButton
{
	GENERATED_BODY()

public:

	void Setup(int32 InIndex, FOnGameButtonClicked InOnGameClicked);

private:

	UFUNCTION()
	void HandleClicked();

	int32 Index = INDEX_NONE;
	FOnGameButtonClicked OnGameClicked;
};

/**
 *  Host, join or quit.
 */
UCLASS()
class FOURFACINGFEAR_API UMainMenuWidget : public UMenuWidgetBase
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
