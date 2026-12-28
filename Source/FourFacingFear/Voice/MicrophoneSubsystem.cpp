// Four Facing Fear

#include "MicrophoneSubsystem.h"
#include "Engine/GameInstance.h"
#include "FourFacingFear.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/VoiceCapture.h"
#include "Misc/ConfigCacheIni.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "VoiceEngineImpl.h"
#include "VoiceInterfaceImpl.h"
#include "VoiceModule.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include <mmsystem.h>
#include <dsound.h>
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace FourFacingFearMicrophone
{
	const TCHAR* ConfigSection = TEXT("FourFacingFear.Microphone");
	const TCHAR* ConfigKey = TEXT("DeviceName");

	struct FDeviceList
	{
		TArray<FString> Names;
		FString DefaultName;
	};

#if PLATFORM_WINDOWS
	struct FEnumerationContext
	{
		FDeviceList* List = nullptr;
		GUID DefaultId = {};
		bool bHasDefault = false;
	};

	BOOL CALLBACK HandleDevice(LPGUID DeviceId, LPCWSTR Description, LPCWSTR Module, LPVOID UserData)
	{
		FEnumerationContext& Context = *static_cast<FEnumerationContext*>(UserData);

		// The first entry has no id: it is only an alias of the default device
		if (DeviceId)
		{
			const FString Name(Description);
			Context.List->Names.AddUnique(Name);

			if (Context.bHasDefault && FMemory::Memcmp(DeviceId, &Context.DefaultId, sizeof(GUID)) == 0)
			{
				Context.List->DefaultName = Name;
			}
		}
		return 1;
	}
#endif

	/** Same source and same names as the voice module of the engine */
	FDeviceList FindDevices()
	{
		FDeviceList List;

#if PLATFORM_WINDOWS
		FEnumerationContext Context;
		Context.List = &List;
		Context.bHasDefault = SUCCEEDED(::GetDeviceID(&DSDEVID_DefaultCapture, &Context.DefaultId));
		::DirectSoundCaptureEnumerateW(&HandleDevice, &Context);
#endif

		if (List.DefaultName.IsEmpty() && !List.Names.IsEmpty())
		{
			List.DefaultName = List.Names[0];
		}
		return List;
	}

	/** Gives access to protected members of the engine, which has no public way to choose the microphone */
	struct FVoiceInterfaceAccess : public FOnlineVoiceImpl
	{
		static IVoiceEnginePtr GetEngine(FOnlineVoiceImpl& Voice)
		{
			return Voice.*(&FVoiceInterfaceAccess::VoiceEngine);
		}
	};

	struct FVoiceEngineAccess : public FVoiceEngineImpl
	{
		static TSharedPtr<IVoiceCapture>& GetCapture(FVoiceEngineImpl& Engine)
		{
			TSharedPtr<IVoiceCapture>& (FVoiceEngineImpl::*Getter)() = &FVoiceEngineAccess::GetVoiceCapture;
			return (Engine.*Getter)();
		}
	};
}

void UMicrophoneSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	GConfig->GetString(FourFacingFearMicrophone::ConfigSection, FourFacingFearMicrophone::ConfigKey, SelectedDevice, GGameUserSettingsIni);
	RefreshDevices();
	UE_LOG(LogFourFacingFear, Log, TEXT("Microphones: %s. Default: '%s'. Using: '%s'"), *FString::Join(Devices, TEXT(", ")), *DefaultDevice, *GetActiveDevice());

	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UMicrophoneSubsystem::Tick), 0.5f);
}

void UMicrophoneSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
	StopTest();

	Super::Deinitialize();
}

void UMicrophoneSubsystem::RefreshDevices()
{
	const FourFacingFearMicrophone::FDeviceList List = FourFacingFearMicrophone::FindDevices();
	Devices = List.Names;
	DefaultDevice = List.DefaultName;
}

FString UMicrophoneSubsystem::GetActiveDevice() const
{
	return Devices.Contains(SelectedDevice) ? SelectedDevice : DefaultDevice;
}

void UMicrophoneSubsystem::SelectDevice(const FString& DeviceName)
{
	SelectedDevice = DeviceName;
	GConfig->SetString(FourFacingFearMicrophone::ConfigSection, FourFacingFearMicrophone::ConfigKey, *SelectedDevice, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);

	StopTest();
	StartTest();
	ApplyToVoiceChat();
}

