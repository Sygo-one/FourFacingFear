// Four Facing Fear

#include "CellarPuzzle.h"
#include "CellarCreature.h"
#include "CellarMap.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Den/CaptivityComponent.h"
#include "Den/DenActor.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Math/RandomStream.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace FourFacingFearCellar
{
	/** What an object is for */
	enum class EObjectEffect : uint8
	{
		/** Makes noise after a few seconds: the creature goes there and forgets the players */
		Decoy,

		/** The creature loses the players inside, unless it saw them go in */
		Hide,

		/** Leads to another room */
		Passage,

		/** Traps. The first one works from anywhere, and the others when the creature comes in the room */
		Dance,
		Trip,
		Scare
	};

	/** SM_Cellar followed by the name of the mesh, which is also the one of the picture on the map */
	struct FLandmark
	{
		const TCHAR* Mesh;
		const TCHAR* Prompt;
		const TCHAR* Sound;
		EObjectEffect Effect;

		/** Height of the eyes of the player who hides in it */
		double HideHeight;

		/** When someone uses it, then when it works or when it throws the player out */
		const TCHAR* Lines[2];
	};
	const FLandmark Landmarks[] = {
		{ TEXT("Clock"), TEXT("Set the alarm"), TEXT("S_Cuckoo"), EObjectEffect::Decoy, 0.0, { TEXT("It rings in 5 seconds. RUN!"), TEXT("CUCKOO!") } },
		{ TEXT("Piano"), TEXT("Leave a brick on the keys"), TEXT("S_BadPiano"), EObjectEffect::Decoy, 0.0, { TEXT("The brick slides... 5 seconds. RUN!"), TEXT("A masterpiece.") } },
		{ TEXT("Bathtub"), TEXT("Dive in"), TEXT("S_SlideDown"), EObjectEffect::Passage, 0.0, { TEXT("You came out of another drain. With the duck."), TEXT("") } },
		{ TEXT("Wheelchair"), TEXT("Set a trap"), TEXT("S_SlideUp"), EObjectEffect::Trip, 0.0, { TEXT("The wheelchair waits for a victim."), TEXT("IT RAN INTO THE WHEELCHAIR!") } },
		{ TEXT("Crib"), TEXT("Pinch the baby"), TEXT("S_BabyCry"), EObjectEffect::Decoy, 0.0, { TEXT("It cries in 5 seconds. RUN!"), TEXT("WAAAAAH!") } },
		{ TEXT("Mirror"), TEXT("Turn it towards the door"), TEXT("S_LaughTrack"), EObjectEffect::Scare, 0.0, { TEXT("IT never saw itself. Not yet."), TEXT("IT SAW ITSELF IN THE MIRROR! IT RUNS AWAY!") } },
		{ TEXT("Coffin"), TEXT("Hide in the coffin"), TEXT("S_Creak"), EObjectEffect::Hide, 42.0, { TEXT("COFFIN: Hey! OCCUPIED! Fine, 15 seconds."), TEXT("COFFIN: Time is up. OUT.") } },
		{ TEXT("Barrels"), TEXT("Hide in a barrel"), TEXT("S_Pop"), EObjectEffect::Hide, 62.0, { TEXT("It smells like feet in here."), TEXT("You could not breathe anymore.") } },
		{ TEXT("Washer"), TEXT("Start a cycle with bricks"), TEXT("S_Boing"), EObjectEffect::Decoy, 0.0, { TEXT("It starts in 5 seconds. RUN!"), TEXT("CLONK CLONK CLONK!") } },
		{ TEXT("Wardrobe"), TEXT("Go through the wardrobe"), TEXT("S_Pop"), EObjectEffect::Passage, 0.0, { TEXT("Wait. This is not the same room."), TEXT("") } },
		{ TEXT("Cage"), TEXT("Free the chicken"), TEXT("S_Cluck"), EObjectEffect::Scare, 0.0, { TEXT("The chicken guards this room now."), TEXT("THE CHICKEN ATTACKS! IT RUNS AWAY!") } },
		{ TEXT("Fridge"), TEXT("Hide in the fridge"), TEXT("S_Pop"), EObjectEffect::Hide, 120.0, { TEXT("The cheese makes some room."), TEXT("You are too cold to stay.") } },
		{ TEXT("Gramophone"), TEXT("Play the record"), TEXT("S_Party"), EObjectEffect::Dance, 0.0, { TEXT("IT LOVES THIS SONG!"), TEXT("IT IS DANCING! GO, GO, GO!") } },
		{ TEXT("Boiler"), TEXT("Close the valve"), TEXT("S_Steam"), EObjectEffect::Decoy, 0.0, { TEXT("It whistles in 5 seconds. RUN!"), TEXT("TOOOOT!") } },
		{ TEXT("Candles"), TEXT("Burn the beans"), TEXT("S_Raspberry"), EObjectEffect::Decoy, 0.0, { TEXT("5 seconds before... you will see. RUN!"), TEXT("That was not a candle.") } },
		{ TEXT("Dummy"), TEXT("Put banana peels around it"), TEXT("S_Honk"), EObjectEffect::Trip, 0.0, { TEXT("DUMMY: Good evening. Mind your step."), TEXT("IT SLIPPED ON A BANANA!") } },
		{ TEXT("TV"), TEXT("Turn up the volume"), TEXT("S_LaughTrack"), EObjectEffect::Decoy, 0.0, { TEXT("The show starts in 5 seconds. RUN!"), TEXT("HA HA HA HA!") } },
		{ TEXT("Well"), TEXT("Jump in the well"), TEXT("S_SlideDown"), EObjectEffect::Passage, 0.0, { TEXT("WELL: Wrong floor."), TEXT("") } },
		{ TEXT("Bed"), TEXT("Hide under the bed"), TEXT("S_Creak"), EObjectEffect::Hide, 24.0, { TEXT("There is already a sock down here."), TEXT("The sock wants to be alone.") } },
	};

	/** Same colors as the discs of the map */
	FLinearColor GetEffectColor(EObjectEffect Effect)
	{
		switch (Effect)
		{
		case EObjectEffect::Decoy:
			return FLinearColor(1.0f, 0.38f, 0.04f);
		case EObjectEffect::Hide:
			return FLinearColor(0.08f, 1.0f, 0.2f);
		case EObjectEffect::Passage:
			return FLinearColor(0.08f, 0.3f, 1.0f);
		default:
			return FLinearColor(1.0f, 0.08f, 0.45f);
		}
	}

	/** Times in seconds: before a decoy, inside a hiding place, before a trap gives up, and for the traps themselves */
	constexpr float DecoyDelay = 5.0f;
	constexpr float HideDuration = 15.0f;
	constexpr float TrapDuration = 60.0f;
	constexpr float TripDuration = 4.0f;
	constexpr float ScareDuration = 8.0f;

	/** Time before an object can be used again */
	float GetRestDuration(EObjectEffect Effect)
	{
		switch (Effect)
		{
		case EObjectEffect::Hide:
		case EObjectEffect::Passage:
			return 5.0f;
		case EObjectEffect::Dance:
			return 45.0f;
		default:
			return 25.0f;
		}
	}

	constexpr float ObjectLight = 0.45f;

	/** The objects move a little when a player is closer than this */
	constexpr double IdleDistance = 430.0;

	/** How long an object shakes, in seconds */
	constexpr float ShakeDuration = 1.1f;
	constexpr float DanceDuration = 10.0f;

	constexpr int32 NumLandmarks = UE_ARRAY_COUNT(Landmarks);

	constexpr int32 NumLoops = 10;

	/** Fewest rooms between the entrance and a lever, plus one */
	constexpr int32 MinLeverDistance = 3;

	/** Last stage: fewer loops, and never more than three rooms in a line */
	constexpr int32 NumLastLoops = 8;
	constexpr int32 MaxLine = 2;

	/** Time between a lever and the walls, then time for the walls to move, in seconds */
	constexpr float MazeDelay = 2.0f;
	constexpr float WallDuration = 1.4f;

	/** The creature waits until the walls stop */
	constexpr float FreezeDuration = MazeDelay + WallDuration;

	/** Enough to be hidden in the floor or above the ceiling */
	constexpr double WallTravel = 281.0;

	/** Height of a gate when it is open, hidden above the passage */
	constexpr double OpenHeight = 236.0;
	constexpr double GateSpeed = 420.0;
	constexpr double LeverAngle = 40.0;

	const FLinearColor RedLight(1.0f, 0.06f, 0.03f);
	const FLinearColor GreenLight(0.1f, 1.0f, 0.2f);

	/** From -1 to 1 on both axes */
	FVector GetCornerSide(int32 Corner)
	{
		return FVector((Corner & 1) ? 1.0 : -1.0, (Corner & 2) ? 1.0 : -1.0, 0.0);
	}
}

