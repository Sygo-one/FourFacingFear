// Four Facing Fear

#include "CellarMap.h"
#include "CellarCreature.h"
#include "CellarPuzzle.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Den/DenActor.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Horror/HouseAmbience.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace FourFacingFearCellarMap
{
	/** Size of a room, in cm */
	constexpr double CellSize = 40.0;
	constexpr float BlipInterval = 1.0f;

	const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");

	/** Has a "Base Color" parameter */
	const TCHAR* const FlatColorPath = TEXT("/Game/LevelPrototyping/Materials/M_FlatCol.M_FlatCol");

	/** The engine cube is 100 cm wide */
	FTransform MakeBox(const FVector& Center, const FVector& Size)
	{
		return FTransform(FQuat::Identity, Center, Size / 100.0);
	}
}

FVector UCellarMap::GetLocation(double CellX, double CellY, double Depth)
{
	// The way in is at the bottom. The right of the explorers is on the right
	using namespace FourFacingFearCellarMap;
	return FVector(Depth, -(CellY - ACellarPuzzle::GridSizeY * 0.5) * CellSize, CellX * CellSize);
}

FVector UCellarMap::GetGateLocation(const ACellarPuzzle& Cellar, int32 Gate) const
{
	FIntPoint Cell;
	FIntPoint Step;
	Cellar.GetGrid().GetGateSides(Gate, Cell, Step);
	return GetLocation(Cell.X + 0.5 + Step.X * 0.5, Cell.Y + 0.5 + Step.Y * 0.5, 3.0);
}

UInstancedStaticMeshComponent* UCellarMap::AddBoxes(const TCHAR* Material)
{
	UInstancedStaticMeshComponent* Boxes = NewObject<UInstancedStaticMeshComponent>(GetOwner());
	Boxes->SetupAttachment(this);
	Boxes->SetMobility(EComponentMobility::Movable);
	Boxes->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, FourFacingFearCellarMap::CubePath));
	Boxes->SetMaterial(0, ADenActor::LoadMaterial(Material));
	Boxes->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Boxes->SetCastShadow(false);
	Boxes->RegisterComponent();
	Parts.Add(Boxes);
	return Boxes;
}

UStaticMeshComponent* UCellarMap::AddMarker(const TCHAR* Material, const FVector& Size)
{
	UStaticMeshComponent* Marker = NewObject<UStaticMeshComponent>(GetOwner());
	Marker->SetupAttachment(this);
	Marker->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, FourFacingFearCellarMap::CubePath));
	Marker->SetMaterial(0, ADenActor::LoadMaterial(Material));
	Marker->SetRelativeScale3D(Size / 100.0);
	Marker->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Marker->SetCastShadow(false);
	Marker->RegisterComponent();
	Parts.Add(Marker);
	return Marker;
}

void UCellarMap::AddLabel(const FString& Text, const FVector& Location, float Size, const FColor& Color, bool bCentered)
{
	UTextRenderComponent* Label = NewObject<UTextRenderComponent>(GetOwner());
	Label->SetupAttachment(this);
	Label->SetRelativeLocation(Location);
	Label->SetHorizontalAlignment(bCentered ? EHTA_Center : EHTA_Left);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetWorldSize(Size);
	Label->SetTextRenderColor(Color);
	Label->SetText(FText::FromString(Text));
	Label->RegisterComponent();
	Parts.Add(Label);
}

