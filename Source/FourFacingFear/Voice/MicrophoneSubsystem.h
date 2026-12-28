// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MicrophoneSubsystem.generated.h"

class IVoiceCapture;

/**
 *  Lists the microphones, remembers the one the player picked and makes the voice chat use it.
 *  Also measures the microphone level for the menus, even outside of a game.
 */
UCLASS()
class FOURFACINGFEAR_API UMicrophoneSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Name of the microphone in use, or an empty string if there is none */
	FString GetActiveDevice() const;

	const TArray<FString>& GetDevices() const { return Devices; }
	const FString& GetDefaultDevice() const { return DefaultDevice; }

	/** Switches to a microphone, and remembers it for the next launches */
	void SelectDevice(const FString& DeviceName);

	/** Looks for microphones that were plugged or unplugged */
	void RefreshDevices();

	/** The level can be read between these two calls */
	void StartTest();
	void StopTest();

	/** False if the microphone could not be opened */
	bool IsTestRunning() const { return TestCapture.IsValid(); }

	/** Current level, from 0 to 1. Must be called regularly while testing */
	float UpdateTestLevel();

	/** Current level of the voice sent to the other players, from 0 to 1. 0 when the microphone is off */
	float GetVoiceChatLevel() const;

	/** Level above which the voice chat sends the voice */
	static float GetVoiceThreshold();

private:

	bool Tick(float DeltaTime);

	/** Microphone opened by the voice chat, or null outside of a session */
	TSharedPtr<IVoiceCapture>* FindVoiceChatCapture() const;

	/** The engine always opens the first microphone it finds: replace it by the active one */
	void ApplyToVoiceChat();

	TArray<FString> Devices;
	FString DefaultDevice;
	FString SelectedDevice;

	TSharedPtr<IVoiceCapture> TestCapture;
	TArray<uint8> TestBuffer;

	/** Capture already set up by this class */
	TWeakPtr<IVoiceCapture> AppliedCapture;
	FString AppliedDevice;

	FTSTicker::FDelegateHandle TickerHandle;
};