ACellarPuzzle::ACellarPuzzle()
{
	PrimaryActorTick.bCanEverTick = true;

	// On the wall on the right of the players, turned towards the room
	Map = CreateDefaultSubobject<UCellarMap>(TEXT("Map"));
	Map->SetupAttachment(PuzzleRoot);
	Map->SetRelativeLocationAndRotation(FVector(-500.0, 236.0, 40.0), FRotator(0.0, -90.0, 0.0));

	Grids.Init(FMazeGrid(GridSizeX, GridSizeY), NumLevers + 1);
	ObjectStates.Init(EObjectState::Ready, GridSizeX * GridSizeY);
	ObjectTimes.Init(0.0f, GridSizeX * GridSizeY);
	ObjectIdleTimes.Init(3.0f, GridSizeX * GridSizeY);
	ClosedGates.Init(INDEX_NONE, MaxClosedGates);
	ShownGates.Init(INDEX_NONE, MaxClosedGates);
	GateTimes.Init(0.0f, MaxClosedGates);
	FallAges.Init(-1.0f, MaxClosedGates);
	FallAngles.Init(0.0, MaxClosedGates);
}

void ACellarPuzzle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ACellarPuzzle, Seed);
	DOREPLIFETIME(ACellarPuzzle, PulledLevers);
	DOREPLIFETIME(ACellarPuzzle, ClosedGates);
	DOREPLIFETIME(ACellarPuzzle, Creature);
	DOREPLIFETIME(ACellarPuzzle, MazeStage);
	DOREPLIFETIME(ACellarPuzzle, ObjectStates);
	DOREPLIFETIME(ACellarPuzzle, KeyHolder);
	DOREPLIFETIME(ACellarPuzzle, KeyLocation);
}

void ACellarPuzzle::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		Seed = FMath::RandRange(1, MAX_int32 - 1);
	}
	Build();

	if (HasAuthority())
	{
		SpawnSpots();
	}
}

void ACellarPuzzle::OnRep_Seed()
{
	Build();
}

void ACellarPuzzle::Build()
{
	// The seed can come before or after the start of this actor
	if (bBuilt || Seed == 0 || !HasActorBegunPlay())
	{
		return;
	}
	bBuilt = true;

	const FRandomStream Random(Seed);
	DigMazes(Random);
	PickLeverCells(Random);
	PickLandmarks(Random);
	BuildRooms();
	BuildMaze();
	BuildLevers();
	Map->Build(*this);

	OnRep_PulledLevers(PulledLevers);
}

void ACellarPuzzle::DigMazes(const FRandomStream& Random)
{
	using namespace FourFacingFearCellar;

	// As deep as possible
	VaultCell = FIntPoint(GridSizeX - 1, Random.RandHelper(GridSizeY));

	for (int32 Stage = 0; Stage < Grids.Num(); ++Stage)
	{
		FMazeGrid& Grid = Grids[Stage];
		if (Stage == NumLevers)
		{
			Grid.DigWinding(Random, GetEntrance(), NumLastLoops, MaxLine);
			continue;
		}

		Grid.Dig(Random, GetEntrance(), NumLoops, VaultCell);

		// Always two ways to go back to the entrance
		for (const FIntPoint& Step : FMazeGrid::Steps)
		{
			if (Grid.GetNumPassages(GetEntrance()) < 2)
			{
				Grid.AddPassage(GetEntrance(), Step);
			}
		}
	}
}

void ACellarPuzzle::PickLandmarks(const FRandomStream& Random)
{
	const FMazeGrid& Grid = GetGrid();

	// Nothing else in the rooms of the levers and of the key
	const auto IsPlain = [this](const FIntPoint& Cell) { return Cell == GetEntrance() || Cell == VaultCell || LeverCells.Contains(Cell); };
	int32 NumObjects = 0;
	for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
	{
		NumObjects += IsPlain(Grid.GetCell(Index)) ? 0 : 1;
	}

	// Every object is used once before any of them comes back: two rooms can look alike, but never three
	TArray<int32> Objects;
	while (Objects.Num() < NumObjects)
	{
		TArray<int32> Shuffled;
		for (int32 Index = 0; Index < FourFacingFearCellar::NumLandmarks; ++Index)
		{
			Shuffled.Insert(Index, Random.RandHelper(Index + 1));
		}
		Objects.Append(Shuffled);
	}
	Objects.SetNum(NumObjects);
	for (int32 Index = Objects.Num() - 1; Index > 0; --Index)
	{
		Objects.Swap(Index, Random.RandHelper(Index + 1));
	}
	for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
	{
		Landmarks.Add(IsPlain(Grid.GetCell(Index)) ? INDEX_NONE : Objects.Pop());
		Corners.Add(Random.RandHelper(4));
	}
}

void ACellarPuzzle::PickLeverCells(const FRandomStream& Random)
{
	// Always the first maze, even for a player who joins later
	const FMazeGrid& Grid = Grids[0];

	// Far from the entrance and from each other, but not always the farthest ones
	TArray<TArray<int32>> Distances;
	Distances.Add(Grid.GetDistances(GetEntrance()));

	while (LeverCells.Num() < NumLevers)
	{
		int32 Best = 0;
		double BestScore = -1.0;
		for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
		{
			// The walls move: the distance without them matters too
			const FIntPoint Offset = Grid.GetCell(Index) - GetEntrance();
			if (FMath::Abs(Offset.X) + FMath::Abs(Offset.Y) < FourFacingFearCellar::MinLeverDistance)
			{
				continue;
			}

			int32 Closest = MAX_int32;
			for (const TArray<int32>& DistancesFrom : Distances)
			{
				Closest = FMath::Min(Closest, DistancesFrom[Index]);
			}

			const double Score = Closest * Random.FRandRange(0.6, 1.0);
			if (Score > BestScore)
			{
				BestScore = Score;
				Best = Index;
			}
		}
		LeverCells.Add(Grid.GetCell(Best));
		Distances.Add(Grid.GetDistances(Grid.GetCell(Best)));
	}
}

FVector ACellarPuzzle::GetCellCenter(const FIntPoint& Cell)
{
	return FVector(CorridorLength + (Cell.X + 0.5) * CellSize, (Cell.Y - (GridSizeY - 1) * 0.5) * CellSize, 0.0);
}

bool ACellarPuzzle::FindCell(const FVector& LocalLocation, FIntPoint& OutCell) const
{
	OutCell.X = FMath::FloorToInt32((LocalLocation.X - CorridorLength) / CellSize);
	OutCell.Y = FMath::FloorToInt32(LocalLocation.Y / CellSize + GridSizeY * 0.5);
	return GetGrid().IsInside(OutCell);
}

FString ACellarPuzzle::GetObjectName(const FIntPoint& Cell) const
{
	const int32 Landmark = Landmarks[GetGrid().GetIndex(Cell)];
	return Landmark == INDEX_NONE ? FString() : FString(FourFacingFearCellar::Landmarks[Landmark].Mesh);
}

FString ACellarPuzzle::GetObjectDisc(const FIntPoint& Cell) const
{
	using namespace FourFacingFearCellar;

	switch (FourFacingFearCellar::Landmarks[Landmarks[GetGrid().GetIndex(Cell)]].Effect)
	{
	case EObjectEffect::Decoy:
		return TEXT("DiscDecoy");
	case EObjectEffect::Hide:
		return TEXT("DiscHide");
	case EObjectEffect::Passage:
		return TEXT("DiscPassage");
	default:
		return TEXT("DiscTrap");
	}
}

FTransform ACellarPuzzle::GetArrival(int32 Index) const
{
	// In front of the map
	const FVector Location(-650.0 + 100.0 * (Index % 4), -80.0, 100.0);
	return FTransform(FRotator(0.0, 90.0, 0.0), Location) * GetActorTransform();
}

