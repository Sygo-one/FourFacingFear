// Four Facing Fear

#include "Burrow.h"
#include "BurrowKey.h"
#include "CaptivityComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Net/UnrealNetwork.h"

namespace FourFacingFearBurrow
{
	const FIntPoint Steps[] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) };

	/** The wall of the den is 20 cm thick */
	constexpr double DenWall = 20.0;
	constexpr double WallHeight = 270.0;
}

ABurrow::ABurrow()
{
	PrimaryActorTick.bCanEverTick = true;

	Walls = AddInstances(TEXT("Walls"));
	Floors = AddInstances(TEXT("Floors"));
	Ceilings = AddInstances(TEXT("Ceilings"));
	Posts = AddInstances(TEXT("Posts"));

	DoorHinge = CreateDefaultSubobject<USceneComponent>(TEXT("DoorHinge"));
	DoorHinge->SetupAttachment(DenRoot);
	DoorHinge->SetRelativeLocation(FVector(-10.0, -70.0, 0.0));
	AddMesh(TEXT("Door"), TEXT("DenDoor"), DoorHinge);

	for (int32 Index = 0; Index < NumLocks; ++Index)
	{
		UStaticMeshComponent* Padlock = AddMesh(*FString::Printf(TEXT("Padlock%d"), Index), TEXT("Padlock"), DoorHinge);
		Padlock->SetRelativeLocation(FVector(-9.5, 122.0, 75.0 + 40.0 * Index));
		Padlock->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Padlocks.Add(Padlock);
	}

	DoorLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("DoorLight"));
	DoorLight->SetupAttachment(DenRoot);
	DoorLight->SetRelativeLocation(FVector(-70.0, 0.0, 225.0));
	DoorLight->IntensityUnits = ELightUnits::Candelas;
	DoorLight->SetIntensity(1.2f);
	DoorLight->SetAttenuationRadius(500.0f);
	DoorLight->SetLightColor(FLinearColor(1.0f, 0.25f, 0.08f));
}

UInstancedStaticMeshComponent* ABurrow::AddInstances(FName ComponentName)
{
	UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(ComponentName);
	Component->SetupAttachment(DenRoot);
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	return Component;
}

void ABurrow::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABurrow, Seed);
	DOREPLIFETIME(ABurrow, NumKeys);
	DOREPLIFETIME(ABurrow, bDoorOpen);
}

void ABurrow::BeginPlay()
{
	Super::BeginPlay();

	Walls->SetStaticMesh(LoadMesh(TEXT("BurrowWall")));
	Floors->SetStaticMesh(LoadMesh(TEXT("BurrowFloor")));
	Ceilings->SetStaticMesh(LoadMesh(TEXT("BurrowCeiling")));
	Posts->SetStaticMesh(LoadMesh(TEXT("BurrowPost")));

	OnRep_Seed();
	OnRep_NumKeys();

	if (HasAuthority())
	{
		DoorSpot = AInteractiveSpot::SpawnOn(this, FVector(-10.0, 0.0, 115.0), FVector(26.0, 140.0, 225.0), FString());
		DoorSpot->OnUsed.AddUObject(this, &ABurrow::HandleDoorUsed);
		RefreshDoorPrompt();
	}
}

void ABurrow::Open()
{
	if (!HasAuthority())
	{
		return;
	}

	Close();

	Seed = FMath::RandRange(1, MAX_int32 - 1);
	OnRep_Seed();

	for (const FIntPoint& Cell : PickKeyCells())
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = this;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		const FVector Location = GetActorTransform().TransformPosition(GetCellLocation(Cell) + FVector(0.0, 0.0, 110.0));
		if (ABurrowKey* Key = GetWorld()->SpawnActor<ABurrowKey>(Location, GetActorRotation(), SpawnParameters))
		{
			Key->OnUsed.AddUObject(this, &ABurrow::HandleKeyTaken);
			Keys.Add(Key);
		}
	}
}

void ABurrow::Close()
{
	if (!HasAuthority())
	{
		return;
	}

	for (ABurrowKey* Key : Keys)
	{
		if (IsValid(Key))
		{
			Key->Destroy();
		}
	}
	Keys.Empty();

	Seed = 0;
	NumKeys = 0;
	bDoorOpen = false;
	OnRep_Seed();
	OnRep_NumKeys();
	RefreshDoorPrompt();
}

FVector ABurrow::GetCellLocation(const FIntPoint& Cell)
{
	const double X = -FourFacingFearBurrow::DenWall - (GridSize - Cell.X - 0.5) * CellSize;
	const double Y = (Cell.Y - (GridSize - 1) * 0.5) * CellSize;
	return FVector(X, Y, 0.0);
}

