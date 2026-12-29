// Four Facing Fear

#include "CellarCreature.h"
#include "CellarPuzzle.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "FourFacingFearCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Horror/HouseAmbience.h"
#include "Net/UnrealNetwork.h"

namespace FourFacingFearCreature
{
	/** Speeds, compared to the one of the players */
	constexpr float WanderSpeed = 0.28f;
	constexpr float WanderSpeedPerLever = 0.05f;
	constexpr float ChaseSpeed = 0.62f;
	constexpr float ChaseSpeedPerLever = 0.06f;
	constexpr float DefaultPlayerSpeed = 600.0f;

	/** Rooms between the creature and a player when a chase starts, and when it can end */
	constexpr int32 SightDistance = 1;
	constexpr int32 LostDistance = 2;
	constexpr float LostDuration = 3.0f;

	constexpr double CatchDistance = 85.0;

	/** Time before it shows up for the first time, and after each player it takes */
	constexpr float FirstRest = 15.0f;
	constexpr float CatchRest = 10.0f;

	constexpr double StepLength = 105.0;
}

ACellarCreature::ACellarCreature()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(20.0f);

	FigureRoot = CreateDefaultSubobject<USceneComponent>(TEXT("FigureRoot"));
	SetRootComponent(FigureRoot);

	Figure = CreateDefaultSubobject<USceneComponent>(TEXT("Figure"));
	Figure->SetupAttachment(FigureRoot);

	Neck = CreateDefaultSubobject<USceneComponent>(TEXT("Neck"));
	Neck->SetupAttachment(Figure);
	Neck->SetRelativeLocation(FVector(0.0, 0.0, 158.0));

	// Same parts as the apparition
	Body = AddPart(TEXT("Body"), Figure, FVector::ZeroVector);
	Head = AddPart(TEXT("Head"), Neck, FVector(7.0, 0.0, 28.0));
	LeftArm = AddPart(TEXT("LeftArm"), Figure, FVector(-4.0, -20.5, 149.0));
	RightArm = AddPart(TEXT("RightArm"), Figure, FVector(-4.0, 20.5, 149.0));
	RightArm->SetRelativeScale3D(FVector(1.0, -1.0, 1.0));

	// Barely enough to guess its face in the dark
	FaceLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FaceLight"));
	FaceLight->SetupAttachment(Figure);
	FaceLight->SetRelativeLocation(FVector(42.0, 0.0, 160.0));
	FaceLight->IntensityUnits = ELightUnits::Candelas;
	FaceLight->SetIntensity(0.12f);
	FaceLight->SetLightColor(FLinearColor(1.0f, 0.25f, 0.15f));
	FaceLight->SetAttenuationRadius(160.0f);
	FaceLight->SetCastShadows(false);
}

UStaticMeshComponent* ACellarCreature::AddPart(FName PartName, USceneComponent* Parent, const FVector& Location)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
	Part->SetupAttachment(Parent);
	Part->SetRelativeLocation(Location);
	Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	return Part;
}

void ACellarCreature::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ACellarCreature, NetLocation);
	DOREPLIFETIME(ACellarCreature, NetYaw);
	DOREPLIFETIME(ACellarCreature, bChasing);
}

void ACellarCreature::SetCellar(ACellarPuzzle* NewCellar)
{
	Cellar = NewCellar;
}

void ACellarCreature::BeginPlay()
{
	Super::BeginPlay();

	Body->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Monster/SM_MonsterBody.SM_MonsterBody")));
	Head->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Monster/SM_MonsterHead.SM_MonsterHead")));
	for (UStaticMeshComponent* Arm : { LeftArm.Get(), RightArm.Get() })
	{
		Arm->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Monster/SM_MonsterArm.SM_MonsterArm")));
	}

	if (HasAuthority())
	{
		Rest(FourFacingFearCreature::FirstRest);
	}
}

FVector ACellarCreature::GetLocalLocation(const AActor* Actor) const
{
	FVector Location = Cellar->GetActorTransform().InverseTransformPosition(Actor->GetActorLocation());
	Location.Z = 0.0;
	return Location;
}

bool ACellarCreature::FindCellOf(const AActor* Actor, FIntPoint& OutCell) const
{
	return Cellar->FindCell(GetLocalLocation(Actor), OutCell);
}

void ACellarCreature::Rest(float Duration)
{
	RestTime = Duration;
	Target = nullptr;
	bChasing = false;
	SetActorHiddenInGame(true);
}