void UCellarMap::Build(const ACellarPuzzle& Cellar)
{
	using namespace FourFacingFearCellarMap;

	const FMazeGrid& Grid = Cellar.GetGrid();
	const FIntPoint Size = Grid.GetSize();

	UInstancedStaticMeshComponent* Paper = AddBoxes(TEXT("White"));
	Walls = AddBoxes(TEXT("Black"));
	Passages = AddBoxes(TEXT("Gold"));
	DrawWalls(Cellar);

	const FVector Middle = GetLocation(Size.X * 0.5, Size.Y * 0.5, 0.0);
	AddBoxes(TEXT("Beam"))->AddInstance(MakeBox(Middle - FVector(2.0, 0.0, 0.0), FVector(3.0, Size.Y * CellSize + 14.0, Size.X * CellSize + 14.0)));
	Paper->AddInstance(MakeBox(Middle, FVector(1.0, Size.Y * CellSize, Size.X * CellSize)));

	for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
	{
		const FIntPoint Cell = Grid.GetCell(Index);
		const FString Landmark = Cellar.GetLandmark(Cell);
		AddLabel(Landmark.IsEmpty() ? FString(TEXT("WAY IN")) : Landmark, GetLocation(Cell.X + 0.3, Cell.Y + 0.5, 0.8), 5.0f, FColor(12, 10, 8));
	}

	for (const FIntPoint& Cell : Cellar.GetLeverCells())
	{
		UStaticMeshComponent* Marker = AddMarker(TEXT("Glow"), FVector(2.0, 8.0, 8.0));
		Marker->SetRelativeLocation(GetLocation(Cell.X + 0.65, Cell.Y + 0.25, 1.0));
		LeverMarkers.Add(Marker);
	}
	for (int32 Index = 0; Index < ACellarPuzzle::MaxClosedGates; ++Index)
	{
		UStaticMeshComponent* Marker = AddMarker(TEXT("GlowBlue"), FVector(3.0, 34.0, 6.0));
		Marker->SetVisibility(false);
		GateMarkers.Add(Marker);
	}
	CreatureMarker = AddMarker(TEXT("GlowRed"), FVector(3.0, 11.0, 11.0));
	CreatureMarker->SetRelativeRotation(FRotator(0.0, 0.0, 45.0));
	CreatureMarker->SetVisibility(false);

	// Neon yellow, with its own light
	const FLinearColor KeyColor(0.85f, 1.0f, 0.0f);
	KeyMarker = AddMarker(TEXT("White"), FVector(3.0, 11.0, 11.0));
	if (UMaterialInstanceDynamic* KeyMaterial = KeyMarker->CreateDynamicMaterialInstance(0, LoadObject<UMaterialInterface>(nullptr, FlatColorPath)))
	{
		KeyMaterial->SetVectorParameterValue(TEXT("Base Color"), KeyColor);
	}

	KeyLight = NewObject<UPointLightComponent>(GetOwner());
	KeyLight->SetupAttachment(this);
	KeyLight->SetMobility(EComponentMobility::Movable);
	KeyLight->IntensityUnits = ELightUnits::Candelas;
	KeyLight->SetIntensity(0.25f);
	KeyLight->SetAttenuationRadius(35.0f);
	KeyLight->SetLightColor(KeyColor);
	KeyLight->SetCastShadows(false);
	KeyLight->RegisterComponent();

	const double Top = Size.X * CellSize;
	const double Right = -Size.Y * CellSize * 0.5 - 16.0;
	const FColor Paint(200, 170, 120);
	AddLabel(TEXT("GUIDES: LEAD THE EXPLORERS"), FVector(0.0, 0.0, Top + 13.0), 10.0f, Paint);
	AddLabel(TEXT("RED: THE CREATURE"), FVector(0.0, Right, Top - 20.0), 9.0f, FColor(255, 60, 40), false);
	AddLabel(TEXT("ORANGE: A LEVER"), FVector(0.0, Right, Top - 40.0), 9.0f, FColor(255, 170, 70), false);
	AddLabel(TEXT("GREEN: LEVER PULLED"), FVector(0.0, Right, Top - 60.0), 9.0f, FColor(80, 255, 110), false);
	AddLabel(TEXT("GOLD: A GATE TO CLOSE"), FVector(0.0, Right, Top - 80.0), 9.0f, FColor(220, 170, 70), false);
	AddLabel(TEXT("BLUE: A CLOSED GATE"), FVector(0.0, Right, Top - 100.0), 9.0f, FColor(90, 150, 255), false);
	AddLabel(TEXT("ONLY 2 AT A TIME"), FVector(0.0, Right, Top - 120.0), 9.0f, FColor(90, 150, 255), false);
	AddLabel(TEXT("FLASHING: IT IS BREAKING IT!"), FVector(0.0, Right, Top - 140.0), 9.0f, FColor(255, 60, 40), false);
	AddLabel(TEXT("NEON YELLOW: THE KEY"), FVector(0.0, Right, Top - 160.0), 9.0f, FColor(220, 255, 0), false);
}