FTransform ABurrow::GetEntrance(int32 Index) const
{
	const FVector Offset(Index % 2 == 0 ? -50.0 : 50.0, Index / 2 % 2 == 0 ? -50.0 : 50.0, 100.0);
	return FTransform(GetActorRotation(), GetActorTransform().TransformPosition(GetCellLocation(FIntPoint(0, GridSize / 2)) + Offset));
}

bool ABurrow::IsInside(const FIntPoint& Cell)
{
	return Cell.X >= 0 && Cell.X < GridSize && Cell.Y >= 0 && Cell.Y < GridSize;
}

bool ABurrow::IsPassage(const FIntPoint& Cell, const FIntPoint& Step) const
{
	if (!IsInside(Cell) || !IsInside(Cell + Step))
	{
		return false;
	}

	// The passage belongs to the first of the two cells
	const FIntPoint First(FMath::Min(Cell.X, Cell.X + Step.X), FMath::Min(Cell.Y, Cell.Y + Step.Y));
	return Step.X != 0 ? OpenTowardsDoor[GetCellIndex(First)] : OpenTowardsRight[GetCellIndex(First)];
}

void ABurrow::AddPassage(const FIntPoint& Cell, const FIntPoint& Step)
{
	const FIntPoint First(FMath::Min(Cell.X, Cell.X + Step.X), FMath::Min(Cell.Y, Cell.Y + Step.Y));
	(Step.X != 0 ? OpenTowardsDoor : OpenTowardsRight)[GetCellIndex(First)] = true;
}

void ABurrow::Dig()
{
	OpenTowardsDoor.Init(false, GridSize * GridSize);
	OpenTowardsRight.Init(false, GridSize * GridSize);

	const FRandomStream Random(Seed);
	TArray<bool> Visited;
	Visited.Init(false, GridSize * GridSize);

	// Starts from the entrance, and goes back when it is stuck
	TArray<FIntPoint> Path;
	Path.Add(FIntPoint(0, GridSize / 2));
	Visited[GetCellIndex(Path[0])] = true;

	while (!Path.IsEmpty())
	{
		const FIntPoint Cell = Path.Last();

		TArray<FIntPoint> Choices;
		for (const FIntPoint& Step : FourFacingFearBurrow::Steps)
		{
			if (IsInside(Cell + Step) && !Visited[GetCellIndex(Cell + Step)])
			{
				Choices.Add(Step);
			}
		}

		if (Choices.IsEmpty())
		{
			Path.Pop();
			continue;
		}

		const FIntPoint Step = Choices[Random.RandHelper(Choices.Num())];
		AddPassage(Cell, Step);
		Visited[GetCellIndex(Cell + Step)] = true;
		Path.Add(Cell + Step);
	}

	// A few loops, so that nobody can just follow the wall
	for (int32 Index = 0; Index < GridSize; ++Index)
	{
		const FIntPoint Cell(Random.RandHelper(GridSize - 1), Random.RandHelper(GridSize - 1));
		AddPassage(Cell, FourFacingFearBurrow::Steps[Random.RandHelper(2) * 2]);
	}
}

void ABurrow::OnRep_Seed()
{
	Walls->ClearInstances();
	Floors->ClearInstances();
	Ceilings->ClearInstances();
	Posts->ClearInstances();

	if (Seed == 0 || !Walls->GetStaticMesh())
	{
		return;
	}
	Dig();

	const double Half = CellSize * 0.5;
	const FRotator Sideways(0.0, 90.0, 0.0);
	const FIntPoint DoorCell(GridSize - 1, GridSize / 2);

	for (int32 Y = 0; Y < GridSize; ++Y)
	{
		for (int32 X = 0; X < GridSize; ++X)
		{
			const FIntPoint Cell(X, Y);
			const FVector Center = GetCellLocation(Cell);

			Floors->AddInstance(FTransform(Center));
			Ceilings->AddInstance(FTransform(Center + FVector(0.0, 0.0, FourFacingFearBurrow::WallHeight)));

			// Each cell places two walls, and the ones of the border that nobody else would place
			if (!IsPassage(Cell, FIntPoint(1, 0)) && Cell != DoorCell)
			{
				Walls->AddInstance(FTransform(Sideways, Center + FVector(Half, 0.0, 0.0)));
			}
			if (!IsPassage(Cell, FIntPoint(0, 1)))
			{
				Walls->AddInstance(FTransform(Center + FVector(0.0, Half, 0.0)));
			}
			if (X == 0)
			{
				Walls->AddInstance(FTransform(Sideways, Center + FVector(-Half, 0.0, 0.0)));
			}
			if (Y == 0)
			{
				Walls->AddInstance(FTransform(Center + FVector(0.0, -Half, 0.0)));
			}
		}
	}

	for (int32 Y = 0; Y <= GridSize; ++Y)
	{
		for (int32 X = 0; X <= GridSize; ++X)
		{
			Posts->AddInstance(FTransform(GetCellLocation(FIntPoint(X, Y)) + FVector(-Half, -Half, 0.0)));
		}
	}
}