void ACellarCreature::ComeBack()
{
	const FMazeGrid& Grid = Cellar->GetGrid();

	// As far as possible from every player, and from the way in
	TArray<TArray<int32>> Distances;
	Distances.Add(Grid.GetDistances(ACellarPuzzle::GetEntrance()));
	for (const AFourFacingFearCharacter* Player : Cellar->GetExplorers())
	{
		FIntPoint PlayerCell;
		if (FindCellOf(Player, PlayerCell))
		{
			Distances.Add(Grid.GetDistances(PlayerCell));
		}
	}

	int32 Best = 0;
	int32 BestDistance = -1;
	for (int32 Index = 0; Index < Grid.GetNumCells(); ++Index)
	{
		int32 Closest = MAX_int32;
		for (const TArray<int32>& DistancesFrom : Distances)
		{
			Closest = FMath::Min(Closest, DistancesFrom[Index]);
		}
		if (Closest > BestDistance)
		{
			BestDistance = Closest;
			Best = Index;
		}
	}

	Goal = Grid.GetCell(Best);
	LocalLocation = ACellarPuzzle::GetCellCenter(Goal);
	PauseTime = 1.0f;
	NetLocation = Cellar->GetActorTransform().TransformPosition(LocalLocation);
	SetActorLocation(NetLocation);
	SetActorHiddenInGame(false);
	ForceNetUpdate();
}

void ACellarCreature::HearNoise(const FIntPoint& Cell)
{
	Goal = Cell;
	PauseTime = 0.0f;
}

void ACellarCreature::UpdateBrain(float DeltaSeconds)
{
	using namespace FourFacingFearCreature;

	if (!Cellar)
	{
		return;
	}
	if (RestTime > 0.0f)
	{
		RestTime -= DeltaSeconds;
		if (RestTime <= 0.0f)
		{
			ComeBack();
		}
		return;
	}

	FIntPoint Cell;
	if (!Cellar->FindCell(LocalLocation, Cell))
	{
		ComeBack();
		return;
	}

	const TArray<AFourFacingFearCharacter*> Explorers = Cellar->GetExplorers();
	const TArray<int32> Distances = Cellar->GetGrid().GetDistances(Cell, [this](const FIntPoint& From, const FIntPoint& Step) { return Cellar->CanCreaturePass(From, Step); });
	UpdateTarget(DeltaSeconds, Cell, Distances, Explorers);

	// Gets faster with each lever
	const int32 NumPulled = Cellar->GetNumPulled();
	const AFourFacingFearCharacter* Player = Target.Get();
	const float PlayerSpeed = Player ? Player->GetCharacterMovement()->MaxWalkSpeed : DefaultPlayerSpeed;

	FIntPoint TargetCell;
	if (Player && FindCellOf(Player, TargetCell) && Distances[Cellar->GetGrid().GetIndex(TargetCell)] >= 0)
	{
		const FVector Destination = TargetCell == Cell ? GetLocalLocation(Player) : GetWaypoint(Cell, TargetCell);
		MoveTowards(Destination, PlayerSpeed * (ChaseSpeed + ChaseSpeedPerLever * NumPulled), DeltaSeconds);
	}
	else
	{
		if (Distances[Cellar->GetGrid().GetIndex(Goal)] < 0)
		{
			PickGoal(Explorers);
		}

		const FVector Center = ACellarPuzzle::GetCellCenter(Cell);
		if (Cell != Goal || FVector::Dist2D(LocalLocation, Center) > 20.0)
		{
			const bool bReachable = Distances[Cellar->GetGrid().GetIndex(Goal)] >= 0;
			MoveTowards(Cell == Goal || !bReachable ? Center : GetWaypoint(Cell, Goal), DefaultPlayerSpeed * (WanderSpeed + WanderSpeedPerLever * NumPulled), DeltaSeconds);
			PauseTime = FMath::FRandRange(1.0f, 2.5f);
		}
		else
		{
			// Listens for a moment
			PauseTime -= DeltaSeconds;
			if (PauseTime <= 0.0f)
			{
				PickGoal(Explorers);
			}
		}
	}

	if (!TryCatch(Cell, Explorers))
	{
		NetLocation = Cellar->GetActorTransform().TransformPosition(LocalLocation);
	}
}