bool ACellarPuzzle::Contains(const FVector& Location) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(Location);
	return Local.X > -1600.0 && Local.X < CorridorLength + GridSizeX * CellSize + 100.0 && FMath::Abs(Local.Y) < GridSizeY * CellSize * 0.5 + 100.0 && FMath::Abs(Local.Z) < 600.0;
}

int32 ACellarPuzzle::GetNumPulled() const
{
	return FMath::CountBits(PulledLevers);
}

UInstancedStaticMeshComponent* ACellarPuzzle::AddInstances(const FString& MeshName)
{
	// Same name on every machine: the server cannot correct the place of a player who stands on something unknown
	UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this, *FString::Printf(TEXT("Part%d"), Parts.Num()));
	Component->SetNetAddressable();
	Component->SetupAttachment(PuzzleRoot);
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetStaticMesh(ADenActor::LoadMesh(TEXT("Cellar") + MeshName));
	Component->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Component->RegisterComponent();
	Parts.Add(Component);
	return Component;
}

UStaticMeshComponent* ACellarPuzzle::AddMesh(const FString& MeshName, const FVector& Location, double Yaw, bool bSolid)
{
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Part%d"), Parts.Num()));
	Component->SetNetAddressable();
	Component->SetupAttachment(PuzzleRoot);
	Component->SetRelativeLocationAndRotation(Location, FRotator(0.0, Yaw, 0.0));
	Component->SetStaticMesh(ADenActor::LoadMesh(TEXT("Cellar") + MeshName));
	Component->SetCollisionProfileName(bSolid ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	Component->RegisterComponent();
	Parts.Add(Component);
	return Component;
}

UPointLightComponent* ACellarPuzzle::AddLight(const FVector& Location, const FLinearColor& Color, float Intensity, float Radius, bool bShadows)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(PuzzleRoot);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetRelativeLocation(Location);
	Light->IntensityUnits = ELightUnits::Candelas;
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(Color);
	Light->SetCastShadows(bShadows);
	Light->RegisterComponent();
	Parts.Add(Light);
	return Light;
}

void ACellarPuzzle::AddSign(const FString& Text, const FVector& Location, double Yaw, float Size, const FColor& Color)
{
	UTextRenderComponent* Sign = NewObject<UTextRenderComponent>(this);
	Sign->SetupAttachment(PuzzleRoot);
	Sign->SetRelativeLocationAndRotation(Location, FRotator(0.0, Yaw, 0.0));
	Sign->SetHorizontalAlignment(EHTA_Center);
	Sign->SetVerticalAlignment(EVRTA_TextCenter);
	Sign->SetWorldSize(Size);
	Sign->SetTextRenderColor(Color);
	Sign->SetText(FText::FromString(Text));
	Sign->RegisterComponent();
	Parts.Add(Sign);
}

void ACellarPuzzle::BuildRooms()
{
	UInstancedStaticMeshComponent* Floors = AddInstances(TEXT("Floor"));
	UInstancedStaticMeshComponent* Ceilings = AddInstances(TEXT("Ceiling"));
	UInstancedStaticMeshComponent* Walls = AddInstances(TEXT("Wall"));
	UInstancedStaticMeshComponent* Arches = AddInstances(TEXT("Arch"));
	UInstancedStaticMeshComponent* Posts = AddInstances(TEXT("Post"));
	const FRotator Sideways(0.0, 90.0, 0.0);

	// The way out, the two halves of the map room, then the corridor
	const int32 NumCorridorParts = FMath::RoundToInt32(CorridorLength / CellSize);
	for (int32 Index = -3; Index < NumCorridorParts; ++Index)
	{
		const FVector Center((Index + 0.5) * CellSize, 0.0, 0.0);
		const double HalfWidth = Index < 0 ? CellSize * 0.5 : 100.0;
		Floors->AddInstance(FTransform(Center));
		Ceilings->AddInstance(FTransform(Center));
		Walls->AddInstance(FTransform(Center + FVector(0.0, HalfWidth, 0.0)));
		Walls->AddInstance(FTransform(Center - FVector(0.0, HalfWidth, 0.0)));
	}
	Walls->AddInstance(FTransform(Sideways, FVector(-3.0 * CellSize, 0.0, 0.0)));
	Arches->AddInstance(FTransform(Sideways, FVector(-2.0 * CellSize, 0.0, 0.0)));
	Arches->AddInstance(FTransform(Sideways, FVector::ZeroVector));

	for (int32 X = -3; X <= 0; ++X)
	{
		for (const double Side : { -1.0, 1.0 })
		{
			if (X != -1)
			{
				Posts->AddInstance(FTransform(FVector(X * CellSize, Side * CellSize * 0.5, 0.0)));
			}
		}
	}

	const FLinearColor Warm(1.0f, 0.68f, 0.38f);
	AddMesh(TEXT("Lamp"), FVector(-500.0, 0.0, 268.0), 0.0, false);
	AddLight(FVector(-500.0, 0.0, 222.0), Warm, 7.0f, 1000.0f, true);
	for (const double X : { 550.0, 1450.0 })
	{
		AddMesh(TEXT("Lamp"), FVector(X, 0.0, 268.0), 0.0, false);
		AddLight(FVector(X, 0.0, 222.0), Warm, 1.0f, 600.0f, false);
	}

	ExitGate = AddMesh(TEXT("Gate"), FVector(-2.0 * CellSize, 0.0, 0.0), 90.0);
	ExitLight = AddLight(FVector(-2.0 * CellSize + 60.0, 0.0, 225.0), FourFacingFearCellar::RedLight, 1.2f, 450.0f, false);

	const FColor Paint(200, 170, 120);
	AddSign(TEXT("EXPLORERS: 2 LEVERS, THEN THE KEY"), FVector(-13.0, 0.0, 247.0), 180.0, 15.0f, Paint);
	AddSign(TEXT("WAY OUT"), FVector(-2.0 * CellSize + 13.0, 0.0, 247.0), 0.0, 15.0f, Paint);
}

void ACellarPuzzle::BuildMaze()
{
	UInstancedStaticMeshComponent* Floors = AddInstances(TEXT("Floor"));
	UInstancedStaticMeshComponent* Ceilings = AddInstances(TEXT("Ceiling"));
	UInstancedStaticMeshComponent* Walls = AddInstances(TEXT("Wall"));
	UInstancedStaticMeshComponent* Arches = AddInstances(TEXT("Arch"));
	UInstancedStaticMeshComponent* Posts = AddInstances(TEXT("Post"));
	MovingWalls = AddInstances(TEXT("Wall"));
	MovingArches = AddInstances(TEXT("Arch"));

	const double Half = CellSize * 0.5;
	for (int32 Index = 0; Index < GetGrid().GetNumCells(); ++Index)
	{
		const FIntPoint Cell = GetGrid().GetCell(Index);
		const FVector Center = GetCellCenter(Cell);
		Floors->AddInstance(FTransform(Center));
		Ceilings->AddInstance(FTransform(Center));

		for (const FIntPoint& Step : FMazeGrid::Steps)
		{
			// Two rooms share a wall: only the first one places it
			const bool bBackwards = Step.X < 0 || Step.Y < 0;
			if (bBackwards && GetGrid().IsInside(Cell + Step))
			{
				continue;
			}

			const bool bCorridor = Cell == GetEntrance() && Step.X < 0;
			const FTransform WallTransform(FRotator(0.0, Step.X != 0 ? 90.0 : 0.0, 0.0), Center + FVector(Step.X, Step.Y, 0.0) * Half);
			if (GetGrid().IsInside(Cell + Step))
			{
				// Placed by UpdateWalls
				MovingWalls->AddInstance(WallTransform);
				MovingArches->AddInstance(WallTransform);
				MovingGates.Add(GetGrid().GetGate(Cell, Step));
				MovingAlphas.Add(GetGrid().IsPassage(Cell, Step) ? 1.0f : 0.0f);
			}
			else
			{
				(bCorridor ? Arches : Walls)->AddInstance(WallTransform);
			}
		}

		ObjectMeshes.Add(nullptr);
		ObjectAges.Add(100.0f);
		ObjectStrengths.Add(1.0f);
		ObjectLights.Add(nullptr);
		if (Landmarks[Index] != INDEX_NONE)
		{
			// Against the wall, turned towards the middle of the room
			const FVector Side = FourFacingFearCellar::GetCornerSide(Corners[Index]);
			ObjectMeshes[Index] = AddMesh(FourFacingFearCellar::Landmarks[Landmarks[Index]].Mesh, Center + Side * FVector(168.0, 160.0, 0.0), Side.X > 0.0 ? 180.0 : 0.0);
			ObjectLights[Index] = AddLight(Center + Side * 105.0 + FVector(0.0, 0.0, 95.0), FourFacingFearCellar::GetEffectColor(FourFacingFearCellar::Landmarks[Landmarks[Index]].Effect), FourFacingFearCellar::ObjectLight, 330.0f, false);
		}
	}

	for (int32 Y = 0; Y <= GridSizeY; ++Y)
	{
		for (int32 X = 0; X <= GridSizeX; ++X)
		{
			Posts->AddInstance(FTransform(GetCellCenter(FIntPoint(X, Y)) - FVector(Half, Half, 0.0)));
		}
	}

	for (int32 Index = 0; Index < MaxClosedGates; ++Index)
	{
		UStaticMeshComponent* Gate = AddMesh(TEXT("Gate"), FVector::ZeroVector, 0.0);
		Gate->SetVisibility(false);
		Gate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GateMeshes.Add(Gate);
	}

	bWallsMoving = true;

	KeyMesh = AddMesh(TEXT("Handle"), FVector::ZeroVector, 0.0, false);
	KeyMesh->SetStaticMesh(ADenActor::LoadMesh(TEXT("Key")));
	KeyLight = AddLight(FVector::ZeroVector, FLinearColor(1.0f, 0.75f, 0.3f), 0.6f, 300.0f, false);
}

