// Four Facing Fear

#include "CellarMap.h"
#include "CellarCreature.h"
#include "CellarPuzzle.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Den/DenActor.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "GameFramework/PlayerController.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Materials/MaterialInterface.h"
#include "Settings/FourFacingFearSettings.h"
#include "UI/PaintedTextComponent.h"

namespace FourFacingFearCellarMap
{
	/** Size of a room, of a doorway, and thickness of a wall, in cm */
	constexpr double CellSize = 40.0;
	constexpr double DoorwaySize = 15.0;
	constexpr double WallSize = 2.6;

	constexpr float BlipInterval = 1.0f;

	constexpr double GateSize = 20.0;

	/** From the middle of a gate to its key, along the wall */
	constexpr double KeyDistance = 14.5;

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

FVector UCellarMap::FindLocation(const FVector& CellarLocation, double Depth)
{
	const FVector Origin = ACellarPuzzle::GetCellCenter(FIntPoint::ZeroValue);
	const FVector Cells = (CellarLocation - Origin) / ACellarPuzzle::CellSize;
	return GetLocation(Cells.X + 0.5, Cells.Y + 0.5, Depth);
}

FVector UCellarMap::GetGateLocation(const ACellarPuzzle& Cellar, int32 Gate) const
{
	FIntPoint Cell;
	FIntPoint Step;
	Cellar.GetGrid().GetGateSides(Gate, Cell, Step);
	return GetLocation(Cell.X + 0.5 + Step.X * 0.5, Cell.Y + 0.5 + Step.Y * 0.5, 2.5);
}

UInstancedStaticMeshComponent* UCellarMap::AddBoxes(const TCHAR* Material)
{
	UInstancedStaticMeshComponent* Boxes = NewObject<UInstancedStaticMeshComponent>(GetOwner());
	Boxes->SetupAttachment(this);
	Boxes->SetMobility(EComponentMobility::Movable);
	Boxes->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Boxes->SetMaterial(0, ADenActor::LoadMaterial(Material));
	Boxes->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Boxes->SetCastShadow(false);
	Boxes->RegisterComponent();
	Parts.Add(Boxes);
	return Boxes;
}

UStaticMeshComponent* UCellarMap::AddPicture(const FString& Name, const FVector& Location, double Size)
{
	UStaticMeshComponent* Picture = NewObject<UStaticMeshComponent>(GetOwner());
	Picture->SetupAttachment(this);
	Picture->SetStaticMesh(ADenActor::LoadMesh(TEXT("Icon") + Name));
	Picture->SetRelativeLocation(Location);
	Picture->SetRelativeScale3D(FVector(1.0, Size / 100.0, Size / 100.0));
	Picture->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Picture->SetCastShadow(false);
	Picture->RegisterComponent();
	Parts.Add(Picture);
	return Picture;
}

void UCellarMap::Build(const ACellarPuzzle& Cellar)
{
	using namespace FourFacingFearCellarMap;

	const FMazeGrid& Grid = Cellar.GetGrid();
	const FVector2D Size(Grid.GetSize().Y * CellSize, Grid.GetSize().X * CellSize);
	const FVector Middle(0.0, 0.0, Size.Y * 0.5);

	AddBoxes(TEXT("Beam"))->AddInstance(MakeBox(Middle - FVector(2.0, 0.0, 0.0), FVector(3.0, Size.X + 14.0, Size.Y + 14.0)));
	AddBoxes(TEXT("White"))->AddInstance(MakeBox(Middle, FVector(1.0, Size.X, Size.Y)));
	Walls = AddBoxes(TEXT("Black"));
	DrawWalls(Cellar);

	for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
	{
		const FIntPoint Cell = Grid.GetCell(Index);
		const FVector Center = GetLocation(Cell.X + 0.5, Cell.Y + 0.5, 0.0);
		if (Cell == ACellarPuzzle::GetEntrance())
		{
			AddPicture(TEXT("WayIn"), Center + FVector(0.8, 0.0, 0.0), 28.0);
			continue;
		}
		if (!Cellar.HasObject(Cell))
		{
			continue;
		}
		AddPicture(Cellar.GetObjectDisc(Cell), Center + FVector(0.8, 0.0, 0.0), 29.0);
		AddPicture(Cellar.GetObjectName(Cell), Center + FVector(1.1, 0.0, 0.0), 24.0);
	}

	for (const FIntPoint& Cell : Cellar.GetLeverCells())
	{
		LeverPictures.Add(AddPicture(TEXT("Lever"), GetLocation(Cell.X + 0.5, Cell.Y + 0.5, 1.5), 29.0));
	}
	for (int32 Index = 0; Index < ACellarPuzzle::MaxClosedGates; ++Index)
	{
		GatePictures.Add(AddPicture(TEXT("Gate"), FVector::ZeroVector, GateSize));
		GatePictures.Last()->SetVisibility(false);
	}
	GhostGate = AddPicture(TEXT("Gate"), FVector::ZeroVector, GateSize);
	GhostGate->SetVisibility(false);
	if (UMaterialInterface* Ghost = ADenActor::LoadMaterial(TEXT("MapGhost")))
	{
		GhostGate->SetMaterial(0, Ghost);
	}
	KeyToPress = NewObject<UPaintedTextComponent>(GetOwner());
	KeyToPress->SetupAttachment(this);
	KeyToPress->SetStyle(4.6f);
	KeyToPress->RegisterComponent();
	Parts.Add(KeyToPress);
	CreaturePictures.Add(AddPicture(TEXT("DiscCreature"), FVector::ZeroVector, 25.0));
	CreaturePictures.Add(AddPicture(TEXT("Creature"), FVector::ZeroVector, 27.0));
	for (UStaticMeshComponent* Picture : CreaturePictures)
	{
		Picture->SetVisibility(false);
	}
	KeyPicture = AddPicture(TEXT("Key"), FVector::ZeroVector, 27.0);

	// Neon yellow, like the key
	KeyLight = NewObject<UPointLightComponent>(GetOwner());
	KeyLight->SetupAttachment(this);
	KeyLight->SetMobility(EComponentMobility::Movable);
	KeyLight->IntensityUnits = ELightUnits::Candelas;
	KeyLight->SetIntensity(0.2f);
	KeyLight->SetAttenuationRadius(35.0f);
	KeyLight->SetLightColor(FLinearColor(0.85f, 1.0f, 0.0f));
	KeyLight->SetCastShadows(false);
	KeyLight->RegisterComponent();
}

void UCellarMap::DrawWalls(const ACellarPuzzle& Cellar)
{
	using namespace FourFacingFearCellarMap;

	const FMazeGrid& Grid = Cellar.GetGrid();
	Walls->ClearInstances();

	for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
	{
		const FIntPoint Cell = Grid.GetCell(Index);
		for (const FIntPoint& Step : FMazeGrid::Steps)
		{
			// Two rooms share a wall: only the first one draws it
			const bool bBackwards = Step.X < 0 || Step.Y < 0;
			if (bBackwards && Grid.IsInside(Cell + Step))
			{
				continue;
			}

			const FVector Middle = GetLocation(Cell.X + 0.5 + Step.X * 0.5, Cell.Y + 0.5 + Step.Y * 0.5, 1.2);
			const FVector Along = Step.X != 0 ? FVector::RightVector : FVector::UpVector;
			const auto AddWall = [&](double Offset, double Length)
			{
				const FVector Size = FVector(1.4, WallSize, WallSize) + Along * (Length - WallSize);
				Walls->AddInstance(MakeBox(Middle + Along * Offset, Size));
			};

			const bool bWayIn = Cell == ACellarPuzzle::GetEntrance() && Step.X < 0;
			if (bWayIn || Grid.IsPassage(Cell, Step))
			{
				// Wall, hole, wall: like on the plan of a house
				const double Length = (CellSize + WallSize - DoorwaySize) * 0.5;
				AddWall((DoorwaySize + Length) * 0.5, Length);
				AddWall((DoorwaySize + Length) * -0.5, Length);
			}
			else
			{
				AddWall(0.0, CellSize + WallSize);
			}
		}
	}
}

int32 UCellarMap::FindAimedGate(const ACellarPuzzle& Cellar) const
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const AFourFacingFearCharacter* Character = PlayerController ? Cast<AFourFacingFearCharacter>(PlayerController->GetPawn()) : nullptr;
	const AInteractiveSpot* Spot = Character ? Cast<AInteractiveSpot>(Character->FindInteractable()) : nullptr;
	if (!Spot || !Spot->IsQuiet() || !Spot->CanInteract())
	{
		return INDEX_NONE;
	}

