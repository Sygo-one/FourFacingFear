// Four Facing Fear

#include "PlayerLook.h"
#include "Components/StaticMeshComponent.h"
#include "Den/DenActor.h"
#include "FourFacingFearPlayerState.h"
#include "Materials/MaterialInterface.h"

#define LOCTEXT_NAMESPACE "PlayerLook"

namespace FourFacingFearLook
{
	/** Same order as in RawMesh/Sculpt/looks.py */
	const TCHAR* const ColorNames[] = { TEXT("Red"), TEXT("Yellow"), TEXT("Blue"), TEXT("Green") };
	const TCHAR* const HairMaterials[] = { TEXT("Hair"), TEXT("HairBlack"), TEXT("HairBlond"), TEXT("HairOrange"), TEXT("HairWhite"), TEXT("HairPink") };

	const FLinearColor ScreenColors[] = { FLinearColor(0.8f, 0.05f, 0.04f), FLinearColor(1.0f, 0.62f, 0.05f), FLinearColor(0.05f, 0.2f, 0.9f), FLinearColor(0.05f, 0.55f, 0.12f) };

	const FText& GetName(ELookPart Part, int32 Choice)
	{
		static const TArray<TArray<FText>> Names = {
			{ LOCTEXT("Red", "Red"), LOCTEXT("Yellow", "Yellow"), LOCTEXT("Blue", "Blue"), LOCTEXT("Green", "Green") },
			{ LOCTEXT("Googly", "Googly"), LOCTEXT("Shy", "Shy"), LOCTEXT("Sleepy", "Sleepy"), LOCTEXT("Angry", "Angry"),
				LOCTEXT("KnockedOut", "Knocked out"), LOCTEXT("Starry", "Starry"), LOCTEXT("Buttons", "Buttons"), LOCTEXT("Cyclops", "Cyclops") },
			{ LOCTEXT("Smile", "Smile"), LOCTEXT("BigTeeth", "Big teeth"), LOCTEXT("Shocked", "Shocked"), LOCTEXT("Sulky", "Sulky"),
				LOCTEXT("TongueOut", "Tongue out"), LOCTEXT("StitchedUp", "Stitched up"), LOCTEXT("Kiss", "Kiss"), LOCTEXT("Vampire", "Vampire") },
			{ LOCTEXT("Tidy", "Tidy"), LOCTEXT("Mohawk", "Mohawk"), LOCTEXT("BowlCut", "Bowl cut"), LOCTEXT("Afro", "Afro"),
				LOCTEXT("Pigtails", "Pigtails"), LOCTEXT("Spikes", "Spikes"), LOCTEXT("Bun", "Bun"), LOCTEXT("OneHair", "One hair") },
			{ LOCTEXT("Brown", "Brown"), LOCTEXT("Black", "Black"), LOCTEXT("Blond", "Blond"), LOCTEXT("Orange", "Orange"), LOCTEXT("White", "White"), LOCTEXT("Pink", "Pink") },
		};
		return Names[static_cast<int32>(Part)][Choice];
	}
}

int32 FPlayerLook::GetNumChoices(ELookPart Part)
{
	const int32 NumChoices[] = { NumColors, 8, 8, 8, UE_ARRAY_COUNT(FourFacingFearLook::HairMaterials) };
	static_assert(UE_ARRAY_COUNT(NumChoices) == NumParts, "One number for each part");
	static_assert(UE_ARRAY_COUNT(Choices) == NumParts, "One choice for each part");
	return NumChoices[static_cast<int32>(Part)];
}

FPlayerLook FPlayerLook::MakeRandom()
{
	FPlayerLook Look;
	for (int32 Index = 0; Index < NumParts; ++Index)
	{
		Look.Choices[Index] = static_cast<uint8>(FMath::RandHelper(GetNumChoices(static_cast<ELookPart>(Index))));
	}
	return Look;
}

FPlayerLook FPlayerLook::Of(const APawn* Pawn)
{
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Pawn);
	return PlayerInfo ? PlayerInfo->GetLook() : FPlayerLook();
}

void FPlayerLook::Set(ELookPart Part, int32 Choice)
{
	const int32 NumChoices = GetNumChoices(Part);
	Choices[static_cast<int32>(Part)] = static_cast<uint8>((Choice % NumChoices + NumChoices) % NumChoices);
}

void FPlayerLook::Fix()
{
	for (int32 Index = 0; Index < NumParts; ++Index)
	{
		const ELookPart Part = static_cast<ELookPart>(Index);
		Set(Part, Get(Part));
	}
}

FText FPlayerLook::GetPartName(ELookPart Part)
{
	switch (Part)
	{
	case ELookPart::Color:
		return LOCTEXT("Color", "Color");
	case ELookPart::Eyes:
		return LOCTEXT("Eyes", "Eyes");
	case ELookPart::Mouth:
		return LOCTEXT("Mouth", "Mouth");
	case ELookPart::Hair:
		return LOCTEXT("Hair", "Hair");
	case ELookPart::HairColor:
		return LOCTEXT("HairColor", "Hair color");
	default:
		return FText::GetEmpty();
	}
}

FText FPlayerLook::GetChoiceName(ELookPart Part, int32 Choice)
{
	return FourFacingFearLook::GetName(Part, FMath::Clamp(Choice, 0, GetNumChoices(Part) - 1));
}

FLinearColor FPlayerLook::GetScreenColor(int32 Color)
{
	return FourFacingFearLook::ScreenColors[FMath::Clamp(Color, 0, NumColors - 1)];
}

UMaterialInterface* FPlayerLook::GetShirtMaterial() const
{
	return ADenActor::LoadMaterial(FString(TEXT("Team")) + FourFacingFearLook::ColorNames[Get(ELookPart::Color)]);
}

UMaterialInterface* FPlayerLook::GetHairMaterial() const
{
	return ADenActor::LoadMaterial(FourFacingFearLook::HairMaterials[Get(ELookPart::HairColor)]);
}

void FPlayerLook::PaintArm(UStaticMeshComponent* Arm, const TCHAR* MeshName) const
{
	if (UMaterialInterface* Material = ADenActor::LoadMaterial(FString(MeshName) + FourFacingFearLook::ColorNames[Get(ELookPart::Color)]))
	{
		Arm->SetMaterial(0, Material);
	}
}

bool FPlayerLook::operator==(const FPlayerLook& Other) const
{
	return FMemory::Memcmp(Choices, Other.Choices, sizeof(Choices)) == 0;
}

#undef LOCTEXT_NAMESPACE