void ACellarCreature::UpdateTarget(float DeltaSeconds, const FIntPoint& Cell, const TArray<int32>& Distances, const TArray<AFourFacingFearCharacter*>& Explorers)
{
	using namespace FourFacingFearCreature;

	const auto GetDistanceTo = [&](const AFourFacingFearCharacter* Player)
	{
		FIntPoint PlayerCell;
		const int32 Distance = FindCellOf(Player, PlayerCell) ? Distances[Cellar->GetGrid().GetIndex(PlayerCell)] : -1;
		return Distance < 0 ? MAX_int32 : Distance;
	};

	if (Target.IsValid())
	{
		LostTime = GetDistanceTo(Target.Get()) > LostDistance ? LostTime + DeltaSeconds : 0.0f;
		if (!Explorers.Contains(Target.Get()) || LostTime >= LostDuration)
		{
			// Goes where it saw them last
			FIntPoint LastCell;
			if (FindCellOf(Target.Get(), LastCell))
			{
				Goal = LastCell;
			}
			Target = nullptr;
		}
	}

	if (!Target.IsValid())
	{
		// Once the way out is open, it knows where everybody is
		int32 BestDistance = Cellar->IsSolved() ? MAX_int32 - 1 : SightDistance;
		for (AFourFacingFearCharacter* Player : Explorers)
		{
			const int32 Distance = GetDistanceTo(Player);
			if (Distance <= BestDistance)
			{
				BestDistance = Distance;
				Target = Player;
				LostTime = 0.0f;
			}
		}
	}

	if (bChasing != Target.IsValid())
	{
		bChasing = Target.IsValid();
		OnRep_Chasing();
		ForceNetUpdate();
	}
}

void ACellarCreature::PickGoal(const TArray<AFourFacingFearCharacter*>& Explorers)
{
	const FMazeGrid& Grid = Cellar->GetGrid();

	// Often comes close to the players, or they could wait for a long time
	FIntPoint PlayerCell;
	if (!Explorers.IsEmpty() && FMath::FRand() < 0.6f && FindCellOf(Explorers[FMath::RandHelper(Explorers.Num())], PlayerCell))
	{
		Goal = PlayerCell;
	}
	else
	{
		do
		{
			Goal = Grid.GetCell(FMath::RandHelper(Grid.GetNumCells()));
		}
		while (Goal == ACellarPuzzle::GetEntrance());
	}
	PauseTime = 1.0f;
}

FVector ACellarCreature::GetWaypoint(const FIntPoint& Cell, const FIntPoint& Destination) const
{
	const FMazeGrid& Grid = Cellar->GetGrid();
	const TArray<int32> Distances = Grid.GetDistances(Destination, [this](const FIntPoint& From, const FIntPoint& Step) { return Cellar->CanCreaturePass(From, Step); });

	const FVector Center = ACellarPuzzle::GetCellCenter(Cell);
	int32 BestDistance = MAX_int32;
	FVector Direction = FVector::ZeroVector;
	for (const FIntPoint& Step : FMazeGrid::Steps)
	{
		if (Cellar->CanCreaturePass(Cell, Step))
		{
			const int32 Distance = Distances[Grid.GetIndex(Cell + Step)];
			if (Distance >= 0 && Distance < BestDistance)
			{
				BestDistance = Distance;
				Direction = FVector(Step.X, Step.Y, 0.0);
			}
		}
	}

	// In front of the passage first, so that it does not go through the wall
	const FVector Offset = LocalLocation - Center;
	const double Sideways = (Offset - Direction * (Offset | Direction)).Size2D();
	return Center + Direction * (Sideways > 40.0 ? 150.0 : ACellarPuzzle::CellSize * 0.5 + 40.0);
}

void ACellarCreature::MoveTowards(const FVector& Destination, float Speed, float DeltaSeconds)
{
	const FVector Direction = (Destination - LocalLocation).GetSafeNormal2D();
	LocalLocation = FMath::VInterpConstantTo(LocalLocation, Destination, DeltaSeconds, Speed);

	if (!Direction.IsNearlyZero())
	{
		const double Yaw = Cellar->GetActorTransform().TransformVectorNoScale(Direction).Rotation().Yaw;
		NetYaw = static_cast<float>(Yaw);
	}
}

bool ACellarCreature::TryCatch(const FIntPoint& Cell, const TArray<AFourFacingFearCharacter*>& Explorers)
{
	for (AFourFacingFearCharacter* Player : Explorers)
	{
		FIntPoint PlayerCell;
		if (!FindCellOf(Player, PlayerCell) || FVector::Dist2D(LocalLocation, GetLocalLocation(Player)) > FourFacingFearCreature::CatchDistance)
		{
			continue;
		}

		// Never through a wall or a gate
		const FIntPoint Step = PlayerCell - Cell;
		if (PlayerCell == Cell || (FMath::Abs(Step.X) + FMath::Abs(Step.Y) == 1 && Cellar->CanCreaturePass(Cell, Step)))
		{
			Rest(FourFacingFearCreature::CatchRest);
			ForceNetUpdate();
			Cellar->CatchPlayer(Player);
			return true;
		}
	}
	return false;
}