void ACellarPuzzle::BuildLevers()
{
	for (const FIntPoint& Cell : LeverCells)
	{
		const FVector Side = -FourFacingFearCellar::GetCornerSide(Corners[GetGrid().GetIndex(Cell)]);
		const FVector Location = GetCellCenter(Cell) + Side * 185.0;
		const double Yaw = Side.X > 0.0 ? 180.0 : 0.0;

		AddMesh(TEXT("Lever"), Location, Yaw);
		LeverHandles.Add(AddMesh(TEXT("Handle"), Location + FVector(0.0, 0.0, 106.0), Yaw, false));
		LeverLights.Add(AddLight(Location + FVector(-Side.X * 25.0, 0.0, 150.0), FourFacingFearCellar::RedLight, 0.5f, 350.0f, false));
	}
}

void ACellarPuzzle::SpawnSpots()
{
	for (int32 Index = 0; Index < LeverCells.Num(); ++Index)
	{
		const FVector Location = LeverHandles[Index]->GetRelativeLocation();
		AInteractiveSpot* Spot = AInteractiveSpot::SpawnOn(this, Location, FVector(90.0, 60.0, 70.0), TEXT("Pull the lever"));
		Spot->OnUsed.AddUObject(this, &ACellarPuzzle::HandleLeverUsed);
		LeverSpots.Add(Spot);
	}

	for (int32 Index = 0; Index < GetGrid().GetNumCells(); ++Index)
	{
		if (Landmarks[Index] != INDEX_NONE)
		{
			const FVector Location = ObjectMeshes[Index]->GetRelativeLocation() + FVector(0.0, 0.0, 85.0);
			AInteractiveSpot* Spot = AInteractiveSpot::SpawnOn(this, Location, FVector(110.0, 135.0, 170.0), FourFacingFearCellar::Landmarks[Landmarks[Index]].Prompt);
			Spot->OnUsed.AddUObject(this, &ACellarPuzzle::HandleObjectUsed);
			ObjectSpots.Add(Index, Spot);
		}
	}

	for (int32 Gate = 0; Gate < GetGrid().GetNumGates(); ++Gate)
	{
		FIntPoint Cell;
		FIntPoint Step;
		GetGrid().GetGateSides(Gate, Cell, Step);
		if (GetGrid().IsInside(Cell + Step))
		{
			// The bar on the map is horizontal between two rooms that follow each other along the X axis
			const FVector Location = Map->GetRelativeTransform().TransformPosition(Map->GetGateLocation(*this, Gate));
			const FVector SpotSize = Step.X != 0 ? FVector(28.0, 10.0, 13.0) : FVector(13.0, 10.0, 28.0);
			AInteractiveSpot* Spot = AInteractiveSpot::SpawnOn(this, Location, SpotSize, FString());
			Spot->SetQuiet();
			Spot->OnUsed.AddUObject(this, &ACellarPuzzle::HandleGateUsed);
			GateSpots.Add(Gate, Spot);
		}
	}
	RefreshGatePrompts();

	ExitSpot = AInteractiveSpot::SpawnOn(this, FVector(-2.0 * CellSize, 0.0, 115.0), FVector(40.0, 160.0, 225.0), TEXT("!Locked: find the key"));
	ExitSpot->OnUsed.AddUObject(this, &ACellarPuzzle::HandleExitUsed);
	DropKey(GetCellCenter(VaultCell));
}

void ACellarPuzzle::DropKey(const FVector& LocalLocation)
{
	KeyHolder = nullptr;
	ExitSpot->SetPrompt(TEXT("!Locked: find the key"));
	KeyLocation = FVector(LocalLocation.X, LocalLocation.Y, 0.0);
	KeySpot = AInteractiveSpot::SpawnOn(this, KeyLocation + FVector(0.0, 0.0, 45.0), FVector(80.0, 80.0, 90.0), TEXT("Take the key"));
	KeySpot->OnUsed.AddUObject(this, &ACellarPuzzle::HandleKeyTaken);
	ForceNetUpdate();
}

void ACellarPuzzle::HandleKeyTaken(AInteractiveSpot* Spot, APawn* Player)
{
	AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(Player);
	if (!Character || Spot != KeySpot || MazeStage < NumLevers)
	{
		return;
	}

	KeySpot->Destroy();
	KeySpot = nullptr;
	KeyHolder = Character;
	HolderLocation = GetActorTransform().InverseTransformPosition(Character->GetActorLocation());
	ExitSpot->SetPrompt(TEXT("Open with the key"));
	OnRep_KeyHolder();
	ForceNetUpdate();

	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Character);
	ShowMessage(FString::Printf(TEXT("%s HAS THE KEY! BACK TO THE MAP ROOM!"), PlayerInfo ? *PlayerInfo->GetPlayerName() : TEXT("SOMEONE")), FLinearColor(1.0f, 0.8f, 0.45f));

	// It jingles
	if (Creature)
	{
		FIntPoint Cell;
		if (FindCell(HolderLocation, Cell))
		{
			Creature->HearNoise(Cell);
		}
	}
}

void ACellarPuzzle::HandleExitUsed(AInteractiveSpot* Spot, APawn* Player)
{
	if (IsSolved())
	{
		return;
	}
	if (!KeyHolder || KeyHolder != Player)
	{
		if (AFourFacingFearPlayerController* PlayerController = Player ? Player->GetController<AFourFacingFearPlayerController>() : nullptr)
		{
			PlayerController->ClientShowMessage(TEXT("YOU NEED THE KEY."), FLinearColor(1.0f, 0.8f, 0.45f));
		}
		return;
	}

	KeyHolder = nullptr;
	Solve();
	ExitSpot->Destroy();
	ExitSpot = nullptr;
	ShowMessage(TEXT("THE WAY OUT IS OPEN!"), FLinearColor(0.35f, 1.0f, 0.4f));
	ForceNetUpdate();
}

void ACellarPuzzle::OnRep_KeyHolder()
{
	if (bBuilt && !IsSolved())
	{
		const FVector Location = KeyHolder ? KeyHolder->GetActorLocation() : GetActorTransform().TransformPosition(KeyLocation);
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Key"), Location);
	}
}

