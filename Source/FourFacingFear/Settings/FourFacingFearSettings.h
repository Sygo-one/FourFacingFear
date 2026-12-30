// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FourFacingFearSettings.generated.h"

class UAudioComponent;
class UInputAction;
class UInputMappingContext;

UENUM()
enum class EKeyLayout : uint8
{
	Qwerty,
	Azerty,
	Custom
};

/** Everything the player can do with a key that can be changed */
UENUM()
enum class EGameKey : uint8
{
	MoveForward,
	MoveBackward,
	MoveLeft,
	MoveRight,
	Jump,
	Interact,
	Flashlight,
	PlayerList,
	AllIn,
	TakeBack,
	Radio,

	/** Takes an object, or puts it down. Also leaves a screen, the camera or a hiding place */
	Grab,
	Count UMETA(Hidden)
};

/**
 *  Settings of the local player: volumes and keys. Saved between the launches.
 */
UCLASS()
class FOURFACINGFEAR_API UFourFacingFearSettings : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Writes the settings to the disk */
	void Save() const;

	/** From 0 to 1 */
	float GetMainVolume() const { return MainVolume; }
	void SetMainVolume(float NewVolume);

	/** From 0 to 1. Changes the music that is already playing too */
	float GetMusicVolume() const { return MusicVolume; }
	void SetMusicVolume(float NewVolume);

	/** Every music must be given here when it starts, with its own volume, to follow the setting */
	static void AddMusic(UAudioComponent* Music, float Volume);

	/** Must be called again after each level change */
	void ApplyMainVolume() const;

	EKeyLayout GetKeyLayout() const { return KeyLayout; }
	void SetKeyLayout(EKeyLayout NewLayout);

	FKey GetKey(EGameKey GameKey) const;

	/** Switches to the custom layout. If the key is already used, both actions swap their keys */
	void SetKey(EGameKey GameKey, const FKey& NewKey);

	static FText GetKeyLabel(EGameKey GameKey);

	/** Copy of a mapping context that uses the keys of the player */
	UInputMappingContext* MakeMappingContext(const UInputMappingContext* Source);

	/** Mappings of the actions below, which have no asset */
	UInputMappingContext* MakeExtraMappingContext();

	UInputAction* GetFlashlightAction() const { return FlashlightAction; }
	UInputAction* GetPlayerListAction() const { return PlayerListAction; }
	UInputAction* GetAllInAction() const { return AllInAction; }
	UInputAction* GetTakeBackAction() const { return TakeBackAction; }
	UInputAction* GetRadioAction() const { return RadioAction; }
	UInputAction* GetGrabAction() const { return GrabAction; }

	FSimpleMulticastDelegate OnKeysChanged;

private:

	static constexpr int32 NumKeys = static_cast<int32>(EGameKey::Count);

	static FKey GetPresetKey(EKeyLayout Layout, EGameKey GameKey);

	void WriteKeys() const;

	/** Moves the keys saved by an older version of the game */
	void UpdateOldKeys();

	void ApplyMusicVolume() const;

	float MainVolume = 1.0f;
	float MusicVolume = 1.0f;

	/** Music playing right now, with its own volume */
	TMap<TWeakObjectPtr<UAudioComponent>, float> PlayingMusic;

	EKeyLayout KeyLayout = EKeyLayout::Qwerty;

	/** Only used by the custom layout */
	TArray<FKey> CustomKeys;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> FlashlightAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PlayerListAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> AllInAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> TakeBackAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RadioAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> GrabAction;
};