void UMicrophoneSubsystem::StartTest()
{
	const FString Device = GetActiveDevice();
	if (TestCapture.IsValid() || Device.IsEmpty() || !FVoiceModule::Get().IsVoiceEnabled())
	{
		return;
	}

	TestCapture = FVoiceModule::Get().CreateVoiceCapture(Device);
	if (TestCapture.IsValid() && !TestCapture->Start())
	{
		TestCapture.Reset();
	}
	TestBuffer.SetNumUninitialized(UVOIPStatics::GetMaxUncompressedVoiceDataSizePerChannel() * 2);
}

void UMicrophoneSubsystem::StopTest()
{
	if (TestCapture.IsValid())
	{
		TestCapture->Stop();
		TestCapture.Reset();
	}
}

float UMicrophoneSubsystem::UpdateTestLevel()
{
	if (!TestCapture.IsValid())
	{
		return 0.0f;
	}

	// Nobody listens to this capture: empty its buffer
	uint32 NumBytes = 0;
	if (TestCapture->GetCaptureState(NumBytes) == EVoiceCaptureState::Ok && NumBytes > 0)
	{
		if (NumBytes > static_cast<uint32>(TestBuffer.Num()))
		{
			TestBuffer.SetNumUninitialized(NumBytes);
		}
		TestCapture->GetVoiceData(TestBuffer.GetData(), TestBuffer.Num(), NumBytes);
	}

	return FMath::Clamp(TestCapture->GetCurrentAmplitude(), 0.0f, 1.0f);
}

float UMicrophoneSubsystem::GetVoiceThreshold()
{
	const IConsoleVariable* Threshold = IConsoleManager::Get().FindConsoleVariable(TEXT("voice.SilenceDetectionThreshold"));
	return Threshold ? Threshold->GetFloat() : 0.03f;
}

bool UMicrophoneSubsystem::Tick(float DeltaTime)
{
	ApplyToVoiceChat();
	return true;
}

TSharedPtr<IVoiceCapture>* UMicrophoneSubsystem::FindVoiceChatCapture() const
{
	const IOnlineSubsystem* OnlineSubsystem = Online::GetSubsystem(GetGameInstance()->GetWorld());

	// Both of these use the voice implementation of the engine
	if (!OnlineSubsystem || (OnlineSubsystem->GetSubsystemName() != STEAM_SUBSYSTEM && OnlineSubsystem->GetSubsystemName() != NULL_SUBSYSTEM))
	{
		return nullptr;
	}

	const IOnlineVoicePtr Voice = OnlineSubsystem->GetVoiceInterface();
	if (!Voice.IsValid())
	{
		return nullptr;
	}

	const IVoiceEnginePtr Engine = FourFacingFearMicrophone::FVoiceInterfaceAccess::GetEngine(static_cast<FOnlineVoiceImpl&>(*Voice));
	if (!Engine.IsValid())
	{
		return nullptr;
	}

	// Only exists once the player is in a session
	TSharedPtr<IVoiceCapture>& Capture = FourFacingFearMicrophone::FVoiceEngineAccess::GetCapture(static_cast<FVoiceEngineImpl&>(*Engine));
	return Capture.IsValid() ? &Capture : nullptr;
}

float UMicrophoneSubsystem::GetVoiceChatLevel() const
{
	const TSharedPtr<IVoiceCapture>* Capture = FindVoiceChatCapture();
	return Capture && (*Capture)->IsCapturing() ? FMath::Clamp((*Capture)->GetCurrentAmplitude(), 0.0f, 1.0f) : 0.0f;
}

void UMicrophoneSubsystem::ApplyToVoiceChat()
{
	const FString Device = GetActiveDevice();
	TSharedPtr<IVoiceCapture>* CapturePtr = Device.IsEmpty() ? nullptr : FindVoiceChatCapture();
	if (!CapturePtr)
	{
		return;
	}

	TSharedPtr<IVoiceCapture>& Capture = *CapturePtr;
	if (AppliedCapture.Pin() == Capture && AppliedDevice == Device)
	{
		return;
	}

	const TSharedPtr<IVoiceCapture> NewCapture = FVoiceModule::Get().CreateVoiceCapture(Device);
	if (NewCapture.IsValid())
	{
		if (Capture->IsCapturing())
		{
			NewCapture->Start();
		}
		Capture = NewCapture;
		UE_LOG(LogFourFacingFear, Log, TEXT("Voice chat now uses '%s'"), *Device);
	}
	else
	{
		UE_LOG(LogFourFacingFear, Warning, TEXT("Could not open '%s', the voice chat keeps its microphone"), *Device);
	}

	// Also remember a failure, to avoid trying again all the time
	AppliedCapture = Capture;
	AppliedDevice = Device;
}
