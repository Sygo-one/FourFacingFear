// Four Facing Fear

#include "FourFacingFearSettings.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/ConfigCacheIni.h"

#if PLATFORM_WINDOWS
// Same declaration as in the header of Windows, which brings too many macros with it
extern "C" __declspec(dllimport) unsigned int __stdcall MapVirtualKeyW(unsigned int Code, unsigned int MapType);
#endif

#define LOCTEXT_NAMESPACE "Settings"

namespace FourFacingFearSettings
{
	const TCHAR* Section = TEXT("FourFacingFear.Settings");

	FString GetCustomKeyName(int32 Index)
	{
		return FString::Printf(TEXT("ChangedKey%d"), Index);
	}

	FString GetLookName(int32 Index)
	{
		return FString::Printf(TEXT("Look%d"), Index);
	}

	/** Letter written on a key, found from its place on the keyboard. The other one is used if it is not a letter */
	FKey GetLetterAt(uint32 ScanCode, const FKey& Default)
	{
#if PLATFORM_WINDOWS
		// 1 is MAPVK_VSC_TO_VK. The code of a letter is the letter itself
		const uint32 Letter = MapVirtualKeyW(ScanCode, 1);
		if (Letter >= 'A' && Letter <= 'Z')
		{
			const TCHAR Name[] = { static_cast<TCHAR>(Letter), 0 };
			const FKey Key{ FName(Name) };
			if (Key.IsValid())
			{
				return Key;
			}
		}
#endif
		return Default;
	}
}

void UFourFacingFearSettings::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FlashlightAction = NewObject<UInputAction>(this, TEXT("FlashlightAction"));
	PlayerListAction = NewObject<UInputAction>(this, TEXT("PlayerListAction"));
	PrimaryAction = NewObject<UInputAction>(this, TEXT("PrimaryAction"));
	SecondaryAction = NewObject<UInputAction>(this, TEXT("SecondaryAction"));
	AgainAction = NewObject<UInputAction>(this, TEXT("AgainAction"));
	RadioAction = NewObject<UInputAction>(this, TEXT("RadioAction"));

	GConfig->GetFloat(FourFacingFearSettings::Section, TEXT("MainVolume"), MainVolume, GGameUserSettingsIni);
	MainVolume = FMath::Clamp(MainVolume, 0.0f, 1.0f);
	GConfig->GetFloat(FourFacingFearSettings::Section, TEXT("MusicVolume"), MusicVolume, GGameUserSettingsIni);
	MusicVolume = FMath::Clamp(MusicVolume, 0.0f, 1.0f);

	// Somebody different for each new player
	Look = FPlayerLook::MakeRandom();
	bool bHasLook = true;
	for (int32 Index = 0; Index < FPlayerLook::NumParts; ++Index)
	{
		int32 Choice = 0;
		const bool bSaved = GConfig->GetInt(FourFacingFearSettings::Section, *FourFacingFearSettings::GetLookName(Index), Choice, GGameUserSettingsIni);
		if (bSaved)
		{
			Look.Set(static_cast<ELookPart>(Index), Choice);
		}
		bHasLook &= bSaved;
	}
	if (!bHasLook)
	{
		SetLook(Look);
		Save();
	}

	for (int32 Index = 0; Index < NumKeys; ++Index)
	{
		DefaultKeys.Add(FindDefaultKey(static_cast<EGameKey>(Index)));

		FString SavedName;
		GConfig->GetString(FourFacingFearSettings::Section, *FourFacingFearSettings::GetCustomKeyName(Index), SavedName, GGameUserSettingsIni);
		const FKey SavedKey{ FName(*SavedName) };
		CustomKeys.Add(SavedKey.IsValid() ? SavedKey : EKeys::Invalid);
	}
}

void UFourFacingFearSettings::Save() const
{
	GConfig->Flush(false, GGameUserSettingsIni);
}

void UFourFacingFearSettings::SetMainVolume(float NewVolume)
{
	MainVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	GConfig->SetFloat(FourFacingFearSettings::Section, TEXT("MainVolume"), MainVolume, GGameUserSettingsIni);
	ApplyMainVolume();
}

