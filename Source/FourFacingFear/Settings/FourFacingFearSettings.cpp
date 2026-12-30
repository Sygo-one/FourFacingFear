// Four Facing Fear

#include "FourFacingFearSettings.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/ConfigCacheIni.h"

#define LOCTEXT_NAMESPACE "Settings"

namespace FourFacingFearSettings
{
	const TCHAR* Section = TEXT("FourFacingFear.Settings");

	FString GetCustomKeyName(int32 Index)
	{
		return FString::Printf(TEXT("CustomKey%d"), Index);
	}
}

void UFourFacingFearSettings::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FlashlightAction = NewObject<UInputAction>(this, TEXT("FlashlightAction"));
	PlayerListAction = NewObject<UInputAction>(this, TEXT("PlayerListAction"));
	AllInAction = NewObject<UInputAction>(this, TEXT("AllInAction"));
	TakeBackAction = NewObject<UInputAction>(this, TEXT("TakeBackAction"));
	RadioAction = NewObject<UInputAction>(this, TEXT("RadioAction"));
	GrabAction = NewObject<UInputAction>(this, TEXT("GrabAction"));

	GConfig->GetFloat(FourFacingFearSettings::Section, TEXT("MainVolume"), MainVolume, GGameUserSettingsIni);
	MainVolume = FMath::Clamp(MainVolume, 0.0f, 1.0f);
	GConfig->GetFloat(FourFacingFearSettings::Section, TEXT("MusicVolume"), MusicVolume, GGameUserSettingsIni);
	MusicVolume = FMath::Clamp(MusicVolume, 0.0f, 1.0f);

	// First launch: most French keyboards are AZERTY
	const FString Locale = FPlatformMisc::GetDefaultLocale();
	const bool bAzerty = Locale.StartsWith(TEXT("fr")) && !Locale.Contains(TEXT("CA")) && !Locale.Contains(TEXT("CH"));
	int32 LayoutIndex = static_cast<int32>(bAzerty ? EKeyLayout::Azerty : EKeyLayout::Qwerty);

	GConfig->GetInt(FourFacingFearSettings::Section, TEXT("KeyLayout"), LayoutIndex, GGameUserSettingsIni);
	KeyLayout = static_cast<EKeyLayout>(FMath::Clamp(LayoutIndex, 0, static_cast<int32>(EKeyLayout::Custom)));

	for (int32 Index = 0; Index < NumKeys; ++Index)
	{
		FKey Key = GetPresetKey(bAzerty ? EKeyLayout::Azerty : EKeyLayout::Qwerty, static_cast<EGameKey>(Index));

		FString SavedName;
		if (GConfig->GetString(FourFacingFearSettings::Section, *FourFacingFearSettings::GetCustomKeyName(Index), SavedName, GGameUserSettingsIni))
		{
			const FKey SavedKey{ FName(*SavedName) };
			if (SavedKey.IsValid())
			{
				Key = SavedKey;
			}
		}
		CustomKeys.Add(Key);
	}

	UpdateOldKeys();
}

