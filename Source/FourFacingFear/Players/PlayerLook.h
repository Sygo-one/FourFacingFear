// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "PlayerLook.generated.h"

class APawn;
class UMaterialInterface;
class UStaticMeshComponent;

/** What can be changed on a player. Also the order in the menu */
UENUM()
enum class ELookPart : uint8
{
	Color,
	Eyes,
	Mouth,
	Hair,
	HairColor,
	Skin,
	Count UMETA(Hidden)
};

/**
 *  Face, hair, skin and color of a player, who looks like the dummies of the photo studio.
 */
USTRUCT()
struct FOURFACINGFEAR_API FPlayerLook
{
	GENERATED_BODY()

	static constexpr int32 NumParts = static_cast<int32>(ELookPart::Count);

	/** At least one for each player of a game */
	static constexpr int32 NumColors = 5;

	/** Number of the choice made for each part */
	UPROPERTY()
	uint8 Choices[6];

	FPlayerLook() { FMemory::Memzero(Choices); }

	static FPlayerLook MakeRandom();

	/** Look of the player of a pawn */
	static FPlayerLook Of(const APawn* Pawn);

	int32 Get(ELookPart Part) const { return Choices[static_cast<int32>(Part)]; }

	/** Goes around if the number is too small or too big */
	void Set(ELookPart Part, int32 Choice);

	/** Never trust what comes from another machine or from a file */
	void Fix();

	static int32 GetNumChoices(ELookPart Part);
	static FText GetPartName(ELookPart Part);
	static FText GetChoiceName(ELookPart Part, int32 Choice);

	/** Color of a player on the screen */
	static FLinearColor GetScreenColor(int32 Color);

	UMaterialInterface* GetShirtMaterial() const;
	UMaterialInterface* GetHairMaterial() const;
	UMaterialInterface* GetSkinMaterial() const;

	/** Puts the colors of the player on the sleeve and on the hand of an arm made for the first person */
	void PaintArm(UStaticMeshComponent* Arm, const TCHAR* MeshName) const;

	bool operator==(const FPlayerLook& Other) const;
	bool operator!=(const FPlayerLook& Other) const { return !(*this == Other); }
};