void UCellarMap::DrawWalls(const ACellarPuzzle& Cellar)
{
	using namespace FourFacingFearCellarMap;

	const FMazeGrid& Grid = Cellar.GetGrid();
	Walls->ClearInstances();
	Passages->ClearInstances();

	for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
	{
		const FIntPoint Cell = Grid.GetCell(Index);
		for (const FIntPoint& Step : FMazeGrid::Steps)
		{
			const bool bBackwards = Step.X < 0 || Step.Y < 0;
			if (bBackwards && Grid.IsInside(Cell + Step))
			{
				continue;
			}

			const bool bPassage = Grid.IsPassage(Cell, Step);
			const bool bWayIn = Cell == ACellarPuzzle::GetEntrance() && Step.X < 0;
			const double Length = bPassage ? 18.0 : CellSize + 3.0;
			const double Width = bPassage ? 5.0 : 3.0;
			const FVector BoxSize = Step.X != 0 ? FVector(2.0, Length, Width) : FVector(2.0, Width, Length);
			if (!bWayIn)
			{
				(bPassage ? Passages : Walls)->AddInstance(MakeBox(GetLocation(Cell.X + 0.5 + Step.X * 0.5, Cell.Y + 0.5 + Step.Y * 0.5, 1.0), BoxSize));
			}
		}
	}
}

void UCellarMap::Refresh(const ACellarPuzzle& Cellar, float DeltaSeconds)
{
	if (Cellar.GetNumPulled() != ShownLevers)
	{
		ShownLevers = Cellar.GetNumPulled();
		for (int32 Index = 0; Index < LeverMarkers.Num(); ++Index)
		{
			if (Cellar.IsLeverPulled(Index))
			{
				LeverMarkers[Index]->SetMaterial(0, ADenActor::LoadMaterial(TEXT("GlowGreen")));
			}
		}
	}

	if (Cellar.GetMazeStage() != ShownStage)
	{
		ShownStage = Cellar.GetMazeStage();
		DrawWalls(Cellar);
	}

	const FVector Origin = ACellarPuzzle::GetCellCenter(FIntPoint::ZeroValue);
	KeyMarker->SetVisibility(Cellar.IsKeyOnFloor());
	KeyLight->SetVisibility(Cellar.IsKeyOnFloor());
	KeyMarker->SetRelativeLocation(GetLocation((Cellar.GetKeyLocation().X - Origin.X) / ACellarPuzzle::CellSize + 0.6, (Cellar.GetKeyLocation().Y - Origin.Y) / ACellarPuzzle::CellSize + 0.5, 1.0));
	KeyLight->SetRelativeLocation(KeyMarker->GetRelativeLocation() + FVector(12.0, 0.0, 0.0));

	const TArray<int32>& ClosedGates = Cellar.GetClosedGates();
	for (int32 Index = 0; Index < GateMarkers.Num() && Index < ClosedGates.Num(); ++Index)
	{
		const bool bClosed = ClosedGates[Index] != INDEX_NONE;
		// Flashes while the creature is breaking it
		const bool bBreaking = bClosed && Cellar.GetCreature() && Cellar.GetCreature()->GetGateToBreak() == ClosedGates[Index];
		GateMarkers[Index]->SetVisibility(bClosed && (!bBreaking || FMath::Fmod(GetWorld()->GetTimeSeconds(), 0.3) < 0.15));
		if (bClosed)
		{
			// Turned like the gate
			const bool bHorizontal = ClosedGates[Index] % 2 == 0;
			GateMarkers[Index]->SetRelativeLocationAndRotation(GetGateLocation(Cellar, ClosedGates[Index]), FRotator(0.0, 0.0, bHorizontal ? 0.0 : 90.0));
		}
	}

	TimeToNextBlip -= DeltaSeconds;
	const ACellarCreature* Creature = Cellar.GetCreature();
	if (TimeToNextBlip > 0.0f)
	{
		return;
	}
	TimeToNextBlip = FourFacingFearCellarMap::BlipInterval;

	const bool bShown = Creature && !Creature->IsHidden();
	CreatureMarker->SetVisibility(bShown);
	if (bShown)
	{
		const FVector Location = Cellar.GetActorTransform().InverseTransformPosition(Creature->GetActorLocation());
		const double CellX = (Location.X - Origin.X) / ACellarPuzzle::CellSize + 0.5;
		const double CellY = (Location.Y - Origin.Y) / ACellarPuzzle::CellSize + 0.5;
		CreatureMarker->SetRelativeLocation(GetLocation(CellX, CellY, 2.0));
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Blip"), GetComponentLocation(), 0.25f);
	}
}