void ACellarCreature::OnRep_Chasing()
{
	if (bChasing && HasActorBegunPlay())
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_CreatureChase"), GetActorLocation() + FVector(0.0, 0.0, 160.0));
		TimeToNextGrowl = 4.0f;
	}
}

void ACellarCreature::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority())
	{
		UpdateBrain(DeltaSeconds);
	}
	if (IsHidden())
	{
		return;
	}

	// Too far to walk: it has just come back
	const FVector OldLocation = GetActorLocation();
	const bool bSnap = HasAuthority() || FVector::Dist(OldLocation, NetLocation) > 400.0;
	const FVector NewLocation = bSnap ? FVector(NetLocation) : FMath::VInterpTo(OldLocation, FVector(NetLocation), DeltaSeconds, 10.0f);
	const FRotator NewRotation = FMath::RInterpTo(GetActorRotation(), FRotator(0.0, NetYaw, 0.0), DeltaSeconds, 6.0f);
	SetActorLocationAndRotation(NewLocation, NewRotation);

	const double Movement = FVector::Dist(OldLocation, NewLocation);
	UpdateSounds(DeltaSeconds, Movement < 100.0 ? Movement : 0.0);
	UpdatePose(DeltaSeconds);
}

void ACellarCreature::UpdateSounds(float DeltaSeconds, double Movement)
{
	WalkedDistance += Movement;
	if (WalkedDistance >= FourFacingFearCreature::StepLength)
	{
		WalkedDistance = 0.0;
		AHouseAmbience::PlayWorldSound(this, AHouseAmbience::LoadSound(TEXT("S_CreatureStep")), GetActorLocation(), bChasing ? 1.0f : 0.75f, FMath::FRandRange(0.9f, 1.1f));
	}

	TimeToNextGrowl -= DeltaSeconds;
	if (TimeToNextGrowl <= 0.0f)
	{
		TimeToNextGrowl = FMath::FRandRange(8.0f, 16.0f);
		AHouseAmbience::PlayWorldSound(this, AHouseAmbience::LoadSound(TEXT("S_CreatureGrowl")), GetActorLocation() + FVector(0.0, 0.0, 160.0), 0.7f, FMath::FRandRange(0.85f, 1.05f));
	}
}

void ACellarCreature::UpdatePose(float DeltaSeconds)
{
	ChaseWeight = FMath::FInterpTo(ChaseWeight, bChasing ? 1.0f : 0.0f, DeltaSeconds, 5.0f);

	// Changes a few times per second, not at every frame
	TimeToNextJerk -= DeltaSeconds;
	if (TimeToNextJerk <= 0.0f)
	{
		TimeToNextJerk = FMath::FRandRange(0.06f, 0.6f - 0.5f * ChaseWeight);
		const float Strength = 0.6f + 0.6f * ChaseWeight;
		HeadJerk = FRotator(FMath::FRandRange(-8.0f, 8.0f), FMath::FRandRange(-16.0f, 16.0f), FMath::FRandRange(-20.0f, 20.0f)) * Strength;
		ArmJerk = FMath::FRandRange(-6.0f, 6.0f) * Strength;
	}

	// Limps: one side goes down at each step
	const float Stride = static_cast<float>(WalkedDistance / FourFacingFearCreature::StepLength) * UE_PI;
	Figure->SetRelativeLocation(FVector(0.0, 0.0, -5.0f * FMath::Sin(Stride)));
	Figure->SetRelativeRotation(FMath::RInterpTo(Figure->GetRelativeRotation(), FRotator(-4.0f - 14.0f * ChaseWeight, 0.0f, 5.0f * FMath::Sin(Stride)), DeltaSeconds, 12.0f));
	Neck->SetRelativeRotation(FMath::RInterpTo(Neck->GetRelativeRotation(), HeadJerk + FRotator(10.0f * ChaseWeight, 0.0f, 12.0f), DeltaSeconds, 22.0f));

	const float ArmPitch = FMath::Lerp(-72.0f, 12.0f, ChaseWeight) + ArmJerk;
	LeftArm->SetRelativeRotation(FMath::RInterpTo(LeftArm->GetRelativeRotation(), FRotator(ArmPitch + 8.0f * FMath::Sin(Stride), -4.0f, 0.0f), DeltaSeconds, 14.0f));
	RightArm->SetRelativeRotation(FMath::RInterpTo(RightArm->GetRelativeRotation(), FRotator(ArmPitch - 8.0f * FMath::Sin(Stride), 4.0f, 0.0f), DeltaSeconds, 14.0f));
}