void ACellarPuzzle::UpdateKey()
{
	if (HasAuthority() && !IsSolved() && !KeySpot)
	{
		// Taken by the boar in another way, or gone from the game
		const AFourFacingFearPlayerState* PlayerInfo = IsValid(KeyHolder) ? AFourFacingFearPlayerState::Get(KeyHolder) : nullptr;
		const bool bStillHere = PlayerInfo && PlayerInfo->GetPlace() == EPlayerPlace::House && Contains(KeyHolder->GetActorLocation());
		if (bStillHere)
		{
			HolderLocation = GetActorTransform().InverseTransformPosition(KeyHolder->GetActorLocation());
		}
		else
		{
			DropKey(HolderLocation);
			OnRep_KeyHolder();
			ShowMessage(TEXT("THE KEY FELL ON THE FLOOR."), FLinearColor(1.0f, 0.8f, 0.45f));
		}
	}

	// Turns above the floor, or above the head of its owner, who does not see it
	const double Time = GetWorld()->GetTimeSeconds();
	const bool bVisible = !IsSolved() && !(KeyHolder && KeyHolder->IsLocallyControlled());
	const FVector Base = KeyHolder ? GetActorTransform().InverseTransformPosition(KeyHolder->GetActorLocation()) + FVector(0.0, 0.0, 118.0) : KeyLocation + FVector(0.0, 0.0, 45.0);
	KeyMesh->SetVisibility(bVisible);
	KeyLight->SetVisibility(bVisible);
	KeyMesh->SetRelativeLocationAndRotation(Base + FVector(0.0, 0.0, 5.0 * FMath::Sin(Time * 2.5)), FRotator(0.0, FMath::Fmod(Time * 110.0, 360.0), 0.0));
	KeyMesh->SetRelativeScale3D(FVector(1.6));
	KeyLight->SetRelativeLocation(Base + FVector(0.0, 0.0, 15.0));
}

void ACellarPuzzle::ChangeMaze()
{
	// The gates belong to the old walls
	ClosedGates.Init(INDEX_NONE, MaxClosedGates);
	BrokenGates.Reset();
	MazeStage = GetNumPulled();
	OnRep_MazeStage();
	RefreshGatePrompts();
	ForceNetUpdate();
}

void ACellarPuzzle::OnRep_MazeStage()
{
	if (!bBuilt)
	{
		return;
	}

	bWallsMoving = true;

	// From everywhere at the same time
	for (const FIntPoint& Cell : { FIntPoint(1, 1), FIntPoint(1, GridSizeY - 2), FIntPoint(GridSizeX - 2, GridSizeY / 2) })
	{
		AHouseAmbience::PlayWorldSound(this, AHouseAmbience::LoadSound(TEXT("S_Gate")), GetActorTransform().TransformPosition(GetCellCenter(Cell)), 1.0f, 0.45f);
	}
}

void ACellarPuzzle::UpdateWalls(float DeltaSeconds)
{
	if (!bWallsMoving)
	{
		return;
	}
	bWallsMoving = false;

	for (int32 Index = 0; Index < MovingGates.Num(); ++Index)
	{
		FIntPoint Cell;
		FIntPoint Step;
		GetGrid().GetGateSides(MovingGates[Index], Cell, Step);
		const bool bPassage = GetGrid().IsPassage(Cell, Step);
		const float Target = bPassage ? 1.0f : 0.0f;
		MovingAlphas[Index] = FMath::FInterpConstantTo(MovingAlphas[Index], Target, DeltaSeconds, 1.0f / FourFacingFearCellar::WallDuration);

		if (MovingAlphas[Index] != Target)
		{
			bWallsMoving = true;
			if (!bPassage && HasAuthority())
			{
				PushPlayersAway(MovingGates[Index]);
			}
		}

		// The wall goes in the floor while the arch comes from the ceiling
		FTransform WallTransform = GetGateTransform(MovingGates[Index]);
		FTransform ArchTransform = WallTransform;
		WallTransform.AddToTranslation(FVector(0.0, 0.0, -FourFacingFearCellar::WallTravel * MovingAlphas[Index]));
		ArchTransform.AddToTranslation(FVector(0.0, 0.0, FourFacingFearCellar::WallTravel * (1.0f - MovingAlphas[Index])));
		MovingWalls->UpdateInstanceTransform(Index, WallTransform, false, false, true);
		MovingArches->UpdateInstanceTransform(Index, ArchTransform, false, false, true);
	}
	MovingWalls->MarkRenderStateDirty();
	MovingArches->MarkRenderStateDirty();
}

void ACellarPuzzle::PushPlayersAway(int32 Gate) const
{
	const UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	if (!Captivity)
	{
		return;
	}

	const FTransform GateTransform = GetGateTransform(Gate) * GetActorTransform();
	for (AFourFacingFearCharacter* Player : Captivity->GetPlayers(EPlayerPlace::House))
	{
		if (Player->IsHiding())
		{
			continue;
		}

		// The Y axis of a gate goes through it
		FVector Location = GateTransform.InverseTransformPosition(Player->GetActorLocation());
		if (FMath::Abs(Location.X) < CellSize * 0.5 && FMath::Abs(Location.Y) < 55.0 && FMath::Abs(Location.Z) < 400.0)
		{
			Location.Y = Location.Y < 0.0 ? -75.0 : 75.0;
			Player->TeleportTo(GateTransform.TransformPosition(Location), Player->GetActorRotation(), false, true);
		}
	}
}

void ACellarPuzzle::Open()
{
	if (!HasAuthority() || bOpen)
	{
		return;
	}
	bOpen = true;

	Creature = GetWorld()->SpawnActorDeferred<ACellarCreature>(ACellarCreature::StaticClass(), GetActorTransform(), this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Creature)
	{
		Creature->SetCellar(this);
		Creature->FinishSpawning(GetActorTransform());
	}
}

TArray<AFourFacingFearCharacter*> ACellarPuzzle::GetExplorers() const
{
	TArray<AFourFacingFearCharacter*> Explorers;
	const UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	if (!Captivity)
	{
		return Explorers;
	}

	for (AFourFacingFearCharacter* Player : Captivity->GetPlayers(EPlayerPlace::House))
	{
		FIntPoint Cell;
		const FVector Location = GetActorTransform().InverseTransformPosition(Player->GetActorLocation());
		const bool bOutOfSight = Player->IsHiding() && !SeenPlayers.Contains(Player);
		if (!bOutOfSight && Contains(Player->GetActorLocation()) && FindCell(Location, Cell) && Cell != GetEntrance())
		{
			Explorers.Add(Player);
		}
	}
	return Explorers;
}

void ACellarPuzzle::CatchPlayer(AFourFacingFearCharacter* Player)
{
	Player->StopHiding();
	if (KeyHolder && KeyHolder == Player)
	{
		DropKey(GetActorTransform().InverseTransformPosition(Player->GetActorLocation()));
		OnRep_KeyHolder();
	}

	if (AHouseAmbience* Ambience = AHouseAmbience::Get(GetWorld()))
	{
		Ambience->Catch(Player);
	}
}

bool ACellarPuzzle::CanCreaturePass(const FIntPoint& Cell, const FIntPoint& Step) const
{
	return GetGrid().IsPassage(Cell, Step) && Cell != GetEntrance() && Cell + Step != GetEntrance();
}

bool ACellarPuzzle::IsGateClosed(const FIntPoint& Cell, const FIntPoint& Step) const
{
	return ClosedGates.Contains(GetGrid().GetGate(Cell, Step));
}

void ACellarPuzzle::BreakGate(int32 Gate, const FIntPoint& Step)
{
	const int32 Slot = ClosedGates.IndexOfByKey(Gate);
	if (Slot == INDEX_NONE)
	{
		return;
	}

	ClosedGates[Slot] = INDEX_NONE;
	BrokenGates.Add(Gate, RepairDuration);
	RefreshGatePrompts();

	const FVector GateAxis = GetGateTransform(Gate).TransformVectorNoScale(FVector::RightVector);
	MulticastBreakGate(Slot, Gate, (GateAxis | FVector(Step.X, Step.Y, 0.0)) > 0.0);
	ForceNetUpdate();
}

