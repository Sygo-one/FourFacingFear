// Four Facing Fear

#include "CellarCreature.h"
#include "CellarPuzzle.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Den/DenActor.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "FourFacingFearCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Horror/HouseAmbience.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace FourFacingFearCreature
{
	/** Speeds, compared to the one of the players */
	constexpr float WanderSpeed = 0.28f;
	constexpr float WanderSpeedPerLever = 0.05f;
	constexpr float ChaseSpeed = 0.62f;
	constexpr float ChaseSpeedPerLever = 0.08f;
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

	/** Time spent chasing before it trips */
	constexpr float MinTimeToTrip = 4.0f;
	constexpr float MaxTimeToTrip = 13.0f;
	constexpr float TripDuration = 2.4f;

	/** Rooms that it accepts to cross rather than breaking a gate */
	constexpr int32 MaxDetour = 1;

	/** Between the middle of a room and the place where it breaks a gate */
	constexpr double GateDistance = 185.0;
	constexpr float BreakDuration = 4.2f;
	constexpr float BreakDurationPerLever = 0.5f;
	constexpr float FirstHit = 0.5f;

	/** Longest time to reach a noise, then time spent looking at what made it, in seconds */
	constexpr float DistractDuration = 16.0f;
	constexpr float LookDuration = 4.0f;
	constexpr float HitInterval = 0.9f;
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

	// Party hat, a bit on the side
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	HatParts.Add(AddPart(TEXT("HatCone"), Head, FVector(-2.0, 3.0, 23.0)));
	HatParts[0]->SetStaticMesh(ConeMesh.Object);
	HatParts[0]->SetRelativeScale3D(FVector(0.15, 0.15, 0.26));
	HatParts[0]->SetRelativeRotation(FRotator(8.0, 0.0, 14.0));
	HatParts.Add(AddPart(TEXT("HatPompom"), Head, FVector(-3.8, 6.1, 35.5)));
	HatParts[1]->SetStaticMesh(SphereMesh.Object);
	HatParts[1]->SetRelativeScale3D(FVector(0.055));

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
	DOREPLIFETIME(ACellarCreature, Act);
	DOREPLIFETIME(ACellarCreature, GateToBreak);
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

	HatParts[0]->SetMaterial(0, ADenActor::LoadMaterial(TEXT("ChipRed")));
	HatParts[1]->SetMaterial(0, ADenActor::LoadMaterial(TEXT("White")));

	if (HasAuthority())
	{
		TimeToTrip = FMath::FRandRange(FourFacingFearCreature::MinTimeToTrip, FourFacingFearCreature::MaxTimeToTrip);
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
	DistractTime = 0.0f;
	FleeTime = 0.0f;
	Target = nullptr;
	bChasing = false;
	SetAct(ECreatureAct::None, 0.0f);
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

bool ACellarCreature::Dance(float Duration)
{
	if (RestTime > 0.0f)
	{
		return false;
	}

	ForgetTarget();
	SetAct(ECreatureAct::Dance, Duration);
	return true;
}

bool ACellarCreature::Trip(float Duration)
{
	if (RestTime > 0.0f)
	{
		return false;
	}

	ForgetTarget();
	SetAct(ECreatureAct::Trip, Duration);
	return true;
}

bool ACellarCreature::Distract(const FIntPoint& Cell)
{
	if (RestTime > 0.0f || Act == ECreatureAct::Dance)
	{
		return false;
	}

	FIntPoint OwnCell;
	FIntPoint TargetCell;
	if (!GetCell(OwnCell) || !Target.IsValid() || !FindCellOf(Target.Get(), TargetCell) || TargetCell != OwnCell)
	{
		ForgetTarget();
	}
	Goal = Cell;
	PauseTime = FourFacingFearCreature::LookDuration;
	DistractTime = FourFacingFearCreature::DistractDuration;
	return true;
}

bool ACellarCreature::Flee(float Duration)
{
	FIntPoint Cell;
	if (!GetCell(Cell))
	{
		return false;
	}

	ForgetTarget();
	SetAct(ECreatureAct::None, 0.0f);
	FleeTime = Duration;
	DistractTime = 0.0f;

	// Never through a closed gate, it has no time for that
	const TArray<int32> Distances = Cellar->GetGrid().GetDistances(Cell, [this](const FIntPoint& From, const FIntPoint& Step) { return Cellar->CanCreaturePass(From, Step) && !Cellar->IsGateClosed(From, Step); });
	int32 Best = 0;
	for (int32 Index = 1; Index < Distances.Num(); ++Index)
	{
		Best = Distances[Index] > Distances[Best] ? Index : Best;
	}
	Goal = Cellar->GetGrid().GetCell(Best);
	return true;
}

bool ACellarCreature::IsWatching(const AFourFacingFearCharacter* Player) const
{
	FIntPoint Cell;
	FIntPoint PlayerCell;
	return Target.Get() == Player && GetCell(Cell) && FindCellOf(Player, PlayerCell)
		&& FMath::Abs(Cell.X - PlayerCell.X) + FMath::Abs(Cell.Y - PlayerCell.Y) <= 1;
}

bool ACellarCreature::GetCell(FIntPoint& OutCell) const
{
	return Cellar && RestTime <= 0.0f && Cellar->FindCell(LocalLocation, OutCell);
}

void ACellarCreature::ForgetTarget()
{
	Target = nullptr;
	if (bChasing)
	{
		bChasing = false;
		OnRep_Chasing();
		ForceNetUpdate();
	}
}

void ACellarCreature::SetAct(ECreatureAct NewAct, float Duration)
{
	ActTime = Duration;
	if (Act != NewAct)
	{
		Act = NewAct;
		OnRep_Act();
		ForceNetUpdate();
	}
}

void ACellarCreature::OnRep_Act()
{
	ActAge = 0.0f;
	NumHits = 0;
	if (Act == ECreatureAct::Trip && HasActorBegunPlay())
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_SlideDown"), GetActorLocation());
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Splat"), GetActorLocation());
	}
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

	if (FreezeTime > 0.0f)
	{
		FreezeTime -= DeltaSeconds;
		return;
	}

	// Harmless until it is done
	if (Act != ECreatureAct::None)
	{
		ActTime -= DeltaSeconds;

		// The guides may open the gate in front of it
		const bool bBreaking = Act == ECreatureAct::Break;
		const bool bStillClosed = bBreaking && Cellar->GetClosedGates().Contains(GateToBreak);
		if (ActTime > 0.0f && (!bBreaking || bStillClosed))
		{
			return;
		}
		if (bStillClosed)
		{
			Cellar->BreakGate(GateToBreak, BreakStep);
		}
		SetAct(ECreatureAct::None, 0.0f);
	}

	FIntPoint Cell;
	if (!Cellar->FindCell(LocalLocation, Cell))
	{
		ComeBack();
		return;
	}

	DistractTime = FMath::Max(0.0f, DistractTime - DeltaSeconds);
	FleeTime = FMath::Max(0.0f, FleeTime - DeltaSeconds);

	const TArray<AFourFacingFearCharacter*> Explorers = Cellar->GetExplorers();
	const TArray<int32> Distances = Cellar->GetGrid().GetDistances(Cell, [this](const FIntPoint& From, const FIntPoint& Step) { return Cellar->CanCreaturePass(From, Step); });
	UpdateTarget(DeltaSeconds, Cell, Distances, Explorers);

	if (bChasing)
	{
		TimeToTrip -= DeltaSeconds;
		if (TimeToTrip <= 0.0f)
		{
			TimeToTrip = FMath::FRandRange(MinTimeToTrip, MaxTimeToTrip);
			SetAct(ECreatureAct::Trip, TripDuration);
			return;
		}
	}

	// Gets faster with each lever
	const int32 NumPulled = Cellar->GetNumPulled();
	const AFourFacingFearCharacter* Player = Target.Get();
	const float PlayerSpeed = Player ? Player->GetCharacterMovement()->MaxWalkSpeed : DefaultPlayerSpeed;

	FIntPoint TargetCell;
	if (Player && FindCellOf(Player, TargetCell) && Distances[Cellar->GetGrid().GetIndex(TargetCell)] >= 0)
	{
		const float Speed = PlayerSpeed * (ChaseSpeed + ChaseSpeedPerLever * NumPulled);
		if (TargetCell == Cell)
		{
			MoveTowards(GetLocalLocation(Player), Speed, DeltaSeconds);
		}
		else
		{
			TravelTo(Cell, TargetCell, Speed, DeltaSeconds);
		}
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
			const bool bHurry = DistractTime > 0.0f || FleeTime > 0.0f;
			const float Speed = DefaultPlayerSpeed * (bHurry ? ChaseSpeed : WanderSpeed + WanderSpeedPerLever * NumPulled);
			if (Cell == Goal || !bReachable)
			{
				MoveTowards(Center, Speed, DeltaSeconds);
			}
			else
			{
				TravelTo(Cell, Goal, Speed, DeltaSeconds);
			}
			PauseTime = DistractTime > 0.0f ? LookDuration : FMath::FRandRange(1.0f, 2.5f);
		}
		else
		{
			// Listens for a moment
			DistractTime = FMath::Min(DistractTime, PauseTime);
			PauseTime -= DeltaSeconds;
			if (PauseTime <= 0.0f)
			{
				PickGoal(Explorers);
			}
		}
	}

	// Too scared to catch anyone while it runs away
	if (FleeTime > 0.0f || !TryCatch(Cell, Explorers))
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

	if (!Target.IsValid() && FleeTime <= 0.0f)
	{
		int32 BestDistance = DistractTime > 0.0f ? 0 : SightDistance;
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

void ACellarCreature::TravelTo(const FIntPoint& Cell, const FIntPoint& Destination, float Speed, float DeltaSeconds)
{
	using namespace FourFacingFearCreature;

	const FMazeGrid& Grid = Cellar->GetGrid();
	const TArray<int32> Direct = Grid.GetDistances(Destination, [this](const FIntPoint& From, const FIntPoint& Step) { return Cellar->CanCreaturePass(From, Step); });
	const TArray<int32> Around = Grid.GetDistances(Destination, [this](const FIntPoint& From, const FIntPoint& Step) { return Cellar->CanCreaturePass(From, Step) && !Cellar->IsGateClosed(From, Step); });

	const int32 Index = Grid.GetIndex(Cell);
	const bool bGoAround = Around[Index] >= 0 && Around[Index] <= Direct[Index] + MaxDetour;
	const TArray<int32>& Distances = bGoAround ? Around : Direct;

	int32 BestDistance = MAX_int32;
	FIntPoint BestStep = FIntPoint::ZeroValue;
	for (const FIntPoint& Step : FMazeGrid::Steps)
	{
		if (Cellar->CanCreaturePass(Cell, Step) && !(bGoAround && Cellar->IsGateClosed(Cell, Step)))
		{
			const int32 Distance = Distances[Grid.GetIndex(Cell + Step)];
			if (Distance >= 0 && Distance < BestDistance)
			{
				BestDistance = Distance;
				BestStep = Step;
			}
		}
	}

	// In front of the passage first, so that it does not go through the wall
	const FVector Center = ACellarPuzzle::GetCellCenter(Cell);
	const FVector Direction(BestStep.X, BestStep.Y, 0.0);
	const FVector Offset = LocalLocation - Center;
	const double Sideways = (Offset - Direction * (Offset | Direction)).Size2D();
	const bool bBlocked = Cellar->IsGateClosed(Cell, BestStep);
	const double Along = Sideways > 40.0 ? 150.0 : (bBlocked ? GateDistance : ACellarPuzzle::CellSize * 0.5 + 40.0);
	const FVector Waypoint = Center + Direction * Along;
	MoveTowards(Waypoint, Speed, DeltaSeconds);

	if (bBlocked && Sideways <= 40.0 && FVector::Dist2D(LocalLocation, Waypoint) < 5.0)
	{
		NetYaw = static_cast<float>(Cellar->GetActorTransform().TransformVectorNoScale(Direction).Rotation().Yaw);
		GateToBreak = Grid.GetGate(Cell, BestStep);
		BreakStep = BestStep;
		SetAct(ECreatureAct::Break, BreakDuration - BreakDurationPerLever * Cellar->GetNumPulled());
	}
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
		if (PlayerCell == Cell || (FMath::Abs(Step.X) + FMath::Abs(Step.Y) == 1 && Cellar->CanCreaturePass(Cell, Step) && !Cellar->IsGateClosed(Cell, Step)))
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

		// The shoes are brand new
		AHouseAmbience::PlayWorldSound(this, AHouseAmbience::LoadSound(TEXT("S_Squeak")), GetActorLocation(), 0.4f, FMath::FRandRange(0.75f, 1.3f));
	}

	// One polite knock, then the forehead
	ActAge += DeltaSeconds;
	if (Act == ECreatureAct::Break && ActAge >= FourFacingFearCreature::FirstHit + FourFacingFearCreature::HitInterval * NumHits)
	{
		const FVector Front = GetActorLocation() + GetActorForwardVector() * 60.0 + FVector(0.0, 0.0, 140.0);
		if (NumHits == 0)
		{
			AHouseAmbience::PlayWorldSound(this, TEXT("S_Knock"), Front);
		}
		else
		{
			AHouseAmbience::PlayWorldSound(this, AHouseAmbience::LoadSound(TEXT("S_ArmSlam")), Front, 1.0f, FMath::FRandRange(1.1f, 1.3f));
			AHouseAmbience::PlayWorldSound(this, AHouseAmbience::LoadSound(TEXT("S_ArmBlock")), Front, 1.0f, 0.7f);
		}
		++NumHits;
	}

	TimeToNextGrowl -= Act == ECreatureAct::None ? DeltaSeconds : 0.0f;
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
	DanceWeight = FMath::FInterpTo(DanceWeight, Act == ECreatureAct::Dance ? 1.0f : 0.0f, DeltaSeconds, 6.0f);
	TripWeight = FMath::FInterpTo(TripWeight, Act == ECreatureAct::Trip ? 1.0f : 0.0f, DeltaSeconds, Act == ECreatureAct::Trip ? 11.0f : 4.0f);

	// On the beat of S_Party
	const float Beat = GetWorld()->GetTimeSeconds() * UE_PI / 0.215f;
	if (Act == ECreatureAct::Dance || DanceWeight > 0.02f)
	{
		Figure->SetRelativeLocation(FVector(0.0, 14.0f * FMath::Sin(Beat * 0.5f), 9.0f * FMath::Abs(FMath::Sin(Beat * 0.5f))) * DanceWeight);
		Figure->SetRelativeRotation(FRotator(0.0f, FMath::Fmod(Beat * 28.0f, 360.0f), 13.0f * FMath::Sin(Beat * 0.5f)) * DanceWeight);
		Neck->SetRelativeRotation(FRotator(20.0f * FMath::Sin(Beat), 0.0f, 16.0f * FMath::Sin(Beat * 0.5f)) * DanceWeight);
		LeftArm->SetRelativeRotation(FRotator(FMath::Lerp(-72.0f, 55.0f + 40.0f * FMath::Sin(Beat * 0.5f), DanceWeight), -20.0f, 0.0f));
		RightArm->SetRelativeRotation(FRotator(FMath::Lerp(-72.0f, 55.0f - 40.0f * FMath::Sin(Beat * 0.5f), DanceWeight), 20.0f, 0.0f));
		return;
	}
	if (TripWeight > 0.02f)
	{
		// Flat on its face, with the arms still trying
		const float Struggle = FMath::Sin(GetWorld()->GetTimeSeconds() * 17.0f) * TripWeight;
		Figure->SetRelativeLocation(FVector(-55.0, 0.0, 16.0) * TripWeight);
		Figure->SetRelativeRotation(FRotator(-86.0f * TripWeight, 0.0f, 3.0f * Struggle));
		Neck->SetRelativeRotation(FRotator(35.0f * TripWeight, 12.0f * Struggle, 0.0f));
		LeftArm->SetRelativeRotation(FRotator(FMath::Lerp(12.0f, 75.0f, TripWeight) + 20.0f * Struggle, -25.0f * TripWeight, 0.0f));
		RightArm->SetRelativeRotation(FRotator(FMath::Lerp(12.0f, 75.0f, TripWeight) - 20.0f * Struggle, 25.0f * TripWeight, 0.0f));
		return;
	}

	if (Act == ECreatureAct::Break)
	{
		// Leans back, then hits the bars with its forehead. Hands on the bars
		const float Phase = FMath::Frac((ActAge - FourFacingFearCreature::FirstHit) / FourFacingFearCreature::HitInterval + 1.0f);
		const float Swing = Phase < 0.2f ? 1.0f - Phase / 0.2f : -FMath::Sin((Phase - 0.2f) / 0.8f * UE_PI) * 0.6f;
		const float Strength = NumHits <= 1 && ActAge < FourFacingFearCreature::FirstHit + 0.3f ? 0.2f : 1.0f;
		Figure->SetRelativeLocation(FVector(10.0f * Swing * Strength, 0.0f, 0.0f));
		Figure->SetRelativeRotation(FRotator(-16.0f * Swing * Strength, 0.0f, 0.0f));
		Neck->SetRelativeRotation(FRotator(-30.0f * Swing * Strength, 0.0f, 10.0f));
		LeftArm->SetRelativeRotation(FRotator(8.0f + 10.0f * Swing, 6.0f, 0.0f));
		RightArm->SetRelativeRotation(FRotator(8.0f + 10.0f * Swing, -6.0f, 0.0f));
		return;
	}

	Figure->SetRelativeLocation(FVector(0.0, 0.0, -5.0f * FMath::Sin(Stride)));
	Figure->SetRelativeRotation(FMath::RInterpTo(Figure->GetRelativeRotation(), FRotator(-4.0f - 14.0f * ChaseWeight, 0.0f, 5.0f * FMath::Sin(Stride)), DeltaSeconds, 12.0f));
	Neck->SetRelativeRotation(FMath::RInterpTo(Neck->GetRelativeRotation(), HeadJerk + FRotator(10.0f * ChaseWeight, 0.0f, 12.0f), DeltaSeconds, 22.0f));

	const float ArmPitch = FMath::Lerp(-72.0f, 12.0f, ChaseWeight) + ArmJerk;
	LeftArm->SetRelativeRotation(FMath::RInterpTo(LeftArm->GetRelativeRotation(), FRotator(ArmPitch + 8.0f * FMath::Sin(Stride), -4.0f, 0.0f), DeltaSeconds, 14.0f));
	RightArm->SetRelativeRotation(FMath::RInterpTo(RightArm->GetRelativeRotation(), FRotator(ArmPitch - 8.0f * FMath::Sin(Stride), 4.0f, 0.0f), DeltaSeconds, 14.0f));
}
