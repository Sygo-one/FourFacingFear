// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerVolumeWidget.generated.h"

class APlayerState;
class USlider;
class UTextBlock;
class UVerticalBox;

/** Name of a player with a volume slider */
UCLASS()
class FOURFACINGFEAR_API UPlayerVolumeRow : public UUserWidget
{
	GENERATED_BODY()

public:

	void Setup(APlayerState* InPlayerState);

protected:

	virtual void NativeOnInitialized() override;

private:

	UFUNCTION()
	void HandleValueChanged(float Value);

	void UpdateText(float Volume);
	void AddColumn(UWidget* Content, float ColumnWidth);

	TWeakObjectPtr<APlayerState> PlayerState;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(Transient)
	TObjectPtr<USlider> VolumeSlider;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> VolumeText;
};

/**
 *  Voice volume of each of the other players.
 */
UCLASS()
class FOURFACINGFEAR_API UPlayerVolumeWidget : public UUserWidget
{
	GENERATED_BODY()

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Rows;

	/** Players shown in the list */
	TArray<TWeakObjectPtr<APlayerState>> ShownPlayers;
};
