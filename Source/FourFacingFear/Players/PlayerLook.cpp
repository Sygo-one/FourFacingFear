// Four Facing Fear

#include "PlayerLook.h"
#include "Components/StaticMeshComponent.h"
#include "Den/DenActor.h"
#include "FourFacingFearPlayerState.h"
#include "Materials/MaterialInstanceDynamic.h"

#define LOCTEXT_NAMESPACE "PlayerLook"

namespace FourFacingFearLook
{
	/** A color of the world, with the end of the name of its material. Same values as in Tools/SetupProject.py */
	struct FPaint
	{
		const TCHAR* Name;
		FLinearColor Color;
	};
	const FPaint Shirts[] = {
		{ TEXT("Red"), FLinearColor(0.42f, 0.018f, 0.016f) },
		{ TEXT("Yellow"), FLinearColor(0.66f, 0.38f, 0.02f) },
		{ TEXT("Blue"), FLinearColor(0.012f, 0.085f, 0.42f) },
		{ TEXT("Green"), FLinearColor(0.015f, 0.25f, 0.045f) },
		{ TEXT("Pink"), FLinearColor(0.78f, 0.13f, 0.36f) },
	};
	static_assert(UE_ARRAY_COUNT(Shirts) == FPlayerLook::NumColors, "One shirt for each color");
	const FPaint Skins[] = {
		{ TEXT("Porcelain"), FLinearColor(0.62f, 0.58f, 0.50f) },
		{ TEXT("Peach"), FLinearColor(0.64f, 0.36f, 0.23f) },
		{ TEXT("Tan"), FLinearColor(0.42f, 0.215f, 0.11f) },
		{ TEXT("Brown"), FLinearColor(0.20f, 0.088f, 0.042f) },
		{ TEXT("Dark"), FLinearColor(0.085f, 0.038f, 0.02f) },
		{ TEXT("Green"), FLinearColor(0.24f, 0.42f, 0.13f) },
		{ TEXT("Blue"), FLinearColor(0.20f, 0.40f, 0.60f) },
		{ TEXT("Purple"), FLinearColor(0.33f, 0.17f, 0.50f) },
	};
	const TCHAR* const HairMaterials[] = { TEXT("Hair"), TEXT("HairBlack"), TEXT("HairBlond"), TEXT("HairOrange"), TEXT("HairWhite"), TEXT("HairPink") };

	const FLinearColor ScreenColors[] = { FLinearColor(0.8f, 0.05f, 0.04f), FLinearColor(1.0f, 0.62f, 0.05f), FLinearColor(0.05f, 0.2f, 0.9f), FLinearColor(0.05f, 0.55f, 0.12f), FLinearColor(1.0f, 0.3f, 0.6f) };
	static_assert(UE_ARRAY_COUNT(ScreenColors) == FPlayerLook::NumColors, "One button for each color");

	const FText& GetName(ELookPart Part, int32 Choice)
	{
		static const TArray<TArray<FText>> Names = {
			{ LOCTEXT("Red", "Red"), LOCTEXT("Yellow", "Yellow"), LOCTEXT("Blue", "Blue"), LOCTEXT("Green", "Green"), LOCTEXT("PinkShirt", "Pink") },
			{ LOCTEXT("Googly", "Googly"), LOCTEXT("Shy", "Shy"), LOCTEXT("Sleepy", "Sleepy"), LOCTEXT("Angry", "Angry"),
				LOCTEXT("KnockedOut", "Knocked out"), LOCTEXT("Starry", "Starry"), LOCTEXT("Buttons", "Buttons"), LOCTEXT("Cyclops", "Cyclops") },
			{ LOCTEXT("Smile", "Smile"), LOCTEXT("BigTeeth", "Big teeth"), LOCTEXT("Shocked", "Shocked"), LOCTEXT("Sulky", "Sulky"),
				LOCTEXT("TongueOut", "Tongue out"), LOCTEXT("StitchedUp", "Stitched up"), LOCTEXT("Kiss", "Kiss"), LOCTEXT("Vampire", "Vampire") },
			{ LOCTEXT("Tidy", "Tidy"), LOCTEXT("Mohawk", "Mohawk"), LOCTEXT("BowlCut", "Bowl cut"), LOCTEXT("Afro", "Afro"),
				LOCTEXT("Pigtails", "Pigtails"), LOCTEXT("Spikes", "Spikes"), LOCTEXT("Bun", "Bun"), LOCTEXT("OneHair", "One hair"),
				LOCTEXT("Long", "Long"), LOCTEXT("Wavy", "Wavy"), LOCTEXT("Braids", "Braids"), LOCTEXT("Ponytail", "Ponytail"),
				LOCTEXT("Dreadlocks", "Dreadlocks"), LOCTEXT("Mullet", "Mullet"), LOCTEXT("GhostGirl", "Ghost girl"), LOCTEXT("Tower", "Tower") },
			{ LOCTEXT("Brown", "Brown"), LOCTEXT("Black", "Black"), LOCTEXT("Blond", "Blond"), LOCTEXT("Orange", "Orange"), LOCTEXT("White", "White"), LOCTEXT("Pink", "Pink") },
			{ LOCTEXT("Porcelain", "Porcelain"), LOCTEXT("Peach", "Peach"), LOCTEXT("Tan", "Tan"), LOCTEXT("BrownSkin", "Brown"),
				LOCTEXT("Dark", "Dark"), LOCTEXT("Zombie", "Zombie"), LOCTEXT("Frozen", "Frozen"), LOCTEXT("Grape", "Grape") },
		};
		return Names[static_cast<int32>(Part)][Choice];
	}
}

int32 FPlayerLook::GetNumChoices(ELookPart Part)
{
	const int32 NumChoices[] = { NumColors, 8, 8, 16, UE_ARRAY_COUNT(FourFacingFearLook::HairMaterials), UE_ARRAY_COUNT(FourFacingFearLook::Skins) };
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
	case ELookPart::Skin:
		return LOCTEXT("Skin", "Skin");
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
	return ADenActor::LoadMaterial(FString(TEXT("Team")) + FourFacingFearLook::Shirts[Get(ELookPart::Color)].Name);
}

UMaterialInterface* FPlayerLook::GetHairMaterial() const
{
	return ADenActor::LoadMaterial(FourFacingFearLook::HairMaterials[Get(ELookPart::HairColor)]);
}

void FPlayerLook::PaintArm(UStaticMeshComponent* Arm, const TCHAR* MeshName) const
{
	UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Arm->GetMaterial(0));
	if (!Paint)
	{
		UMaterialInterface* Material = ADenActor::LoadMaterial(FString(MeshName) + TEXT("Paint"));
		Paint = Material ? Arm->CreateDynamicMaterialInstance(0, Material) : nullptr;
	}
	if (Paint)
	{
		Paint->SetVectorParameterValue(TEXT("Sleeve"), FourFacingFearLook::Shirts[Get(ELookPart::Color)].Color);
		Paint->SetVectorParameterValue(TEXT("Skin"), FourFacingFearLook::Skins[Get(ELookPart::Skin)].Color);
	}
}

UMaterialInterface* FPlayerLook::GetSkinMaterial() const
{
	return ADenActor::LoadMaterial(FString(TEXT("Skin")) + FourFacingFearLook::Skins[Get(ELookPart::Skin)].Name);
}

bool FPlayerLook::operator==(const FPlayerLook& Other) const
{
	return FMemory::Memcmp(Choices, Other.Choices, sizeof(Choices)) == 0;
}

#undef LOCTEXT_NAMESPACE
