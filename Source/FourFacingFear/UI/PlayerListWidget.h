// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerListWidget.generated.h"

class UTextBlock;

/**
 *  Names of the players in the game, and who is talking.
 */
UCLASS()
class FOURFACINGFEAR_API UPlayerListWidget : public UUserWidget
{
	GENERATED_BODY()

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ListText;
};