void UFourFacingFearSettings::SetMusicVolume(float NewVolume)
{
	MusicVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	GConfig->SetFloat(FourFacingFearSettings::Section, TEXT("MusicVolume"), MusicVolume, GGameUserSettingsIni);
	ApplyMusicVolume();
}

void UFourFacingFearSettings::SetLook(const FPlayerLook& NewLook)
{
	Look = NewLook;
	for (int32 Index = 0; Index < FPlayerLook::NumParts; ++Index)
	{
		GConfig->SetInt(FourFacingFearSettings::Section, *FourFacingFearSettings::GetLookName(Index), Look.Get(static_cast<ELookPart>(Index)), GGameUserSettingsIni);
	}
}

void UFourFacingFearSettings::AddMusic(UAudioComponent* Music, float Volume)
{
	const UWorld* World = Music ? Music->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UFourFacingFearSettings* GameSettings = GameInstance ? GameInstance->GetSubsystem<UFourFacingFearSettings>() : nullptr;
	if (!GameSettings)
	{
		return;
	}

	// Forgets the ones that are over
	for (auto It = GameSettings->PlayingMusic.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}
	GameSettings->PlayingMusic.Add(Music, Volume);
	GameSettings->ApplyMusicVolume();
}

void UFourFacingFearSettings::ApplyMusicVolume() const
{
	for (const TPair<TWeakObjectPtr<UAudioComponent>, float>& Pair : PlayingMusic)
	{
		if (UAudioComponent* Music = Pair.Key.Get())
		{
			// The engine could stop a sound that is completely silent
			Music->SetVolumeMultiplier(FMath::Max(0.0001f, Pair.Value * MusicVolume));
		}
	}
}

void UFourFacingFearSettings::ApplyMainVolume() const
{
	const UWorld* World = GetGameInstance()->GetWorld();
	if (FAudioDeviceHandle AudioDevice = World ? World->GetAudioDevice() : FAudioDeviceHandle())
	{
		AudioDevice->SetTransientPrimaryVolume(MainVolume);
	}
}

FKey UFourFacingFearSettings::FindDefaultKey(EGameKey GameKey)
{
	using namespace FourFacingFearSettings;

	switch (GameKey)
	{
	case EGameKey::MoveForward:
		return GetLetterAt(0x11, EKeys::W);
	case EGameKey::MoveBackward:
		return GetLetterAt(0x1F, EKeys::S);
	case EGameKey::MoveLeft:
		return GetLetterAt(0x1E, EKeys::A);
	case EGameKey::MoveRight:
		return GetLetterAt(0x20, EKeys::D);
	case EGameKey::Jump:
		return EKeys::SpaceBar;
	case EGameKey::Interact:
		return GetLetterAt(0x12, EKeys::E);
	case EGameKey::Primary:
		return EKeys::LeftMouseButton;
	case EGameKey::Secondary:
		return EKeys::RightMouseButton;
	case EGameKey::Again:
		return GetLetterAt(0x13, EKeys::R);
	case EGameKey::Flashlight:
		return GetLetterAt(0x21, EKeys::F);
	case EGameKey::Radio:
		return GetLetterAt(0x2F, EKeys::V);
	case EGameKey::PlayerList:
		return EKeys::Tab;
	default:
		return EKeys::Invalid;
	}
}

FText UFourFacingFearSettings::GetKeyLabel(EGameKey GameKey)
{
	switch (GameKey)
	{
	case EGameKey::MoveForward:
		return LOCTEXT("MoveForward", "Move forward");
	case EGameKey::MoveBackward:
		return LOCTEXT("MoveBackward", "Move backward");
	case EGameKey::MoveLeft:
		return LOCTEXT("MoveLeft", "Move left");
	case EGameKey::MoveRight:
		return LOCTEXT("MoveRight", "Move right");
	case EGameKey::Jump:
		return LOCTEXT("Jump", "Jump");
	case EGameKey::Interact:
		return LOCTEXT("Interact", "Use, take, play");
	case EGameKey::Primary:
		return LOCTEXT("Primary", "Act, bet");
	case EGameKey::Secondary:
		return LOCTEXT("Secondary", "Cancel, leave");
	case EGameKey::Again:
		return LOCTEXT("Again", "Same bet again");
	case EGameKey::Flashlight:
		return LOCTEXT("Flashlight", "Flashlight");
	case EGameKey::Radio:
		return LOCTEXT("Radio", "Walkie-talkie (hold)");
	case EGameKey::PlayerList:
		return LOCTEXT("PlayerList", "Player list (hold)");
	default:
		return FText::GetEmpty();
	}
}

