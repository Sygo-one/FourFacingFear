// Four Facing Fear

#include "GlyphPanel.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "GlyphTile.h"
#include "Horror/HouseAmbience.h"
#include "Net/UnrealNetwork.h"

AGlyphPanel::AGlyphPanel()
{
	bReplicates = true;
	bAlwaysRelevant = true;

	PanelRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PanelRoot"));
	SetRootComponent(PanelRoot);

	ProgressLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ProgressLabel"));
	ProgressLabel->SetupAttachment(PanelRoot);
	ProgressLabel->SetRelativeLocation(FVector(5.0f, 0.0f, 250.0f));
	ProgressLabel->SetHorizontalAlignment(EHTA_Center);
	ProgressLabel->SetVerticalAlignment(EVRTA_TextCenter);
	ProgressLabel->SetWorldSize(24.0f);
	ProgressLabel->SetText(FText::FromString(TEXT("GLYPH PANEL")));
}

void AGlyphPanel::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGlyphPanel, ProgressText);
}

void AGlyphPanel::SpawnTiles()
{
	if (!HasAuthority() || !Keys.IsEmpty())
	{
		return;
	}

	const float Spacing = AGlyphTile::TileSize + 5.0f;

	// 3 x 3 keys, from the top left
	for (int32 Index = 0; Index < NumKeys; ++Index)
	{
		const int32 Row = Index / 3;
		const int32 Column = Index % 3;
		Keys.Add(SpawnTile((1 - Column) * Spacing, 115.0f + (1 - Row) * Spacing));
	}

	// One row of displays, from the left
	for (int32 Index = 0; Index < NumDisplays; ++Index)
	{
		Displays.Add(SpawnTile(((NumDisplays - 1) * 0.5f - Index) * Spacing, 212.0f));
	}
}

AGlyphTile* AGlyphPanel::SpawnTile(float Y, float Z)
{
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FVector Location = GetActorLocation() + GetActorRotation().RotateVector(FVector(3.0f, Y, Z));
	return GetWorld()->SpawnActor<AGlyphTile>(Location, GetActorRotation(), SpawnParameters);
}

void AGlyphPanel::Clear()
{
	const TArray<int32> NoGlyphs;
	ShowKeys(NoGlyphs);
	ShowDisplays(NoGlyphs);
}

void AGlyphPanel::ShowDisplays(const TArray<int32>& Glyphs)
{
	for (int32 Index = 0; Index < Displays.Num(); ++Index)
	{
		Displays[Index]->SetGlyph(Glyphs.IsValidIndex(Index) ? Glyphs[Index] : 0);
	}
}

void AGlyphPanel::ShowKeys(const TArray<int32>& Glyphs)
{
	for (int32 Index = 0; Index < Keys.Num(); ++Index)
	{
		Keys[Index]->SetGlyph(Glyphs.IsValidIndex(Index) ? Glyphs[Index] : 0);
	}
}

void AGlyphPanel::SetWrong()
{
	for (const TArray<TObjectPtr<AGlyphTile>>& Tiles : { Keys, Displays })
	{
		for (AGlyphTile* Tile : Tiles)
		{
			if (Tile->GetGlyph() != 0)
			{
				Tile->SetState(EGlyphTileState::Wrong);
			}
		}
	}
}

void AGlyphPanel::SetDisplayCorrect(int32 Index)
{
	if (Displays.IsValidIndex(Index))
	{
		Displays[Index]->SetState(EGlyphTileState::Correct);
	}
}

void AGlyphPanel::MulticastPlayRoundComplete_Implementation()
{
	AHouseAmbience::PlayWorldSound(this, TEXT("S_RoundComplete"), GetActorLocation() + FVector(0.0, 0.0, 150.0));
}

void AGlyphPanel::SetProgressText(const FString& NewText)
{
	if (HasAuthority())
	{
		ProgressText = NewText;
		OnRep_ProgressText();
	}
}

void AGlyphPanel::OnRep_ProgressText()
{
	ProgressLabel->SetText(FText::FromString(ProgressText));
}
