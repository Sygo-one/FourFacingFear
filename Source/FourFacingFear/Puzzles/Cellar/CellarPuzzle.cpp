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

namespace FourFacingFearCellar
{
	/** What happens when an object is used, on top of its sound and its line */
	enum class EObjectEffect : uint8
	{
		None,

		/** The creature comes to see */
		Noise,
		Spin,
		Launch,
		Teleport,

		/** The creature cannot help it */
		Dance
	};

	/** SM_Cellar followed by the first name. The second one is on the map */
	struct FLandmark
	{
		const TCHAR* Mesh;
		const TCHAR* Name;
		const TCHAR* Prompt;
		const TCHAR* Sound;
		EObjectEffect Effect;
		const TCHAR* Lines[2];
	};
	const FLandmark Landmarks[] = {
		{ TEXT("Clock"), TEXT("CLOCK"), TEXT("Ask what time it is"), TEXT("S_Cuckoo"), EObjectEffect::Noise, { TEXT("CLOCK: Midnight. It is always midnight."), TEXT("CLOCK: Time to run.") } },
		{ TEXT("Piano"), TEXT("PIANO"), TEXT("Play something"), TEXT("S_BadPiano"), EObjectEffect::Noise, { TEXT("A masterpiece. Sadly, IT heard it."), TEXT("IT hates jazz. IT is coming.") } },
		{ TEXT("Bathtub"), TEXT("BATHTUB"), TEXT("Look for the plug"), TEXT("S_Duck"), EObjectEffect::None, { TEXT("A rubber duck. It judges you."), TEXT("The duck was here before the house.") } },
		{ TEXT("Wheelchair"), TEXT("WHEELCHAIR"), TEXT("Spin it"), TEXT("S_SlideUp"), EObjectEffect::Spin, { TEXT("WHEEEEE!"), TEXT("World record!") } },
		{ TEXT("Crib"), TEXT("CRIB"), TEXT("Rock the crib"), TEXT("S_BabyCry"), EObjectEffect::Noise, { TEXT("BABY: One more hour, please."), TEXT("BABY: You woke me up. I am telling IT.") } },
		{ TEXT("Mirror"), TEXT("MIRROR"), TEXT("Look at yourself"), TEXT("S_LaughTrack"), EObjectEffect::None, { TEXT("MIRROR: Are you really going out like that?"), TEXT("MIRROR: I have seen worse. Once.") } },
		{ TEXT("Coffin"), TEXT("COFFIN"), TEXT("Knock"), TEXT("S_Knock"), EObjectEffect::None, { TEXT("COFFIN: OCCUPIED!"), TEXT("COFFIN: Two minutes, I am getting dressed.") } },
		{ TEXT("Barrels"), TEXT("BARRELS"), TEXT("Taste it"), TEXT("S_Burp"), EObjectEffect::None, { TEXT("Vintage 1742. Notes of foot."), TEXT("This was not wine.") } },
		{ TEXT("Washer"), TEXT("WASHER"), TEXT("Start it"), TEXT("S_Boing"), EObjectEffect::Noise, { TEXT("It ate your left sock. IT heard that."), TEXT("Spin cycle! Very loud spin cycle!") } },
		{ TEXT("Wardrobe"), TEXT("WARDROBE"), TEXT("Hide inside"), TEXT("S_Pop"), EObjectEffect::Teleport, { TEXT("Wait. This is not the same room."), TEXT("You came out of somewhere else.") } },
		{ TEXT("Cage"), TEXT("CAGE"), TEXT("Say hello"), TEXT("S_Cluck"), EObjectEffect::None, { TEXT("CHICKEN: What are YOU looking at?"), TEXT("CHICKEN: I am not locked in. You are.") } },
		{ TEXT("Fridge"), TEXT("FRIDGE"), TEXT("Have a snack"), TEXT("S_Burp"), EObjectEffect::None, { TEXT("The cheese says hello."), TEXT("That yogurt expired before you were born.") } },
		{ TEXT("Gramophone"), TEXT("GRAMOPHONE"), TEXT("Play the record"), TEXT("S_Pop"), EObjectEffect::Dance, { TEXT("IT LOVES THIS SONG!"), TEXT("PARTY TIME!") } },
		{ TEXT("Boiler"), TEXT("BOILER"), TEXT("Kick it"), TEXT("S_Steam"), EObjectEffect::Noise, { TEXT("BOILER: TOOOT! Everybody heard that."), TEXT("It kicks back. Loudly.") } },
		{ TEXT("Candles"), TEXT("CANDLES"), TEXT("Blow"), TEXT("S_Raspberry"), EObjectEffect::None, { TEXT("That was not a blow."), TEXT("Happy birthday! Nobody knows whose.") } },
		{ TEXT("Dummy"), TEXT("DUMMY"), TEXT("Shake its hand"), TEXT("S_Honk"), EObjectEffect::None, { TEXT("DUMMY: Finally, someone with manners."), TEXT("DUMMY: Your hand is wet.") } },
		{ TEXT("TV"), TEXT("TV"), TEXT("Change the channel"), TEXT("S_LaughTrack"), EObjectEffect::None, { TEXT("TV: And our big winner is... not you!"), TEXT("TV: Next: a documentary about your death.") } },
		{ TEXT("Well"), TEXT("WELL"), TEXT("Shout in the well"), TEXT("S_SlideDown"), EObjectEffect::None, { TEXT("WELL: ...no."), TEXT("WELL: Stop shouting, I live here.") } },
		{ TEXT("Bed"), TEXT("BED"), TEXT("Jump on it"), TEXT("S_Boing"), EObjectEffect::Launch, { TEXT("BOING!"), TEXT("Mind the ceiling!") } },
	};