void ACellarPuzzle::MulticastBreakGate_Implementation(int32 Slot, int32 Gate, bool bForwards)
{
	if (!bBuilt || !GateMeshes.IsValidIndex(Slot))
	{
		return;
	}

	// The gate may already be going up on this machine
	const FTransform Transform = GetGateTransform(Gate);
	ShownGates[Slot] = Gate;
	FallAges[Slot] = 0.0f;
	FallAngles[Slot] = bForwards ? 88.0 : -88.0;
	GateMeshes[Slot]->SetRelativeLocationAndRotation(Transform.GetLocation(), Transform.GetRotation());
	GateMeshes[Slot]->SetVisibility(true);
	GateMeshes[Slot]->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	const FVector Location = GetActorTransform().TransformPosition(Transform.GetLocation() + FVector(0.0, 0.0, 100.0));
	AHouseAmbience::PlayWorldSound(this, AHouseAmbience::LoadSound(TEXT("S_Gate")), Location, 1.0f, 0.75f);
	AHouseAmbience::PlayWorldSound(this, TEXT("S_ArmSlam"), Location);
}

void ACellarPuzzle::ShowMessage(const FString& Text, const FLinearColor& Color) const
{
	if (const UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld()))
	{
		for (const AFourFacingFearCharacter* Player : Captivity->GetPlayers(EPlayerPlace::House))
		{
			if (AFourFacingFearPlayerController* PlayerController = Player->GetController<AFourFacingFearPlayerController>())
			{
				PlayerController->ClientShowMessage(Text, Color);
			}
		}
	}
}

void ACellarPuzzle::HandleLeverUsed(AInteractiveSpot* Spot, APawn* Player)
{
	const int32 Index = LeverSpots.IndexOfByKey(Spot);
	if (Index == INDEX_NONE || IsLeverPulled(Index))
	{
		return;
	}

	const uint8 OldLevers = PulledLevers;
	PulledLevers |= 1 << Index;
	OnRep_PulledLevers(OldLevers);
	Spot->SetPrompt(FString());
	ForceNetUpdate();

	// Time to read before the walls move
	GetWorldTimerManager().SetTimer(MazeTimerHandle, this, &ACellarPuzzle::ChangeMaze, FourFacingFearCellar::MazeDelay, false);
	ShowMessage(GetNumPulled() == NumLevers ? TEXT("THE WALLS ARE MOVING! NOW FIND THE KEY.") : TEXT("THE WALLS ARE MOVING! ONE MORE LEVER."), FLinearColor(1.0f, 0.8f, 0.45f));

	if (Creature)
	{
		Creature->HearNoise(LeverCells[Index]);
		Creature->Freeze(FourFacingFearCellar::FreezeDuration);
	}
	if (AHouseAmbience* Ambience = AHouseAmbience::Get(GetWorld()))
	{
		Ambience->StartBlackout();
	}
}

void ACellarPuzzle::Skip()
{
	if (!HasAuthority() || IsSolved())
	{
		return;
	}

	const uint8 OldLevers = PulledLevers;
	PulledLevers = (1 << NumLevers) - 1;
	OnRep_PulledLevers(OldLevers);
	for (AInteractiveSpot* Spot : LeverSpots)
	{
		Spot->SetPrompt(FString());
	}

	GetWorldTimerManager().ClearTimer(MazeTimerHandle);
	ChangeMaze();
	KeyHolder = nullptr;
	for (AInteractiveSpot* Spot : { KeySpot.Get(), ExitSpot.Get() })
	{
		if (Spot)
		{
			Spot->Destroy();
		}
	}
	KeySpot = nullptr;
	ExitSpot = nullptr;
	Solve();
}

void ACellarPuzzle::OnRep_PulledLevers(uint8 OldLevers)
{
	for (int32 Index = 0; Index < LeverLights.Num(); ++Index)
	{
		LeverLights[Index]->SetLightColor(IsLeverPulled(Index) ? FourFacingFearCellar::GreenLight : FourFacingFearCellar::RedLight);
		if (IsLeverPulled(Index) && (OldLevers & (1 << Index)) == 0)
		{
			AHouseAmbience::PlayWorldSound(this, TEXT("S_Lever"), LeverHandles[Index]->GetComponentLocation());
		}
	}
}

void ACellarPuzzle::SetObjectState(int32 Index, EObjectState NewState, float Duration)
{
	ObjectStates[Index] = NewState;
	ObjectTimes[Index] = Duration;
	if (const TObjectPtr<AInteractiveSpot>* Spot = ObjectSpots.Find(Index))
	{
		(*Spot)->SetPrompt(NewState == EObjectState::Ready ? FourFacingFearCellar::Landmarks[Landmarks[Index]].Prompt : TEXT(""));
	}
	ForceNetUpdate();
}

void ACellarPuzzle::HandleObjectUsed(AInteractiveSpot* Spot, APawn* Player)
{
	using namespace FourFacingFearCellar;

	const TObjectPtr<AInteractiveSpot> SpotPtr = Spot;
	const int32* IndexPtr = ObjectSpots.FindKey(SpotPtr);
	AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(Player);
	if (!IndexPtr || !Character || ObjectStates[*IndexPtr] != EObjectState::Ready)
	{
		return;
	}

	const int32 Index = *IndexPtr;
	const FIntPoint Cell = GetGrid().GetCell(Index);
	const FLandmark& Object = FourFacingFearCellar::Landmarks[Landmarks[Index]];

	switch (Object.Effect)
	{
	case EObjectEffect::Decoy:
		SetObjectState(Index, EObjectState::Armed, DecoyDelay);
		MulticastUseObject(Index, false, Player);
		break;

	case EObjectEffect::Trip:
	case EObjectEffect::Scare:
		SetObjectState(Index, EObjectState::Armed, TrapDuration);
		MulticastUseObject(Index, false, Player);
		break;

	case EObjectEffect::Dance:
		SetObjectState(Index, EObjectState::Resting, GetRestDuration(Object.Effect));
		MulticastUseObject(Index, false, Player);
		if (Creature && Creature->Dance(DanceDuration))
		{
			ShowMessage(Object.Lines[1], FLinearColor(1.0f, 0.5f, 0.9f));
		}
		break;

	case EObjectEffect::Passage:
		SetObjectState(Index, EObjectState::Resting, GetRestDuration(Object.Effect));
		MulticastUseObject(Index, false, Player);
		Teleport(Character, Cell);
		break;

	case EObjectEffect::Hide:
	{
		SetObjectState(Index, EObjectState::Armed, HideDuration);
		MulticastUseObject(Index, false, Player);

		const bool bSeen = Creature && Creature->IsWatching(Character);
		if (bSeen)
		{
			SeenPlayers.AddUnique(Character);
			if (AFourFacingFearPlayerController* PlayerController = Character->GetController<AFourFacingFearPlayerController>())
			{
				PlayerController->ClientShowMessage(TEXT("IT SAW YOU GO IN!"), FLinearColor(1.0f, 0.25f, 0.2f));
			}
		}
		HiddenPlayers.Add(Index, Character);

		// The eyes are 64 cm above the middle of the player
		const FVector Side = GetCornerSide(Corners[Index]);
		const FVector Place = ObjectMeshes[Index]->GetRelativeLocation() + FVector(0.0, 0.0, Object.HideHeight - 64.0);
		const FVector Exit = GetCellCenter(Cell) + Side * 45.0 + FVector(0.0, 0.0, 100.0);
		Character->StartHiding(GetActorTransform().TransformPosition(Place), GetActorTransform().TransformPosition(Exit));
		break;
	}

	default:
		break;
	}
}