FKey UFourFacingFearSettings::GetKey(EGameKey GameKey) const
{
	const int32 Index = static_cast<int32>(GameKey);
	return CustomKeys[Index].IsValid() ? CustomKeys[Index] : DefaultKeys[Index];
}

void UFourFacingFearSettings::SetKey(EGameKey GameKey, const FKey& NewKey)
{
	const FKey OldKey = GetKey(GameKey);
	for (int32 Index = 0; Index < NumKeys; ++Index)
	{
		if (GetKey(static_cast<EGameKey>(Index)) == NewKey)
		{
			CustomKeys[Index] = OldKey;
		}
	}
	CustomKeys[static_cast<int32>(GameKey)] = NewKey;
	WriteKeys();
	OnKeysChanged.Broadcast();
}

void UFourFacingFearSettings::ResetKeys()
{
	for (int32 Index = 0; Index < NumKeys; ++Index)
	{
		DefaultKeys[Index] = FindDefaultKey(static_cast<EGameKey>(Index));
		CustomKeys[Index] = EKeys::Invalid;
	}
	WriteKeys();
	OnKeysChanged.Broadcast();
}

void UFourFacingFearSettings::WriteKeys() const
{
	for (int32 Index = 0; Index < NumKeys; ++Index)
	{
		const FString Name = FourFacingFearSettings::GetCustomKeyName(Index);
		if (CustomKeys[Index].IsValid() && CustomKeys[Index] != DefaultKeys[Index])
		{
			GConfig->SetString(FourFacingFearSettings::Section, *Name, *CustomKeys[Index].ToString(), GGameUserSettingsIni);
		}
		else
		{
			GConfig->RemoveKey(FourFacingFearSettings::Section, *Name, GGameUserSettingsIni);
		}
	}
}

UInputMappingContext* UFourFacingFearSettings::MakeMappingContext(const UInputMappingContext* Source)
{
	// Keys of the asset, whichever layout it was made with
	const TMap<FKey, EGameKey> AssetKeys = {
		{ EKeys::W, EGameKey::MoveForward },
		{ EKeys::Z, EGameKey::MoveForward },
		{ EKeys::S, EGameKey::MoveBackward },
		{ EKeys::A, EGameKey::MoveLeft },
		{ EKeys::Q, EGameKey::MoveLeft },
		{ EKeys::D, EGameKey::MoveRight },
		{ EKeys::SpaceBar, EGameKey::Jump },
		{ EKeys::E, EGameKey::Interact }
	};

	UInputMappingContext* Context = NewObject<UInputMappingContext>(this);
	for (const FEnhancedActionKeyMapping& Mapping : Source->GetMappings())
	{
		const EGameKey* GameKey = AssetKeys.Find(Mapping.Key);

		// Everything else, such as the arrows or a gamepad, stays the same
		FEnhancedActionKeyMapping& NewMapping = Context->MapKey(Mapping.Action, GameKey ? GetKey(*GameKey) : Mapping.Key);
		NewMapping.Modifiers = Mapping.Modifiers;
		NewMapping.Triggers = Mapping.Triggers;
	}
	return Context;
}

UInputMappingContext* UFourFacingFearSettings::MakeExtraMappingContext()
{
	UInputMappingContext* Context = NewObject<UInputMappingContext>(this);
	Context->MapKey(FlashlightAction, GetKey(EGameKey::Flashlight));
	Context->MapKey(PlayerListAction, GetKey(EGameKey::PlayerList));
	Context->MapKey(PrimaryAction, GetKey(EGameKey::Primary));
	Context->MapKey(SecondaryAction, GetKey(EGameKey::Secondary));
	Context->MapKey(AgainAction, GetKey(EGameKey::Again));
	Context->MapKey(RadioAction, GetKey(EGameKey::Radio));
	return Context;
}

#undef LOCTEXT_NAMESPACE
