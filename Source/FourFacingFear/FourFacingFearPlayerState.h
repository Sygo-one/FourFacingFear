// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Players/PlayerLook.h"
#include "FourFacingFearPlayerState.generated.h"

/** Where a player is. Each place is a level of its own */
UENUM()
enum class EPlayerPlace : uint8
{
	House,

	/** Held by the boar */
	Den,

	/** Above the den, to save the others */
	Attic
};

/**
 *  Where the player is, and their own wallet.
 */
UCLASS()
class FOURFACINGFEAR_API AFourFacingFearPlayerState : public APlayerState
{
	GENERATED_BODY()

public:

	/** What the boar asks to let someone go */
	static constexpr int32 ReleasePrice = 200;

	/** Nobody starts in the den with less than that */
	static constexpr int32 StartMoney = 50;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static AFourFacingFearPlayerState* Get(const APawn* Pawn);

	/** Place of the player of this machine */
	static EPlayerPlace GetLocalPlace(const UWorld* World);

	EPlayerPlace GetPlace() const { return Place; }
	void SetPlace(EPlayerPlace NewPlace);

	int32 GetMoney() const { return Money; }

	/** Gives money, or takes it if negative (server only) */
	void AddMoney(int32 Amount);

	/** True while the player talks in their walkie-talkie: the others hear them wherever they are */
	bool IsOnRadio() const { return bOnRadio; }
	void SetOnRadio(bool bNewOnRadio);

	/** Face and color of the player. Everybody has a different color */
	const FPlayerLook& GetLook() const { return Look; }
	bool HasLook() const { return bHasLook; }

	/** Without any check, see the game mode (server only) */
	void SetLook(const FPlayerLook& NewLook);

	/** Last change of the wallet and when it happened, for the HUD */
	int32 GetLastChange() const { return LastChange; }
	float GetLastChangeTime() const { return LastChangeTime; }

protected:

	UFUNCTION()
	void OnRep_Money(int32 OldMoney);

	UPROPERTY(Replicated)
	EPlayerPlace Place = EPlayerPlace::House;

	UPROPERTY(ReplicatedUsing=OnRep_Money)
	int32 Money = 0;

	UPROPERTY(Replicated)
	bool bOnRadio = false;

	UPROPERTY(Replicated)
	FPlayerLook Look;

	/** False until the machine of the player has sent it */
	UPROPERTY(Replicated)
	bool bHasLook = false;

private:

	int32 LastChange = 0;
	float LastChangeTime = -100.0f;
};
