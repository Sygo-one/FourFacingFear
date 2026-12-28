// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MicrophoneWidget.generated.h"

class UMicrophoneSubsystem;
class UProgressBar;
class UScrollBox;
class UTextBlock;

/**
 *  List of the microphones with a level bar, used in the menus.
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

	void HandleDeviceClicked(int32 Index);
	void RebuildList();
	void UpdateMessage();

	UMicrophoneSubsystem* GetMicrophones() const;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> DeviceList;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> LevelBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MessageText;

	/** Devices shown in the list */
	TArray<FString> ShownDevices;

	/** Highest recent level, which slowly falls down */
	float RecentLevel = 0.0f;
	float TimeToRefresh = 0.0f;
};