	// The spots only know their place
	const FVector Location = GetComponentTransform().InverseTransformPosition(Spot->GetActorLocation());
	for (int32 Gate = 0; Gate < Cellar.GetGrid().GetNumGates(); ++Gate)
	{
		if (FVector::Dist(GetGateLocation(Cellar, Gate), Location) < 3.0)
		{
			return Gate;
		}
	}
	return INDEX_NONE;
}

void UCellarMap::PlaceGate(const ACellarPuzzle& Cellar, UStaticMeshComponent& Picture, int32 Gate, double Size) const
{
	FIntPoint Cell;
	FIntPoint Step;
	Cellar.GetGrid().GetGateSides(Gate, Cell, Step);
	Picture.SetRelativeLocationAndRotation(GetGateLocation(Cellar, Gate), FRotator(0.0, 0.0, Step.X != 0 ? 0.0 : 90.0));
	Picture.SetRelativeScale3D(FVector(1.0, Size / 100.0, Size / 100.0));
}

void UCellarMap::UpdatePreview(const ACellarPuzzle& Cellar, int32 AimedGate)
{
	using namespace FourFacingFearCellarMap;

	const bool bAimed = AimedGate != INDEX_NONE;
	const bool bGhost = bAimed && !Cellar.GetClosedGates().Contains(AimedGate);
	GhostGate->SetVisibility(bGhost);
	if (bGhost)
	{
		// Seems to fall into place, again and again
		const double Fall = FMath::Min(1.0, FMath::Fmod(GetWorld()->GetTimeSeconds(), 1.0) / 0.35);
		PlaceGate(Cellar, *GhostGate, AimedGate, GateSize * (1.3 - 0.3 * Fall));
	}

	if (!bAimed)
	{
		KeyToPress->SetText(FString());
		return;
	}

	const UFourFacingFearSettings* GameSettings = GetWorld()->GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();
	const FKey Key = GameSettings ? GameSettings->GetKey(EGameKey::Interact) : EKeys::E;
	if (Key == EKeys::LeftMouseButton || Key == EKeys::RightMouseButton)
	{
		KeyToPress->SetText(Key == EKeys::LeftMouseButton ? TEXT("{left mouse}") : TEXT("{right mouse}"));
	}
	else
	{
		KeyToPress->SetText(FString::Printf(TEXT("{key:%s}"), *Key.GetDisplayName().ToString()));
	}

	FIntPoint Cell;
	FIntPoint Step;
	Cellar.GetGrid().GetGateSides(AimedGate, Cell, Step);
	const FVector Along = Step.X != 0 ? -FVector::RightVector : FVector::UpVector;
	KeyToPress->SetRelativeLocation(GetGateLocation(Cellar, AimedGate) + FVector(1.2, 0.0, 0.0) + Along * KeyDistance);
}