void ACellarPuzzle::UpdateObjectStates(float DeltaSeconds)
{
	using namespace FourFacingFearCellar;

	FIntPoint CreatureCell;
	const bool bCreatureHere = Creature && Creature->GetCell(CreatureCell);

	for (int32 Index = 0; Index < ObjectStates.Num(); ++Index)
	{
		if (ObjectStates[Index] == EObjectState::Ready || Landmarks[Index] == INDEX_NONE)
		{
			continue;
		}

		ObjectTimes[Index] -= DeltaSeconds;
		const bool bOver = ObjectTimes[Index] <= 0.0f;
		if (ObjectStates[Index] == EObjectState::Resting)
		{
			if (bOver)
			{
				SetObjectState(Index, EObjectState::Ready, 0.0f);
			}
			continue;
		}

		const FLandmark& Object = FourFacingFearCellar::Landmarks[Landmarks[Index]];
		const FIntPoint Cell = GetGrid().GetCell(Index);
		bool bDone = bOver;
		switch (Object.Effect)
		{
		case EObjectEffect::Decoy:
			if (bOver)
			{
				MulticastUseObject(Index, true, nullptr);
				if (Creature)
				{
					Creature->Distract(Cell);
				}
			}
			break;

		case EObjectEffect::Trip:
		case EObjectEffect::Scare:
			if (bCreatureHere && CreatureCell == Cell)
			{
				const bool bCaught = Object.Effect == EObjectEffect::Trip ? Creature->Trip(TripDuration) : Creature->Flee(ScareDuration);
				if (bCaught)
				{
					bDone = true;
					MulticastUseObject(Index, true, nullptr);
					ShowMessage(Object.Lines[1], FLinearColor(1.0f, 0.5f, 0.9f));
				}
			}
			break;

		case EObjectEffect::Hide:
		{
			AFourFacingFearCharacter* Player = HiddenPlayers.FindRef(Index).Get();
			if (bOver && Player && Player->IsHiding())
			{
				MulticastUseObject(Index, true, Player);
				Player->StopHiding();
			}
			if (!Player || !Player->IsHiding())
			{
				bDone = true;
				HiddenPlayers.Remove(Index);
				SeenPlayers.Remove(Player);
			}
			break;
		}

		default:
			break;
		}

		if (bDone)
		{
			SetObjectState(Index, EObjectState::Resting, GetRestDuration(Object.Effect));
		}
	}
}

void ACellarPuzzle::Teleport(AFourFacingFearCharacter* Player, const FIntPoint& From) const
{
	using namespace FourFacingFearCellar;

	// All the passages are linked, but the ones behind the walls that are still closed do not count
	const TArray<int32> Distances = GetGrid().GetDistances(GetEntrance());
	TArray<int32> Choices;
	for (int32 Index = 0; Index < Landmarks.Num(); ++Index)
	{
		if (Landmarks[Index] != INDEX_NONE && Distances[Index] > 0 && GetGrid().GetCell(Index) != From && FourFacingFearCellar::Landmarks[Landmarks[Index]].Effect == EObjectEffect::Passage)
		{
			Choices.Add(Index);
		}
	}
	while (Choices.IsEmpty())
	{
		const int32 Index = FMath::RandHelper(GetGrid().GetNumCells());
		if (Distances[Index] > 0 && GetGrid().GetCell(Index) != From)
		{
			Choices.Add(Index);
		}
	}

	const FVector Destination = GetCellCenter(GetGrid().GetCell(Choices[FMath::RandHelper(Choices.Num())])) + FVector(0.0, 0.0, 100.0);
	Player->TeleportTo(GetActorTransform().TransformPosition(Destination), Player->GetActorRotation(), false, true);
}

void ACellarPuzzle::MulticastUseObject_Implementation(int32 CellIndex, bool bWorks, APawn* Player)
{
	using namespace FourFacingFearCellar;

	if (!bBuilt || !ObjectMeshes.IsValidIndex(CellIndex) || !ObjectMeshes[CellIndex])
	{
		return;
	}

	const FLandmark& Object = FourFacingFearCellar::Landmarks[Landmarks[CellIndex]];
	const FVector Location = ObjectMeshes[CellIndex]->GetComponentLocation() + FVector(0.0, 0.0, 90.0);

	// The decoys and the traps are only loud when they work
	const bool bWaits = !bWorks && (Object.Effect == EObjectEffect::Decoy || Object.Effect == EObjectEffect::Trip || Object.Effect == EObjectEffect::Scare);
	ObjectAges[CellIndex] = 0.0f;
	ObjectStrengths[CellIndex] = bWaits ? 0.4f : 1.0f;
	if (Object.Effect == EObjectEffect::Dance)
	{
		AHouseAmbience::PlayWorldMusic(this, Object.Sound, Location, 0.45f);
	}
	else
	{
		AHouseAmbience::PlayWorldSound(this, bWaits ? TEXT("S_Pop") : Object.Sound, Location, bWaits ? 0.6f : 1.0f);
	}

	// Everyone in the room reads the line
	AFourFacingFearPlayerController* PlayerController = Cast<AFourFacingFearPlayerController>(GetWorld()->GetFirstPlayerController());
	const APawn* LocalPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (LocalPawn && (LocalPawn == Player || FVector::Dist(LocalPawn->GetActorLocation(), Location) < 450.0))
	{
		PlayerController->ShowSubtitle(Object.Lines[bWorks ? 1 : 0]);
	}
}

void ACellarPuzzle::UpdateObjects(float DeltaSeconds)
{
	using namespace FourFacingFearCellar;

	const float Time = GetWorld()->GetTimeSeconds();
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* LocalPawn = PlayerController ? PlayerController->GetPawn() : nullptr;

	for (int32 Index = 0; Index < ObjectMeshes.Num(); ++Index)
	{
		if (!ObjectMeshes[Index] || !ObjectStates.IsValidIndex(Index))
		{
			continue;
		}

		const FLandmark& Object = FourFacingFearCellar::Landmarks[Landmarks[Index]];
		const bool bReady = ObjectStates[Index] == EObjectState::Ready;
		const bool bArmed = ObjectStates[Index] == EObjectState::Armed;

		// Breathes when it can be used, flashes when it is about to work, and dark in between
		const float Pulse = bReady ? 0.75f + 0.25f * FMath::Sin(Time * 2.0f + Index) : (bArmed ? (FMath::Fmod(Time, 0.5f) < 0.25f ? 1.4f : 0.15f) : 0.0f);
		ObjectLights[Index]->SetIntensity(ObjectLight * Pulse);

		// Calls the player who comes close
		const bool bClose = LocalPawn && FVector::Dist(LocalPawn->GetActorLocation(), ObjectMeshes[Index]->GetComponentLocation()) < IdleDistance;
		if (bClose && (bReady || (bArmed && Object.Effect == EObjectEffect::Decoy)))
		{
			ObjectIdleTimes[Index] -= DeltaSeconds;
			if (ObjectIdleTimes[Index] <= 0.0f)
			{
				ObjectIdleTimes[Index] = bArmed ? 1.0f : FMath::FRandRange(6.0f, 12.0f);
				ObjectAges[Index] = 0.0f;
				ObjectStrengths[Index] = bArmed ? 0.5f : 0.3f;
				const FVector Location = ObjectMeshes[Index]->GetComponentLocation() + FVector(0.0, 0.0, 90.0);
				const bool bMusic = Object.Effect == EObjectEffect::Dance;
				AHouseAmbience::PlayWorldSound(this, bArmed ? TEXT("S_Tick") : (bMusic ? TEXT("S_Squeak") : Object.Sound), Location, bArmed ? 1.0f : 0.15f);
			}
		}
		else if (bArmed)
		{
			ObjectIdleTimes[Index] = 0.0f;
		}

		ObjectAges[Index] += DeltaSeconds;
		if (ObjectAges[Index] > ShakeDuration + 0.2f)
		{
			continue;
		}

		// Squashed and stretched like in a cartoon
		const float Fade = FMath::Max(0.0f, 1.0f - ObjectAges[Index] / ShakeDuration);
		const float Wave = FMath::Sin(ObjectAges[Index] * 26.0f) * Fade * ObjectStrengths[Index];
		const double BaseYaw = GetCornerSide(Corners[Index]).X > 0.0 ? 180.0 : 0.0;
		const bool bSpin = Object.Effect == EObjectEffect::Trip && ObjectStrengths[Index] >= 1.0f;
		const double SpinYaw = bSpin ? 1080.0 * (1.0 - FMath::Square(Fade)) : 0.0;
		ObjectMeshes[Index]->SetRelativeRotation(FRotator(3.0 * Wave, BaseYaw + SpinYaw, 5.0 * Wave));
		ObjectMeshes[Index]->SetRelativeScale3D(FVector(1.0 - 0.07 * Wave, 1.0 - 0.07 * Wave, 1.0 + 0.14 * Wave));
	}
}

void ACellarPuzzle::UpdateBlackout()
{
	const AHouseAmbience* Ambience = AHouseAmbience::Get(GetWorld());
	const bool bDark = Ambience && Ambience->IsBlackout();
	if (!bDark && !bBlackout)
	{
		return;
	}
	bBlackout = bDark;

	for (USceneComponent* Part : Parts)
	{
		if (Part && Part->IsA<UPointLightComponent>())
		{
			// The light of the key follows its own rules when the others come back
			Part->SetVisibility(!bDark && (Part != KeyLight.Get() || KeyMesh->IsVisible()));
		}
	}
}