TArray<int32> ABurrow::GetDistances(const FIntPoint& Start) const
{
	TArray<int32> Distances;
	Distances.Init(-1, GridSize * GridSize);
	Distances[GetCellIndex(Start)] = 0;

	TArray<FIntPoint> Queue;
	Queue.Add(Start);
	for (int32 Index = 0; Index < Queue.Num(); ++Index)
	{
		const FIntPoint Cell = Queue[Index];
		for (const FIntPoint& Step : FourFacingFearBurrow::Steps)
		{
			if (IsPassage(Cell, Step) && Distances[GetCellIndex(Cell + Step)] < 0)
			{
				Distances[GetCellIndex(Cell + Step)] = Distances[GetCellIndex(Cell)] + 1;
				Queue.Add(Cell + Step);
			}
		}
	}
	return Distances;
}

TArray<FIntPoint> ABurrow::PickKeyCells() const
{
	TArray<FIntPoint> Picked;
	TArray<TArray<int32>> Distances;
	Distances.Add(GetDistances(FIntPoint(0, GridSize / 2)));
	Distances.Add(GetDistances(FIntPoint(GridSize - 1, GridSize / 2)));

	while (Picked.Num() < NumLocks)
	{
		FIntPoint Best(0, 0);
		float BestScore = -1.0f;

		for (int32 Y = 0; Y < GridSize; ++Y)
		{
			for (int32 X = 0; X < GridSize; ++X)
			{
				const FIntPoint Cell(X, Y);
				int32 Closest = MAX_int32;
				for (const TArray<int32>& DistancesFrom : Distances)
				{
					Closest = FMath::Min(Closest, DistancesFrom[GetCellIndex(Cell)]);
				}

				// Not always the farthest one
				const float Score = Closest * FMath::FRandRange(0.6f, 1.0f);
				if (Score > BestScore)
				{
					BestScore = Score;
					Best = Cell;
				}
			}
		}

		Picked.Add(Best);
		Distances.Add(GetDistances(Best));
	}
	return Picked;
}

void ABurrow::HandleKeyTaken(AInteractiveSpot* Spot, APawn* Player)
{
	Keys.RemoveAll([Spot](const ABurrowKey* Key) { return Key == Spot; });
	Spot->Destroy();

	++NumKeys;
	OnRep_NumKeys();
	RefreshDoorPrompt();
}

void ABurrow::OnRep_NumKeys()
{
	for (int32 Index = 0; Index < Padlocks.Num(); ++Index)
	{
		Padlocks[Index]->SetVisibility(Index >= NumKeys);
	}

	const bool bInBurrow = AFourFacingFearPlayerState::GetLocalPlace(GetWorld()) == EPlayerPlace::Burrow;
	if (NumKeys > 0 && bInBurrow)
	{
		// Everybody knows that a key was found, wherever they are in the maze
		const APawn* Pawn = GetWorld()->GetFirstPlayerController()->GetPawn();
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Unlock"), Pawn ? Pawn->GetActorLocation() : GetActorLocation(), 0.9f);
	}
}

void ABurrow::RefreshDoorPrompt()
{
	if (!DoorSpot)
	{
		return;
	}

	if (bDoorOpen)
	{
		DoorSpot->SetPrompt(FString());
	}
	else if (NumKeys < NumLocks)
	{
		DoorSpot->SetPrompt(FString::Printf(TEXT("!Locked (%d / %d keys)"), NumKeys, NumLocks));
	}
	else
	{
		DoorSpot->SetPrompt(TEXT("Open the door"));
	}

	// An open door must not stop the interactions behind it
	DoorSpot->SetActorEnableCollision(!bDoorOpen);
}

void ABurrow::HandleDoorUsed(AInteractiveSpot* Spot, APawn* Player)
{
	const AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Player);
	if (bDoorOpen || NumKeys < NumLocks || !State || State->GetPlace() != EPlayerPlace::Burrow)
	{
		return;
	}

	bDoorOpen = true;
	OnRep_DoorOpen();
	RefreshDoorPrompt();

	if (UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld()))
	{
		Captivity->HandleDenOpened();
	}
}

void ABurrow::OnRep_DoorOpen()
{
	if (bDoorOpen && HasActorBegunPlay())
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_DoorOpen"), DoorHinge->GetComponentLocation());
	}
}

void ABurrow::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Opens towards the den, faster than the doors of the house
	const float Yaw = FMath::FInterpConstantTo(DoorHinge->GetRelativeRotation().Yaw, bDoorOpen ? -100.0f : 0.0f, DeltaSeconds, 90.0f);
	DoorHinge->SetRelativeRotation(FRotator(0.0f, Yaw, 0.0f));
}