void UFourFacingFearSettings::UpdateOldKeys()
{
	constexpr int32 CurrentVersion = 3;
	int32 Version = 1;
	GConfig->GetInt(FourFacingFearSettings::Section, TEXT("KeysVersion"), Version, GGameUserSettingsIni);
	if (Version >= CurrentVersion)
	{
		return;
	}
	GConfig->SetInt(FourFacingFearSettings::Section, TEXT("KeysVersion"), CurrentVersion, GGameUserSettingsIni);

	const auto GetCustomKey = [this](EGameKey GameKey) -> FKey&
	{
		return CustomKeys[static_cast<int32>(GameKey)];
	};
	const auto FindFreeKey = [this](std::initializer_list<FKey> Candidates)
	{
		for (const FKey& Candidate : Candidates)
		{
			if (!CustomKeys.Contains(Candidate))
			{
				return Candidate;
			}
		}
		return FKey(EKeys::Invalid);
	};

	// The second action was on R, too far from the interact key
	if (GetCustomKey(EGameKey::AllIn) == EKeys::R)
	{
		const FKey NewKey = FindFreeKey({ EKeys::A, EKeys::Q });
		if (NewKey.IsValid())
		{
			GetCustomKey(EGameKey::AllIn) = NewKey;
		}
	}

	// F was the flashlight, and is now for the objects
	if (GetCustomKey(EGameKey::Flashlight) == EKeys::F)
	{
		GetCustomKey(EGameKey::Flashlight) = FindFreeKey({ EKeys::R, EKeys::T, EKeys::G, EKeys::C, EKeys::L });
	}
	else if (CustomKeys.IndexOfByKey(EKeys::F) != static_cast<int32>(EGameKey::Grab))
	{
		// Used by something else that the player has chosen
		GetCustomKey(EGameKey::Grab) = FindFreeKey({ EKeys::G, EKeys::T, EKeys::R, EKeys::C, EKeys::L });
	}
	WriteKeys();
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

FKey UFourFacingFearSettings::GetPresetKey(EKeyLayout Layout, EGameKey GameKey)
{
	const bool bAzerty = Layout == EKeyLayout::Azerty;

	switch (GameKey)
	{
	case EGameKey::MoveForward:
		return bAzerty ? EKeys::Z : EKeys::W;
	case EGameKey::MoveBackward:
		return EKeys::S;
	case EGameKey::MoveLeft:
		return bAzerty ? EKeys::Q : EKeys::A;
	case EGameKey::MoveRight:
		return EKeys::D;
	case EGameKey::Jump:
		return EKeys::SpaceBar;
	case EGameKey::Interact:
		return EKeys::E;
	case EGameKey::Flashlight:
		return EKeys::R;
	case EGameKey::PlayerList:
		return EKeys::Tab;
	case EGameKey::AllIn:
		// Next to the interact key, and never one of the keys to move
		return bAzerty ? EKeys::A : EKeys::Q;
	case EGameKey::TakeBack:
		return EKeys::X;
	case EGameKey::Radio:
		return EKeys::V;
	case EGameKey::Grab:
		return EKeys::F;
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
		return LOCTEXT("Interact", "Interact, bet 10");
	case EGameKey::Flashlight:
		return LOCTEXT("Flashlight", "Flashlight");
	case EGameKey::PlayerList:
		return LOCTEXT("PlayerList", "Player list (hold)");
	case EGameKey::AllIn:
		return LOCTEXT("AllIn", "Second action, bet everything");
	case EGameKey::TakeBack:
		return LOCTEXT("TakeBack", "Take a bet back");
	case EGameKey::Radio:
		return LOCTEXT("Radio", "Walkie-talkie (hold)");
	case EGameKey::Grab:
		return LOCTEXT("Grab", "Take or put an object, leave");
	default:
		return FText::GetEmpty();
	}
}

FKey UFourFacingFearSettings::GetKey(EGameKey GameKey) const
{
	return KeyLayout == EKeyLayout::Custom ? CustomKeys[static_cast<int32>(GameKey)] : GetPresetKey(KeyLayout, GameKey);
}

void UFourFacingFearSettings::SetKeyLayout(EKeyLayout NewLayout)
{
	if (NewLayout != KeyLayout)
	{
		KeyLayout = NewLayout;
		WriteKeys();
		OnKeysChanged.Broadcast();
	}
}

void UFourFacingFearSettings::SetKey(EGameKey GameKey, const FKey& NewKey)
{
	// Start from the keys currently in use
	TArray<FKey> NewKeys;
	for (int32 Index = 0; Index < NumKeys; ++Index)
	{
		NewKeys.Add(GetKey(static_cast<EGameKey>(Index)));
	}

	const int32 KeyIndex = static_cast<int32>(GameKey);
	const int32 OtherIndex = NewKeys.IndexOfByKey(NewKey);
	if (OtherIndex != INDEX_NONE)
	{
		NewKeys[OtherIndex] = NewKeys[KeyIndex];
	}
	NewKeys[KeyIndex] = NewKey;

	CustomKeys = NewKeys;
	KeyLayout = EKeyLayout::Custom;
	WriteKeys();
	OnKeysChanged.Broadcast();
}

void UFourFacingFearSettings::WriteKeys() const
{
	GConfig->SetInt(FourFacingFearSettings::Section, TEXT("KeyLayout"), static_cast<int32>(KeyLayout), GGameUserSettingsIni);

	for (int32 Index = 0; Index < NumKeys; ++Index)
	{
		GConfig->SetString(FourFacingFearSettings::Section, *FourFacingFearSettings::GetCustomKeyName(Index), *CustomKeys[Index].ToString(), GGameUserSettingsIni);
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
	Context->MapKey(AllInAction, GetKey(EGameKey::AllIn));
	Context->MapKey(TakeBackAction, GetKey(EGameKey::TakeBack));
	Context->MapKey(RadioAction, GetKey(EGameKey::Radio));
	Context->MapKey(GrabAction, GetKey(EGameKey::Grab));
	return Context;
}

#undef LOCTEXT_NAMESPACE
