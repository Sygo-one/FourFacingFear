// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Players/PlayerLook.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FourFacingFearSettings.generated.h"

class UAudioComponent;
class UInputAction;
class UInputMappingContext;

/** Everything the player can do with a key that can be changed. Also the order in the settings */
UENUM()
enum class EGameKey : uint8
{
	MoveForward,
	MoveBackward,
	MoveLeft,
	MoveRight,
	Jump,

	/** Opens, takes, puts, starts a game */
	Interact,

	/** Left click: acts, bets */
	Primary,

	/** Right click: the opposite, cancels, leaves */
	Secondary,

	/** Same bet as the last time */
	Again,
	Flashlight,
	Radio,
	PlayerList,
	Count UMETA(Hidden)
};

/**
 *  Settings of the local player: volumes, keys and look. Saved between the launches.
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

	/** Look that the player wants. A teammate can already have the color */
	const FPlayerLook& GetLook() const { return Look; }
	void SetLook(const FPlayerLook& NewLook);

	FKey GetKey(EGameKey GameKey) const;

	/** If the key is already used, both actions swap their keys */
	void SetKey(EGameKey GameKey, const FKey& NewKey);

	/** Goes back to the keys made for the keyboard of the player */
	void ResetKeys();

	static FText GetKeyLabel(EGameKey GameKey);

	/** Copy of a mapping context that uses the keys of the player */
	UInputMappingContext* MakeMappingContext(const UInputMappingContext* Source);

	/** Mappings of the actions below, which have no asset */
	UInputMappingContext* MakeExtraMappingContext();

	UInputAction* GetFlashlightAction() const { return FlashlightAction; }
	UInputAction* GetPlayerListAction() const { return PlayerListAction; }
	UInputAction* GetPrimaryAction() const { return PrimaryAction; }
	UInputAction* GetSecondaryAction() const { return SecondaryAction; }
	UInputAction* GetAgainAction() const { return AgainAction; }
	UInputAction* GetRadioAction() const { return RadioAction; }

	FSimpleMulticastDelegate OnKeysChanged;

private:

	static constexpr int32 NumKeys = static_cast<int32>(EGameKey::Count);

	/** Key at the same place on every keyboard: W on a QWERTY one is Z on an AZERTY one */
	static FKey FindDefaultKey(EGameKey GameKey);

	/** Only the keys changed by the player are saved */
	void WriteKeys() const;

	void ApplyMusicVolume() const;

	float MainVolume = 1.0f;
	float MusicVolume = 1.0f;
	FPlayerLook Look;

	/** Music playing right now, with its own volume */
	TMap<TWeakObjectPtr<UAudioComponent>, float> PlayingMusic;

	/** One per action, for the current keyboard */
	TArray<FKey> DefaultKeys;

	/** Invalid when the player keeps the default one */
	TArray<FKey> CustomKeys;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> FlashlightAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PlayerListAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PrimaryAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SecondaryAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> AgainAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RadioAction;
};
