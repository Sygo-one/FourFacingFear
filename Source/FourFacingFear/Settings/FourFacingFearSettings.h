// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FourFacingFearSettings.generated.h"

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
	BetFifty,
	TakeBack,
	Radio,
	Count UMETA(Hidden)
};

/**
 *  Settings of the local player: main volume and keys. Saved between the launches.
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
	UInputAction* GetBetFiftyAction() const { return BetFiftyAction; }
	UInputAction* GetTakeBackAction() const { return TakeBackAction; }
	UInputAction* GetRadioAction() const { return RadioAction; }

	FSimpleMulticastDelegate OnKeysChanged;

private:

	static constexpr int32 NumKeys = static_cast<int32>(EGameKey::Count);

	static FKey GetPresetKey(EKeyLayout Layout, EGameKey GameKey);

	void WriteKeys() const;

	float MainVolume = 1.0f;
	EKeyLayout KeyLayout = EKeyLayout::Qwerty;

	/** Only used by the custom layout */
	TArray<FKey> CustomKeys;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> FlashlightAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PlayerListAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> BetFiftyAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> TakeBackAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RadioAction;
};