void ACellarPuzzle::HandleGateUsed(AInteractiveSpot* Spot, APawn* Player)
{
	const TObjectPtr<AInteractiveSpot> SpotPtr = Spot;
	const int32* GatePtr = GateSpots.FindKey(SpotPtr);
	if (!GatePtr)
	{
		return;
	}

	FIntPoint Cell;
	FIntPoint Step;
	GetGrid().GetGateSides(*GatePtr, Cell, Step);
	if (BrokenGates.Contains(*GatePtr) || !GetGrid().IsPassage(Cell, Step))
	{
		return;
	}

	// A closed gate can be opened again
	const int32 UsedSlot = ClosedGates.IndexOfByKey(*GatePtr);
	if (UsedSlot != INDEX_NONE)
	{
		ClosedGates[UsedSlot] = INDEX_NONE;
	}
	else
	{
		// Takes the place of the oldest one if there are too many
		int32 Slot = ClosedGates.IndexOfByKey(INDEX_NONE);
		if (Slot == INDEX_NONE)
		{
			Slot = 0;
			for (int32 Index = 1; Index < MaxClosedGates; ++Index)
			{
				Slot = GateTimes[Index] < GateTimes[Slot] ? Index : Slot;
			}
		}
		ClosedGates[Slot] = *GatePtr;
		GateTimes[Slot] = GateDuration;
	}
	OnRep_ClosedGates();
	RefreshGatePrompts();
	ForceNetUpdate();
}

void ACellarPuzzle::UpdateGateTimers(float DeltaSeconds)
{
	for (auto It = BrokenGates.CreateIterator(); It; ++It)
	{
		It.Value() -= DeltaSeconds;
		if (It.Value() <= 0.0f)
		{
			It.RemoveCurrent();
			RefreshGatePrompts();
		}
	}

	for (int32 Index = 0; Index < MaxClosedGates; ++Index)
	{
		GateTimes[Index] -= DeltaSeconds;
		if (ClosedGates[Index] != INDEX_NONE && GateTimes[Index] <= 0.0f)
		{
			ClosedGates[Index] = INDEX_NONE;
			RefreshGatePrompts();
			ForceNetUpdate();
		}
	}
}

void ACellarPuzzle::RefreshGatePrompts()
{
	for (const TPair<int32, TObjectPtr<AInteractiveSpot>>& Pair : GateSpots)
	{
		FIntPoint Cell;
		FIntPoint Step;
		GetGrid().GetGateSides(Pair.Key, Cell, Step);
		if (!GetGrid().IsPassage(Cell, Step))
		{
			Pair.Value->SetPrompt(FString());
		}
		else if (BrokenGates.Contains(Pair.Key))
		{
			Pair.Value->SetPrompt(TEXT("!Broken"));
		}
		else
		{
			Pair.Value->SetPrompt(ClosedGates.Contains(Pair.Key) ? TEXT("Open") : TEXT("Close"));
		}
	}
}

FTransform ACellarPuzzle::GetGateTransform(int32 Gate) const
{
	FIntPoint Cell;
	FIntPoint Step;
	GetGrid().GetGateSides(Gate, Cell, Step);
	return FTransform(FRotator(0.0, Step.X != 0 ? 90.0 : 0.0, 0.0), GetCellCenter(Cell) + FVector(Step.X, Step.Y, 0.0) * CellSize * 0.5);
}

void ACellarPuzzle::OnRep_ClosedGates()
{
	if (!bBuilt)
	{
		return;
	}

	for (int32 Index = 0; Index < GateMeshes.Num() && Index < ClosedGates.Num(); ++Index)
	{
		if (ClosedGates[Index] != INDEX_NONE && ClosedGates[Index] != ShownGates[Index])
		{
			// Falls from above the passage
			ShownGates[Index] = ClosedGates[Index];
			FallAges[Index] = -1.0f;
			const FTransform Transform = GetGateTransform(ShownGates[Index]);
			GateMeshes[Index]->SetRelativeLocationAndRotation(Transform.GetLocation() + FVector(0.0, 0.0, FourFacingFearCellar::OpenHeight), Transform.GetRotation());
			GateMeshes[Index]->SetVisibility(true);
			GateMeshes[Index]->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			AHouseAmbience::PlayWorldSound(this, TEXT("S_Gate"), GetActorTransform().TransformPosition(Transform.GetLocation() + FVector(0.0, 0.0, 120.0)));
		}
	}
}

void ACellarPuzzle::UpdateMovingParts(float DeltaSeconds)
{
	const float Step = static_cast<float>(FourFacingFearCellar::GateSpeed) * DeltaSeconds;
	for (int32 Index = 0; Index < GateMeshes.Num() && Index < ClosedGates.Num(); ++Index)
	{
		if (ShownGates[Index] == INDEX_NONE)
		{
			continue;
		}

		if (FallAges[Index] >= 0.0f)
		{
			// Falls faster and faster, stays there for a moment, then goes away
			FallAges[Index] += DeltaSeconds;
			const FTransform Transform = GetGateTransform(ShownGates[Index]);
			const double Angle = FallAngles[Index] * FMath::Square(FMath::Min(1.0, FallAges[Index] / 0.45));
			GateMeshes[Index]->SetRelativeRotation(Transform.GetRotation() * FRotator(0.0, 0.0, Angle).Quaternion());
			if (FallAges[Index] > 5.0f)
			{
				FallAges[Index] = -1.0f;
				ShownGates[Index] = INDEX_NONE;
				GateMeshes[Index]->SetVisibility(false);
			}
			continue;
		}

		const bool bClosed = ClosedGates[Index] == ShownGates[Index];
		FVector Location = GateMeshes[Index]->GetRelativeLocation();
		Location.Z = bClosed ? FMath::Max(0.0, Location.Z - Step) : FMath::Min(FourFacingFearCellar::OpenHeight, Location.Z + Step);
		GateMeshes[Index]->SetRelativeLocation(Location);

		// Rattles under the blows of the creature
		const bool bRattles = Creature && Creature->GetGateToBreak() == ShownGates[Index];
		const double Rattle = bRattles ? 2.0 * FMath::Sin(GetWorld()->GetTimeSeconds() * 45.0) : 0.0;
		GateMeshes[Index]->SetRelativeRotation(GetGateTransform(ShownGates[Index]).GetRotation() * FRotator(0.0, 0.0, Rattle).Quaternion());

		if (!bClosed && Location.Z >= FourFacingFearCellar::OpenHeight)
		{
			ShownGates[Index] = INDEX_NONE;
			GateMeshes[Index]->SetVisibility(false);
			GateMeshes[Index]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	for (int32 Index = 0; Index < LeverHandles.Num(); ++Index)
	{
		FRotator Rotation = LeverHandles[Index]->GetRelativeRotation();
		const double Target = IsLeverPulled(Index) ? -FourFacingFearCellar::LeverAngle : FourFacingFearCellar::LeverAngle;
		Rotation.Pitch = FMath::FInterpConstantTo(Rotation.Pitch, Target, static_cast<double>(DeltaSeconds), 220.0);
		LeverHandles[Index]->SetRelativeRotation(Rotation);
	}

	if (IsSolved() && ExitGate->GetRelativeLocation().Z < FourFacingFearCellar::OpenHeight)
	{
		if (ExitGate->GetRelativeLocation().Z <= 0.0)
		{
			AHouseAmbience::PlayWorldSound(this, TEXT("S_Gate"), ExitGate->GetComponentLocation());
			ExitLight->SetLightColor(FourFacingFearCellar::GreenLight);
			ExitLight->SetIntensity(3.0f);
		}
		ExitGate->SetRelativeLocation(ExitGate->GetRelativeLocation() + FVector(0.0, 0.0, Step * 0.4));
	}
}

void ACellarPuzzle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bBuilt)
	{
		return;
	}

	if (HasAuthority())
	{
		UpdateGateTimers(DeltaSeconds);
		UpdateObjectStates(DeltaSeconds);
	}
	UpdateWalls(DeltaSeconds);
	UpdateKey();
	UpdateMovingParts(DeltaSeconds);
	UpdateObjects(DeltaSeconds);
	UpdateBlackout();
	Map->Refresh(*this, DeltaSeconds);
}