	/** How long an object shakes, and time before it can be used again, in seconds */
	constexpr float ShakeDuration = 1.1f;
	constexpr float ObjectCooldown = 4.0f;

	/** The creature dances for the first duration, and the gramophones stay silent for the second one */
	constexpr float DanceDuration = 10.0f;
	constexpr double DanceCooldown = 45.0;

	constexpr int32 NumLandmarks = UE_ARRAY_COUNT(Landmarks);

	constexpr int32 NumLoops = 10;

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
	Grid.Dig(Random, GetEntrance(), FourFacingFearCellar::NumLoops);

	// Always two ways to go back to the entrance
	for (const FIntPoint& Step : FMazeGrid::Steps)
	{
		if (Grid.IsInside(GetEntrance() + Step) && !Grid.IsPassage(GetEntrance(), Step))
		{
			Grid.AddPassage(GetEntrance(), Step);
			break;
		}
	}

	// Every object is used once before any of them comes back: two rooms can look alike, but never three
	TArray<int32> Objects;
	while (Objects.Num() < Grid.GetNumCells())
	{
		TArray<int32> Shuffled;
		for (int32 Index = 0; Index < FourFacingFearCellar::NumLandmarks; ++Index)
		{
			Shuffled.Insert(Index, Random.RandHelper(Index + 1));
		}
		Objects.Append(Shuffled);
	}
	Objects.SetNum(Grid.GetNumCells() - 1);
	for (int32 Index = Objects.Num() - 1; Index > 0; --Index)
	{
		Objects.Swap(Index, Random.RandHelper(Index + 1));
	}
	for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
	{
		const bool bEntrance = Grid.GetCell(Index) == GetEntrance();
		Landmarks.Add(bEntrance ? INDEX_NONE : Objects.Pop());
		Corners.Add(Random.RandHelper(4));
	}

	PickLeverCells(Random);
	BuildRooms();
	BuildMaze();
	BuildLevers();
	Map->Build(*this);

	OnRep_PulledLevers(PulledLevers);
}