void UCellarMap::Refresh(const ACellarPuzzle& Cellar, float DeltaSeconds)
{
	if (Cellar.GetMazeStage() != ShownStage)
	{
		ShownStage = Cellar.GetMazeStage();
		DrawWalls(Cellar);
	}

	for (int32 Index = 0; Index < LeverPictures.Num(); ++Index)
	{
		LeverPictures[Index]->SetVisibility(!Cellar.IsLeverPulled(Index));
	}

	KeyPicture->SetVisibility(Cellar.IsKeyOnFloor());
	KeyLight->SetVisibility(Cellar.IsKeyOnFloor());
	KeyPicture->SetRelativeLocation(FindLocation(Cellar.GetKeyLocation(), 1.9));
	KeyLight->SetRelativeLocation(KeyPicture->GetRelativeLocation() + FVector(12.0, 0.0, 0.0));

	const int32 AimedGate = FindAimedGate(Cellar);
	UpdatePreview(Cellar, AimedGate);

	const ACellarCreature* Creature = Cellar.GetCreature();
	const TArray<int32>& ClosedGates = Cellar.GetClosedGates();
	for (int32 Index = 0; Index < GatePictures.Num() && Index < ClosedGates.Num(); ++Index)
	{
		// Flashes while the creature is breaking it
		const bool bClosed = ClosedGates[Index] != INDEX_NONE;
		const bool bBreaking = bClosed && Creature && Creature->GetGateToBreak() == ClosedGates[Index];
		GatePictures[Index]->SetVisibility(bClosed && (!bBreaking || FMath::Fmod(GetWorld()->GetTimeSeconds(), 0.3) < 0.15));
		if (bClosed)
		{
			// Shrinks a little when the player can open it
			const double Pulse = ClosedGates[Index] == AimedGate ? 0.85 + 0.1 * FMath::Sin(GetWorld()->GetTimeSeconds() * 9.0) : 1.0;
			PlaceGate(Cellar, *GatePictures[Index], ClosedGates[Index], FourFacingFearCellarMap::GateSize * Pulse);
		}
	}

	TimeToNextBlip -= DeltaSeconds;
	if (TimeToNextBlip > 0.0f)
	{
		return;
	}
	TimeToNextBlip = FourFacingFearCellarMap::BlipInterval;

	const bool bShown = Creature && !Creature->IsHidden();
	for (int32 Index = 0; Index < CreaturePictures.Num(); ++Index)
	{
		CreaturePictures[Index]->SetVisibility(bShown);
		if (bShown)
		{
			const FVector Location = Cellar.GetActorTransform().InverseTransformPosition(Creature->GetActorLocation());
			CreaturePictures[Index]->SetRelativeLocation(FindLocation(Location, 3.0 + 0.3 * Index));
		}
	}
	if (bShown)
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Blip"), GetComponentLocation(), 0.25f);
	}
}
