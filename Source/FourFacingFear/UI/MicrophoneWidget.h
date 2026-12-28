// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MicrophoneWidget.generated.h"

class UMicrophoneSubsystem;
class UProgressBar;
class UTextBlock;

/**
 *  Microphone picker with a level bar, used in the menus.
 */
UCLASS()
class FOURFACINGFEAR_API UMicrophoneWidget : public UUserWidget
{
	GENERATED_BODY()

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:

	UFUNCTION()
	void HandleClicked();

	UMicrophoneSubsystem* GetMicrophones() const;
	void UpdateLabel();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DeviceLabel;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> LevelBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MessageText;

	/** Highest recent level, which slowly falls down */
	float RecentLevel = 0.0f;
};
