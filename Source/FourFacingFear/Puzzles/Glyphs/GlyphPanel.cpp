// Four Facing Fear

#include "GlyphPanel.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Den/DenActor.h"
#include "Engine/World.h"
#include "GlyphTile.h"
#include "Horror/HouseAmbience.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Settings/FourFacingFearSettings.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

AGlyphPanel::AGlyphPanel()
{
	bReplicates = true;
	bAlwaysRelevant = true;

	PanelRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PanelRoot"));
	SetRootComponent(PanelRoot);

	ProgressLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ProgressLabel"));
	ProgressLabel->SetupAttachment(PanelRoot);
	ProgressLabel->SetRelativeLocation(FVector(5.0f, 0.0f, 260.0f));
	ProgressLabel->SetHorizontalAlignment(EHTA_Center);
	ProgressLabel->SetVerticalAlignment(EVRTA_TextCenter);
	ProgressLabel->SetWorldSize(18.0f);
	ProgressLabel->SetText(FText::FromString(TEXT("GLYPH PANEL")));

	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(PanelRoot);
	Frame->SetRelativeLocation(FVector(-5.0f, 0.0f, 0.0f));
}

void AGlyphPanel::BeginPlay()
{
	Super::BeginPlay();

	Frame->SetStaticMesh(ADenActor::LoadMesh(TEXT("GlyphFrame")));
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
		Keys.Last()->SetIsKey();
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

void AGlyphPanel::SetTwists(EGlyphTwist DisplayTwist, EGlyphTwist KeyTwist)
{
	for (AGlyphTile* Tile : Displays)
	{
		Tile->SetTwist(DisplayTwist);
	}
	for (AGlyphTile* Tile : Keys)
	{
		Tile->SetTwist(KeyTwist);
	}
}

void AGlyphPanel::ShuffleKeys()
{
	// Random order, then each key takes the place of the next one: nobody stays where they were
	TArray<AGlyphTile*> Order;
	for (AGlyphTile* Key : Keys)
	{
		Order.Insert(Key, FMath::RandHelper(Order.Num() + 1));
	}

	TArray<FVector> Places;
	for (const AGlyphTile* Key : Order)
	{
		Places.Add(Key->GetHome());
	}
	for (int32 Index = 0; Index < Order.Num(); ++Index)
	{
		Order[Index]->SetHome(Places[(Index + 1) % Places.Num()]);
	}
}

void AGlyphPanel::MulticastPlaySound_Implementation(const FString& SoundName, float Volume)
{
	AHouseAmbience::PlayWorldSound(this, *SoundName, GetActorLocation() + FVector(0.0, 0.0, 150.0), Volume);
}

void AGlyphPanel::MulticastSetMusic_Implementation(bool bPlaying)
{
	if (Music)
	{
		Music->Stop();
		Music = nullptr;
	}
	if (!bPlaying)
	{
		return;
	}

	if (!MusicAttenuation)
	{
		MusicAttenuation = NewObject<USoundAttenuation>(this);
		MusicAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
		MusicAttenuation->Attenuation.AttenuationShapeExtents = FVector(300.0, 0.0, 0.0);
		MusicAttenuation->Attenuation.FalloffDistance = 1000.0f;
	}
	if (USoundWave* Sound = AHouseAmbience::LoadSound(TEXT("S_Chairs")))
	{
		constexpr float Volume = 0.25f;
		Music = UGameplayStatics::SpawnSoundAtLocation(this, Sound, GetActorLocation() + FVector(0.0, 0.0, 150.0), FRotator::ZeroRotator, Volume, 1.0f, 0.0f, MusicAttenuation);
		UFourFacingFearSettings::AddMusic(Music, Volume);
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