void ACellarPuzzle::PickLeverCells(const FRandomStream& Random)
{
	// Far from the entrance and from each other, but not always the farthest ones
	TArray<TArray<int32>> Distances;
	Distances.Add(Grid.GetDistances(GetEntrance()));

	while (LeverCells.Num() < NumLevers)
	{
		int32 Best = 0;
		double BestScore = -1.0;
		for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
		{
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
	return Grid.IsInside(OutCell);
}

FString ACellarPuzzle::GetLandmark(const FIntPoint& Cell) const
{
	const int32 Landmark = Landmarks.IsValidIndex(Grid.GetIndex(Cell)) ? Landmarks[Grid.GetIndex(Cell)] : INDEX_NONE;
	return Landmark == INDEX_NONE ? FString() : FString(FourFacingFearCellar::Landmarks[Landmark].Name);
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
	UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this);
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
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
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
	AddSign(TEXT("EXPLORERS: PULL THE 3 LEVERS"), FVector(-13.0, 0.0, 247.0), 180.0, 15.0f, Paint);
	AddSign(TEXT("WAY OUT"), FVector(-2.0 * CellSize + 13.0, 0.0, 247.0), 0.0, 15.0f, Paint);
}

void ACellarPuzzle::BuildMaze()
{
	UInstancedStaticMeshComponent* Floors = AddInstances(TEXT("Floor"));
	UInstancedStaticMeshComponent* Ceilings = AddInstances(TEXT("Ceiling"));
	UInstancedStaticMeshComponent* Walls = AddInstances(TEXT("Wall"));
	UInstancedStaticMeshComponent* Arches = AddInstances(TEXT("Arch"));
	UInstancedStaticMeshComponent* Posts = AddInstances(TEXT("Post"));

	const double Half = CellSize * 0.5;
	for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
	{
		const FIntPoint Cell = Grid.GetCell(Index);
		const FVector Center = GetCellCenter(Cell);
		Floors->AddInstance(FTransform(Center));
		Ceilings->AddInstance(FTransform(Center));

		for (const FIntPoint& Step : FMazeGrid::Steps)
		{
			// Two rooms share a wall: only the first one places it
			const bool bBackwards = Step.X < 0 || Step.Y < 0;
			if (bBackwards && Grid.IsInside(Cell + Step))
			{
				continue;
			}

			const bool bCorridor = Cell == GetEntrance() && Step.X < 0;
			const FTransform WallTransform(FRotator(0.0, Step.X != 0 ? 90.0 : 0.0, 0.0), Center + FVector(Step.X, Step.Y, 0.0) * Half);
			(bCorridor || Grid.IsPassage(Cell, Step) ? Arches : Walls)->AddInstance(WallTransform);
		}

		ObjectMeshes.Add(nullptr);
		ObjectAges.Add(100.0f);
		if (Landmarks[Index] != INDEX_NONE)
		{
			// Against the wall, turned towards the middle of the room
			const FVector Side = FourFacingFearCellar::GetCornerSide(Corners[Index]);
			ObjectMeshes[Index] = AddMesh(FourFacingFearCellar::Landmarks[Landmarks[Index]].Mesh, Center + Side * FVector(168.0, 160.0, 0.0), Side.X > 0.0 ? 180.0 : 0.0);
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
}

void ACellarPuzzle::BuildLevers()
{
	for (const FIntPoint& Cell : LeverCells)
	{
		// In the corner that is opposite to the object of the room
		const FVector Side = -FourFacingFearCellar::GetCornerSide(Corners[Grid.GetIndex(Cell)]);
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

	for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
	{
		if (Landmarks[Index] != INDEX_NONE)
		{
			const FVector Location = ObjectMeshes[Index]->GetRelativeLocation() + FVector(0.0, 0.0, 85.0);
			AInteractiveSpot* Spot = AInteractiveSpot::SpawnOn(this, Location, FVector(110.0, 135.0, 170.0), FourFacingFearCellar::Landmarks[Landmarks[Index]].Prompt);
			Spot->OnUsed.AddUObject(this, &ACellarPuzzle::HandleObjectUsed);
			ObjectSpots.Add(Index, Spot);
		}
	}

	for (int32 Gate = 0; Gate < Grid.GetNumGates(); ++Gate)
	{
		FIntPoint Cell;
		FIntPoint Step;
		Grid.GetGateSides(Gate, Cell, Step);
		if (Grid.IsPassage(Cell, Step))
		{
			// The bar on the map is horizontal between two rooms that follow each other along the X axis
			const FVector Location = Map->GetRelativeTransform().TransformPosition(Map->GetGateLocation(*this, Gate));
			const FVector SpotSize = Step.X != 0 ? FVector(28.0, 10.0, 13.0) : FVector(13.0, 10.0, 28.0);
			AInteractiveSpot* Spot = AInteractiveSpot::SpawnOn(this, Location, SpotSize, FString());
			Spot->OnUsed.AddUObject(this, &ACellarPuzzle::HandleGateUsed);
			GateSpots.Add(Gate, Spot);
		}
	}
	RefreshGatePrompts();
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
		if (Contains(Player->GetActorLocation()) && FindCell(Location, Cell) && Cell != GetEntrance())
		{
			Explorers.Add(Player);
		}
	}
	return Explorers;
}

void ACellarPuzzle::CatchPlayer(AFourFacingFearCharacter* Player)
{
	if (AHouseAmbience* Ambience = AHouseAmbience::Get(GetWorld()))
	{
		Ambience->Catch(Player);
	}
}

bool ACellarPuzzle::CanCreaturePass(const FIntPoint& Cell, const FIntPoint& Step) const
{
	return Grid.IsPassage(Cell, Step) && Cell != GetEntrance() && Cell + Step != GetEntrance();
}

bool ACellarPuzzle::IsGateClosed(const FIntPoint& Cell, const FIntPoint& Step) const
{
	return ClosedGates.Contains(Grid.GetGate(Cell, Step));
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

	if (GetNumPulled() == NumLevers)
	{
		Solve();
		ShowMessage(TEXT("THE WAY OUT IS OPEN. RUN TO THE MAP ROOM!"), FLinearColor(0.35f, 1.0f, 0.4f));
	}
	else
	{
		ShowMessage(FString::Printf(TEXT("LEVER %d / %d. IT HEARD THAT."), GetNumPulled(), NumLevers), FLinearColor(1.0f, 0.8f, 0.45f));
	}

	if (Creature)
	{
		Creature->HearNoise(LeverCells[Index]);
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

void ACellarPuzzle::HandleObjectUsed(AInteractiveSpot* Spot, APawn* Player)
{
	using namespace FourFacingFearCellar;

	const TObjectPtr<AInteractiveSpot> SpotPtr = Spot;
	const int32* IndexPtr = ObjectSpots.FindKey(SpotPtr);
	AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(Player);
	if (!IndexPtr || !Character || ObjectAges[*IndexPtr] < ObjectCooldown)
	{
		return;
	}

	const FIntPoint Cell = Grid.GetCell(*IndexPtr);
	const EObjectEffect Effect = FourFacingFearCellar::Landmarks[Landmarks[*IndexPtr]].Effect;
	if (Effect == EObjectEffect::Dance)
	{
		const double Time = GetWorld()->GetTimeSeconds();
		if (Time < NextDanceTime)
		{
			if (AFourFacingFearPlayerController* PlayerController = Character->GetController<AFourFacingFearPlayerController>())
			{
				PlayerController->ClientShowMessage(TEXT("THE RECORD NEEDS SOME REST."), FLinearColor(1.0f, 0.8f, 0.45f));
			}
			return;
		}
		NextDanceTime = Time + DanceCooldown;
	}

	MulticastUseObject(*IndexPtr, FMath::RandBool(), Player);

	switch (Effect)
	{
	case EObjectEffect::Noise:
		if (Creature)
		{
			Creature->HearNoise(Cell);
		}
		break;
	case EObjectEffect::Teleport:
		Teleport(Character, Cell);
		break;
	case EObjectEffect::Dance:
		if (Creature && Creature->Dance(DanceDuration))
		{
			ShowMessage(TEXT("IT IS DANCING! GO, GO, GO!"), FLinearColor(1.0f, 0.5f, 0.9f));
		}
		break;
	default:
		break;
	}
}

void ACellarPuzzle::Teleport(AFourFacingFearCharacter* Player, const FIntPoint& From) const
{
	// The other wardrobe if there is one, or anywhere
	TArray<int32> Choices;
	for (int32 Index = 0; Index < Landmarks.Num(); ++Index)
	{
		if (Grid.GetCell(Index) != From && Landmarks[Index] == Landmarks[Grid.GetIndex(From)])
		{
			Choices.Add(Index);
		}
	}
	while (Choices.IsEmpty())
	{
		const int32 Index = FMath::RandHelper(Grid.GetNumCells());
		if (Grid.GetCell(Index) != From && Grid.GetCell(Index) != GetEntrance())
		{
			Choices.Add(Index);
		}
	}

	const FVector Destination = GetCellCenter(Grid.GetCell(Choices[0])) + FVector(0.0, 0.0, 100.0);
	Player->TeleportTo(GetActorTransform().TransformPosition(Destination), Player->GetActorRotation(), false, true);
}

void ACellarPuzzle::MulticastUseObject_Implementation(int32 CellIndex, bool bSecondLine, APawn* Player)
{
	if (!bBuilt || !ObjectMeshes.IsValidIndex(CellIndex) || !ObjectMeshes[CellIndex])
	{
		return;
	}

	ObjectAges[CellIndex] = 0.0f;
	const FourFacingFearCellar::FLandmark& Object = FourFacingFearCellar::Landmarks[Landmarks[CellIndex]];
	const FVector Location = ObjectMeshes[CellIndex]->GetComponentLocation() + FVector(0.0, 0.0, 90.0);
	AHouseAmbience::PlayWorldSound(this, Object.Sound, Location);
	if (Object.Effect == FourFacingFearCellar::EObjectEffect::Dance)
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Party"), Location);
	}

	ACharacter* Character = Cast<ACharacter>(Player);
	if (Character && Object.Effect == FourFacingFearCellar::EObjectEffect::Launch && (HasAuthority() || Character->IsLocallyControlled()))
	{
		Character->LaunchCharacter(FVector(0.0, 0.0, 620.0), false, true);
	}

	// Everyone in the room reads the line
	AFourFacingFearPlayerController* PlayerController = Cast<AFourFacingFearPlayerController>(GetWorld()->GetFirstPlayerController());
	const APawn* LocalPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (LocalPawn && (LocalPawn == Player || FVector::Dist(LocalPawn->GetActorLocation(), Location) < 450.0))
	{
		PlayerController->ShowSubtitle(Object.Lines[bSecondLine ? 1 : 0]);
	}
}

void ACellarPuzzle::UpdateObjects(float DeltaSeconds)
{
	using namespace FourFacingFearCellar;

	for (int32 Index = 0; Index < ObjectMeshes.Num(); ++Index)
	{
		ObjectAges[Index] += DeltaSeconds;
		if (!ObjectMeshes[Index] || ObjectAges[Index] > ShakeDuration + 0.2f)
		{
			continue;
		}

		// Squashed and stretched like in a cartoon
		const float Strength = FMath::Max(0.0f, 1.0f - ObjectAges[Index] / ShakeDuration);
		const float Wave = FMath::Sin(ObjectAges[Index] * 26.0f) * Strength;
		const double BaseYaw = GetCornerSide(Corners[Index]).X > 0.0 ? 180.0 : 0.0;
		const bool bSpin = FourFacingFearCellar::Landmarks[Landmarks[Index]].Effect == EObjectEffect::Spin;
		const double SpinYaw = bSpin ? 1080.0 * (1.0 - FMath::Square(Strength)) : 0.0;
		ObjectMeshes[Index]->SetRelativeRotation(FRotator(3.0 * Wave, BaseYaw + SpinYaw, 5.0 * Wave));
		ObjectMeshes[Index]->SetRelativeScale3D(FVector(1.0 - 0.07 * Wave, 1.0 - 0.07 * Wave, 1.0 + 0.14 * Wave));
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

	if (BrokenGates.Contains(*GatePtr))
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
		if (BrokenGates.Contains(Pair.Key))
		{
			Pair.Value->SetPrompt(TEXT("Broken. It needs some time"));
		}
		else
		{
			Pair.Value->SetPrompt(ClosedGates.Contains(Pair.Key) ? TEXT("Open this gate") : TEXT("Close this gate"));
		}
	}
}

FTransform ACellarPuzzle::GetGateTransform(int32 Gate) const
{
	FIntPoint Cell;
	FIntPoint Step;
	Grid.GetGateSides(Gate, Cell, Step);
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
	}
	UpdateMovingParts(DeltaSeconds);
	UpdateObjects(DeltaSeconds);
	Map->Refresh(*this, DeltaSeconds);
}
