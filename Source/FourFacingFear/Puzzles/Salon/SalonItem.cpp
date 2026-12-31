// Four Facing Fear

#include "SalonItem.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Den/DenActor.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerState.h"
#include "Horror/HouseAmbience.h"
#include "Net/UnrealNetwork.h"
#include "SalonPuzzle.h"
#include "Sound/SoundWave.h"

namespace FourFacingFearSalonItem
{
	struct FKindData
	{
		const TCHAR* Name;
		const TCHAR* Hint;
		const TCHAR* Take;
		const TCHAR* Meshes[5];

		/** Heard while the thing is doing what it should not */
		const TCHAR* Sound;

		/** Radius when it rolls, and height of its middle */
		double Radius;
		FVector BoxSize;
	};
	const FKindData Kinds[] = {
		{ TEXT("SAUSAGE"), TEXT("It burns! Throw it to someone"), TEXT("Take the sausage"), { TEXT("ItemSausage"), nullptr, nullptr, nullptr, nullptr }, TEXT("S_Sizzle"), 18.0, FVector(60.0, 150.0, 60.0) },
		{ TEXT("TOY MOUSE"), TEXT("It escapes when the chainsaw stops"), TEXT("Catch the mouse"), { TEXT("ItemMouse"), TEXT("ItemMouseKey"), nullptr, nullptr, nullptr }, TEXT("S_ToyRun"), 24.0, FVector(130.0, 110.0, 90.0) },
		{ TEXT("ALARM CLOCK"), TEXT("It rings when it stands still: turn around!"), TEXT("Take the alarm clock"), { TEXT("ItemClock"), nullptr, nullptr, nullptr, nullptr }, TEXT("S_AlarmRing"), 34.0, FVector(80.0, 90.0, 110.0) },
		{ TEXT("JACK-IN-THE-BOX"), TEXT("Put it down before it punches you!"), TEXT("Take the box"), { TEXT("ItemBox"), TEXT("ItemLid"), TEXT("ItemCrank"), TEXT("ItemSpring"), TEXT("ItemGlove") }, TEXT("S_MusicBox"), 38.0, FVector(105.0, 105.0, 105.0) },
	};
	static_assert(UE_ARRAY_COUNT(Kinds) == static_cast<int32>(ESalonItem::Count), "One line for each thing");

	constexpr double Gravity = 980.0;
	constexpr double ThrowSpeed = 1050.0;
	constexpr double CatchDistance = 125.0;
	constexpr float HeldScale = 0.62f;

	/** Seconds in the hands of someone before it burns */
	constexpr float BurnTime = 4.0f;
	constexpr float CoolTime = 2.5f;

	/** Seconds on the floor before Momo eats it */
	constexpr float SausageFloorTime = 7.0f;

	/** The mouse waits for a moment, or nobody would understand why it escaped */
	constexpr float EscapeDelay = 0.8f;
	constexpr float MouseSpeed = 380.0f;
	constexpr double OrbitRadius = 145.0;
	constexpr float MouseSeenTime = 3.5f;

	constexpr float StillTime = 2.2f;
	constexpr float RingPatience = 1.8f;

	/** Slower than a player, but it turns all the time */
	constexpr float FleeSpeed = 480.0f;
	constexpr double FleeDistance = 620.0;
	constexpr double WakeDistance = 420.0;
	constexpr float FleeTime = 5.0f;
	constexpr float TiredTime = 1.4f;

	/** Seconds in the hands before the glove comes out, never the same. Faster in silence */
	constexpr float ShortWind = 6.5f;
	constexpr float LongWind = 10.5f;
	constexpr float SilentWind = 1.6f;
	constexpr float UnwindTime = 2.4f;
	constexpr double PunchUp = 800.0;
	constexpr double PunchBack = 560.0;

	const FKindData& Get(ESalonItem Kind)
	{
		return Kinds[FMath::Min(static_cast<int32>(Kind), static_cast<int32>(ESalonItem::Count) - 1)];
	}
}

ASalonItem::ASalonItem()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(30.0f);

	// Only stops the interaction trace
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionObjectType(ECC_WorldDynamic);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetRootComponent(Box);

	Look = CreateDefaultSubobject<USceneComponent>(TEXT("Look"));
	Look->SetupAttachment(Box);
	for (const TCHAR* PartName : { TEXT("Part0"), TEXT("Part1"), TEXT("Part2"), TEXT("Part3"), TEXT("Part4") })
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
		Part->SetupAttachment(Look);
		Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Meshes.Add(Part);
	}

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Look);
	Glow->SetRelativeLocation(FVector(20.0, 0.0, 60.0));
	Glow->IntensityUnits = ELightUnits::Candelas;
	Glow->SetIntensity(0.0f);
	Glow->SetAttenuationRadius(1000.0f);
	Glow->SetCastShadows(false);

	Voice = CreateDefaultSubobject<UAudioComponent>(TEXT("Voice"));
	Voice->SetupAttachment(Box);
	Voice->bAutoActivate = false;
}

void ASalonItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ASalonItem, Kind);
	DOREPLIFETIME(ASalonItem, Holder);
	DOREPLIFETIME(ASalonItem, NetLocation);
	DOREPLIFETIME(ASalonItem, NetYaw);
	DOREPLIFETIME(ASalonItem, Meter);
	DOREPLIFETIME(ASalonItem, bRinging);
	DOREPLIFETIME(ASalonItem, bRunning);
	DOREPLIFETIME(ASalonItem, bDelivered);
}

ASalonItem* ASalonItem::SpawnIn(ASalonPuzzle* Salon, ESalonItem NewKind, const FVector& LocalHome, const FVector& LocalNextHome)
{
	const FTransform Transform(Salon->GetActorTransform().TransformPosition(LocalHome));
	ASalonItem* Item = Salon->GetWorld()->SpawnActorDeferred<ASalonItem>(ASalonItem::StaticClass(), Transform, Salon, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Item)
	{
		Item->Room = Salon;
		Item->Kind = NewKind;
		Item->Home = Transform.GetLocation();
		Item->NextHome = Salon->GetActorTransform().TransformPosition(LocalNextHome);
		Item->NetLocation = Item->Home;
		Item->NetYaw = 180.0f;
		Item->FinishSpawning(Transform);
	}
	return Item;
}

ASalonItem* ASalonItem::GetHeldBy(const AFourFacingFearCharacter* Player)
{
	if (Player)
	{
		for (TActorIterator<ASalonItem> It(Player->GetWorld()); It; ++It)
		{
			if (It->Holder == Player)
			{
				return *It;
			}
		}
	}
	return nullptr;
}

const TCHAR* ASalonItem::GetKindName(ESalonItem OfKind)
{
	return FourFacingFearSalonItem::Get(OfKind).Name;
}

const TCHAR* ASalonItem::GetHint() const
{
	return FourFacingFearSalonItem::Get(Kind).Hint;
}

FString ASalonItem::GetPrompt() const
{
	if (bDelivered || Holder || Kind == ESalonItem::Count)
	{
		return FString();
	}
	return FourFacingFearSalonItem::Get(Kind).Take;
}

void ASalonItem::BeginPlay()
{
	Super::BeginPlay();
	OnRep_Kind();
}

void ASalonItem::OnRep_Kind()
{
	if (Kind == ESalonItem::Count || !HasActorBegunPlay())
	{
		// The first values can come before the actor is ready
		if (Kind == ESalonItem::Count || !IsActorBeginningPlay())
		{
			return;
		}
	}

	const FourFacingFearSalonItem::FKindData& Data = FourFacingFearSalonItem::Get(Kind);
	Box->SetBoxExtent(Data.BoxSize * 0.5);
	Look->SetRelativeLocation(FVector::ZeroVector);
	for (int32 Index = 0; Index < Meshes.Num(); ++Index)
	{
		if (Data.Meshes[Index])
		{
			Meshes[Index]->SetStaticMesh(ADenActor::LoadMesh(Data.Meshes[Index]));
		}
	}
	if (Kind == ESalonItem::Mouse)
	{
		Meshes[1]->SetRelativeLocation(FVector(-12.0, 0.0, 47.0));
	}
	if (Kind == ESalonItem::Box)
	{
		Meshes[1]->SetRelativeLocation(FVector(-40.0, 0.0, 76.0));
		Meshes[2]->SetRelativeLocation(FVector(0.0, 40.0, 38.0));
		Meshes[3]->SetRelativeLocation(FVector(0.0, 0.0, 7.0));
	}
	if (Kind == ESalonItem::Sausage)
	{
		Glow->SetLightColor(FLinearColor(1.0f, 0.2f, 0.03f));
	}

	if (USoundWave* Sound = Data.Sound ? AHouseAmbience::LoadSound(Data.Sound) : nullptr)
	{
		Sound->bLooping = true;
		Voice->SetSound(Sound);
		Voice->bAllowSpatialization = true;
		Voice->bOverrideAttenuation = true;
		Voice->AttenuationOverrides.AttenuationShapeExtents = FVector(250.0, 0.0, 0.0);
		Voice->AttenuationOverrides.FalloffDistance = Kind == ESalonItem::Mouse ? 1800.0f : 5500.0f;
	}
}

// ---------------------------------------------------------------------------------------------- players

void ASalonItem::Interact_Implementation(APawn* InstigatorPawn)
{
	Take(Cast<AFourFacingFearCharacter>(InstigatorPawn));
}

bool ASalonItem::Take(AFourFacingFearCharacter* Player)
{
	if (!HasAuthority() || !Player || Holder || bDelivered || GetHeldBy(Player) || !Room || !Room->IsPlaying())
	{
		return false;
	}

	// Their hands still hurt
	if (Kind == ESalonItem::Sausage && LastHolder == Player && TimeSinceRelease < FourFacingFearSalonItem::CoolTime && Meter >= 1.0f)
	{
		Room->Tell(Player, TEXT("TOO HOT! SOMEONE ELSE?"));
		return false;
	}

	if (Kind == ESalonItem::Sausage || Kind == ESalonItem::Clock)
	{
		Meter = 0.0f;
	}
	if (Kind == ESalonItem::Box)
	{
		WindTime = FMath::FRandRange(FourFacingFearSalonItem::ShortWind, FourFacingFearSalonItem::LongWind);
	}

	// Nobody climbs twice for the same thing
	Home = NextHome;
	Holder = Player;
	bAwake = true;
	bFlying = false;
	bRunning = false;
	bRinging = false;
	RingTime = 0.0f;
	FloorTime = 0.0f;
	SeenTime = 0.0f;
	LastHandLocation = Player->GetActorLocation();
	LastHandYaw = Player->GetControlRotation().Yaw;
	Room->MulticastSound(TEXT("S_Pop"), GetActorLocation());
	ForceNetUpdate();
	return true;
}

FTransform ASalonItem::GetHandTransform(const AFourFacingFearCharacter& Player)
{
	const FRotator Aim = Player.GetBaseAimRotation();
	const FRotator Hands(FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch), -40.0, 50.0) * 0.8, Aim.Yaw, 0.0);
	const FRotationMatrix Axes(Hands);
	const FVector Location = Player.GetPawnViewLocation() + Axes.GetScaledAxis(EAxis::X) * 92.0 - Axes.GetScaledAxis(EAxis::Z) * 52.0;
	return FTransform(FRotator(0.0, Aim.Yaw + 180.0, 0.0), Location);
}

void ASalonItem::Release(bool bThrow)
{
	if (!HasAuthority() || !Holder)
	{
		return;
	}

	AFourFacingFearCharacter* Player = Holder;
	const FVector Hands = GetHandTransform(*Player).GetLocation();

	// Never on the other side of a wall
	const FVector Chest = Player->GetActorLocation() + FVector(0.0, 0.0, 30.0);
	FHitResult Hit;
	const bool bBlocked = GetWorld()->LineTraceSingleByObjectType(Hit, Chest, Hands, FCollisionObjectQueryParams(ECC_WorldStatic));
	NetLocation = bBlocked ? Chest : Hands;
	SetActorLocation(NetLocation);

	const FRotator Aim = Player->GetBaseAimRotation();
	Velocity = bThrow ? Aim.Vector() * FourFacingFearSalonItem::ThrowSpeed + FVector(0.0, 0.0, 260.0) + Player->GetVelocity() * 0.4 : FRotator(0.0, Aim.Yaw, 0.0).Vector() * 60.0;
	NetYaw = static_cast<float>(Aim.Yaw + 180.0);
	Heading = static_cast<float>(Aim.Yaw);
	LastHolder = Player;
	Holder = nullptr;
	bFlying = true;
	TimeSinceRelease = 0.0f;
	FloorTime = 0.0f;
	if (bThrow && Room)
	{
		Room->MulticastSound(TEXT("S_Throw"), NetLocation);
	}
	ForceNetUpdate();
}

void ASalonItem::ReturnHome(const TCHAR* Reason)
{
	if (!HasAuthority() || bDelivered)
	{
		return;
	}
	Holder = nullptr;
	LastHolder = nullptr;
	bAwake = false;
	bFlying = false;
	bRunning = false;
	bRinging = false;
	RingTime = 0.0f;
	SeenTime = 0.0f;
	Velocity = FVector::ZeroVector;
	NetLocation = Home;
	NetYaw = 180.0f;
	Meter = 0.0f;
	SetActorLocation(Home);
	ForceNetUpdate();
	if (Reason && Room)
	{
		Room->TellEveryone(Reason, FLinearColor(1.0f, 0.8f, 0.45f));
	}
}

void ASalonItem::Deliver(const FVector& WorldLocation)
{
	ReturnHome(nullptr);
	bDelivered = true;
	NetLocation = WorldLocation;
	NetYaw = 0.0f;
	SetActorLocation(WorldLocation);
	ForceNetUpdate();
}

// ---------------------------------------------------------------------------------------------- server

void ASalonItem::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority() && Room && !bDelivered)
	{
		TimeSinceRelease += DeltaSeconds;
		if (Holder)
		{
			UpdateHeld(DeltaSeconds);
		}
		else if (bFlying)
		{
			Fly(DeltaSeconds);
		}
		else if (bRunning)
		{
			Run(DeltaSeconds);
		}

		if (Kind == ESalonItem::Mouse && !bAwake)
		{
			WakeMouse();
		}

		if (bAwake)
		{
			switch (Kind)
			{
			case ESalonItem::Sausage: UpdateSausage(DeltaSeconds); break;
			case ESalonItem::Mouse: UpdateMouse(DeltaSeconds); break;
			case ESalonItem::Clock: UpdateClock(DeltaSeconds); break;
			case ESalonItem::Box: UpdateBox(DeltaSeconds); break;
			default: break;
			}
		}
		if (bAwake && !bDelivered)
		{
			Room->TryDeliver(this);
		}
	}
	UpdateLook(DeltaSeconds);
}

void ASalonItem::UpdateHeld(float DeltaSeconds)
{
	const AFourFacingFearPlayerState* PlayerInfo = IsValid(Holder) ? AFourFacingFearPlayerState::Get(Holder) : nullptr;
	if (!PlayerInfo || PlayerInfo->GetPlace() != EPlayerPlace::House || !Room->Contains(Holder->GetActorLocation()))
	{
		// Taken by Momo, or gone from the game
		ReturnHome(nullptr);
		return;
	}
	if (Holder->IsHiding())
	{
		Release(false);
		return;
	}
	NetLocation = GetHandTransform(*Holder).GetLocation();
	SetActorLocation(NetLocation);
}

bool ASalonItem::Slide(const FVector& Move, FHitResult& OutHit)
{
	const double Radius = FourFacingFearSalonItem::Get(Kind).Radius;
	const FVector Middle(0.0, 0.0, Radius + 1.0);
	const FVector Start = FVector(NetLocation) + Middle;
	const FCollisionShape Sphere = FCollisionShape::MakeSphere(static_cast<float>(Radius));
	const bool bHit = GetWorld()->SweepSingleByObjectType(OutHit, Start, Start + Move, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), Sphere);

	FVector End = bHit ? OutHit.Location : Start + Move;
	if (bHit && OutHit.bStartPenetrating)
	{
		End = Start + OutHit.Normal * (OutHit.PenetrationDepth + 1.0);
	}
	else if (bHit)
	{
		// Not exactly against it, or the next move would start inside
		End += OutHit.Normal * 0.5;
	}
	NetLocation = End - Middle;
	return bHit;
}

bool ASalonItem::FindFloor(const FVector& Location, FVector& OutFloor) const
{
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, Location + FVector(0.0, 0.0, 40.0), Location - FVector(0.0, 0.0, 3000.0), FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		return false;
	}
	OutFloor = Hit.ImpactPoint;
	return true;
}

void ASalonItem::Fly(float DeltaSeconds)
{
	using namespace FourFacingFearSalonItem;

	// Falls into the hands of whoever is on the way
	if (TimeSinceRelease > 0.12f)
	{
		for (AFourFacingFearCharacter* Player : Room->GetActivePlayers())
		{
			const bool bThrower = Player == LastHolder && TimeSinceRelease < 1.2f;
			const FVector Chest = Player->GetActorLocation() + FVector(0.0, 0.0, 35.0);
			if (!bThrower && Velocity.Size() > 200.0 && FVector::Dist(Chest, NetLocation) < CatchDistance && Take(Player))
			{
				return;
			}
		}
	}

	Velocity.Z -= Gravity * DeltaSeconds;
	FHitResult Hit;
	if (Slide(Velocity * DeltaSeconds, Hit))
	{
		const double Speed = Velocity.Size();
		Velocity = Velocity.MirrorByVector(Hit.Normal) * 0.38;
		if (Speed > 250.0)
		{
			Room->MulticastSound(TEXT("S_Boing"), NetLocation);
		}
		if (Hit.Normal.Z > 0.6 && Speed < 160.0)
		{
			bFlying = false;
			Velocity = FVector::ZeroVector;
			bRunning = Kind == ESalonItem::Mouse;
		}
	}
	SetActorLocation(NetLocation);

	if (!Room->Contains(NetLocation) || TimeSinceRelease > 12.0f)
	{
		ReturnHome(nullptr);
	}
}

void ASalonItem::Run(float DeltaSeconds)
{
	using namespace FourFacingFearSalonItem;

	const AFourFacingFearCharacter* Owner_ = LastHolder.Get();
	const bool bTeases = Room->IsSilent() && Owner_ && !Owner_->IsHiding() && FVector::Dist(Owner_->GetActorLocation(), NetLocation) < 500.0;
	const AFourFacingFearCharacter* Hunter = Room->IsSilent() ? nullptr : FindClosestPlayer(FleeDistance);
	float Speed = MouseSpeed;
	FVector Direction;
	BounceTime = FMath::Max(0.0f, BounceTime - DeltaSeconds);
	RestTime = FMath::Max(0.0f, RestTime - DeltaSeconds);
	if (bTeases)
	{
		// Turns around the player, who can catch it without a step
		OrbitAngle += OrbitSide * static_cast<float>(MouseSpeed / OrbitRadius) * DeltaSeconds;
		const FVector Goal = Owner_->GetActorLocation() + FVector(FMath::Cos(OrbitAngle), FMath::Sin(OrbitAngle), 0.0) * OrbitRadius;
		Direction = (Goal - FVector(NetLocation)).GetSafeNormal2D();
	}
	else if (Hunter)
	{
		// Away from them in zigzag, unless it has just met a wall. Out of breath after a while
		RunTime += DeltaSeconds;
		if (RunTime >= FleeTime)
		{
			RunTime = 0.0f;
			RestTime = TiredTime;
			Room->MulticastSound(TEXT("S_Squeak"), NetLocation);
		}
		if (BounceTime <= 0.0f)
		{
			const FVector Away = (FVector(NetLocation) - Hunter->GetActorLocation()).GetSafeNormal2D();
			Heading = static_cast<float>(Away.Rotation().Yaw + 48.0 * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.5));
		}
		Direction = FRotator(0.0, Heading, 0.0).Vector();
		Speed = RestTime > 0.0f ? 0.0f : FleeSpeed;
	}
	else
	{
		RunTime = FMath::Max(0.0f, RunTime - DeltaSeconds);
		TimeToTurn -= DeltaSeconds;
		if (TimeToTurn <= 0.0f)
		{
			TimeToTurn = FMath::FRandRange(0.4f, 1.6f);
			Heading += FMath::FRandRange(-70.0f, 70.0f);
		}
		Direction = FRotator(0.0, Heading, 0.0).Vector();
	}

	// A bit above the floor, so that the rug does not stop it
	NetLocation.Z += 18.0;
	FHitResult Hit;
	if (Slide(Direction * Speed * DeltaSeconds, Hit) && Hit.Normal.Z < 0.6)
	{
		BounceTime = 0.45f;
		OrbitSide = -OrbitSide;
		const FVector Away = (Direction.MirrorByVector(Hit.Normal) + Hit.Normal * 0.5).GetSafeNormal2D();
		Heading = static_cast<float>(Away.Rotation().Yaw) + FMath::FRandRange(-30.0f, 30.0f);
	}

	FVector Floor;
	if (FindFloor(NetLocation, Floor))
	{
		const double Height = NetLocation.Z - 18.0;
		NetLocation.Z = Height - Floor.Z < 30.0 ? Floor.Z : Height - 900.0 * DeltaSeconds;
	}
	NetYaw = static_cast<float>(Direction.Rotation().Yaw);
	SetActorLocation(NetLocation);
	if (!Room->Contains(NetLocation))
	{
		ReturnHome(nullptr);
	}
}

void ASalonItem::UpdateSausage(float DeltaSeconds)
{
	using namespace FourFacingFearSalonItem;

	if (Holder)
	{
		Meter = FMath::Min(1.0f, Meter + DeltaSeconds / BurnTime);
		if (Meter >= 1.0f)
		{
			Room->Tell(Holder, TEXT("OUCH!"));
			Release(false);
		}
		return;
	}

	if (!bFlying)
	{
		FloorTime += DeltaSeconds;
		if (FloorTime >= SausageFloorTime)
		{
			Room->MulticastSound(TEXT("S_Gulp"), NetLocation);
			ReturnHome(TEXT("MOMO ATE THE SAUSAGE. THERE IS ANOTHER ONE."));
		}
	}
}

void ASalonItem::UpdateMouse(float DeltaSeconds)
{
	using namespace FourFacingFearSalonItem;

	const bool bSilent = Room->IsSilent();
	if (Holder)
	{
		// Shows how long it will stay
		Meter = bSilent ? FMath::Min(1.0f, Room->GetPhaseAge() / EscapeDelay) : 0.0f;
		if (bSilent && Room->GetPhaseAge() >= EscapeDelay && Room->GetPhaseAge() < EscapeDelay + 0.6f)
		{
			OrbitAngle = FMath::DegreesToRadians(static_cast<float>(Holder->GetBaseAimRotation().Yaw));
			OrbitSide = FMath::RandBool() ? 1.0f : -1.0f;
			Room->Tell(Holder, TEXT("IT ESCAPED!"));
			Release(false);
			Room->MulticastSound(TEXT("S_Squeak"), NetLocation);
		}
		return;
	}

	Meter = 0.0f;
	if (bSilent && bRunning && LastHolder.IsValid() && Room->IsSeen(FVector(NetLocation) + FVector(0.0, 0.0, 30.0)))
	{
		SeenTime += DeltaSeconds;
		if (SeenTime >= MouseSeenTime)
		{
			ReturnHome(TEXT("MOMO TOOK THE MOUSE BACK."));
		}
	}
}

void ASalonItem::UpdateClock(float DeltaSeconds)
{
	using namespace FourFacingFearSalonItem;

	bool bMoves = bFlying;
	if (Holder)
	{
		// Turning around is enough
		const float Yaw = static_cast<float>(Holder->GetBaseAimRotation().Yaw);
		const double Distance = FVector::Dist(Holder->GetActorLocation(), LastHandLocation);
		const float Turn = FMath::Abs(FMath::FindDeltaAngleDegrees(LastHandYaw, Yaw));
		bMoves = Distance > 90.0 * DeltaSeconds || Turn > 100.0f * DeltaSeconds;
		LastHandLocation = Holder->GetActorLocation();
		LastHandYaw = Yaw;
	}

	Meter = FMath::Clamp(Meter + (bMoves ? -2.5f : 1.0f) * DeltaSeconds / StillTime, 0.0f, 1.0f);
	if (Meter >= 1.0f)
	{
		bRinging = true;
	}
	else if (Meter <= 0.55f)
	{
		bRinging = false;
	}

	RingTime = bRinging && Room->IsSilent() ? RingTime + DeltaSeconds : 0.0f;
	if (RingTime >= RingPatience)
	{
		RingTime = 0.0f;
		Room->HearNoise(NetLocation);
		if (!Holder)
		{
			ReturnHome(TEXT("MOMO HATES ALARM CLOCKS. IT IS BACK."));
		}
	}
}

const AFourFacingFearCharacter* ASalonItem::FindClosestPlayer(double MaxDistance) const
{
	const AFourFacingFearCharacter* Closest = nullptr;
	double BestDistance = MaxDistance;
	for (const AFourFacingFearCharacter* Player : Room->GetActivePlayers())
	{
		const double Distance = FVector::Dist(Player->GetActorLocation(), NetLocation);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Closest = Player;
		}
	}
	return Closest;
}

void ASalonItem::WakeMouse()
{
	if (Room->IsPlaying() && !Room->IsSilent() && FindClosestPlayer(FourFacingFearSalonItem::WakeDistance))
	{
		bAwake = true;
		bRunning = true;
		RunTime = 0.0f;
		RestTime = 0.0f;
		Room->MulticastSound(TEXT("S_Squeak"), NetLocation);
		ForceNetUpdate();
	}
}

void ASalonItem::UpdateBox(float DeltaSeconds)
{
	using namespace FourFacingFearSalonItem;

	// Only winds up in the hands of someone. The next one gets it as it is
	if (!Holder)
	{
		Meter = bFlying ? Meter : FMath::Max(0.0f, Meter - DeltaSeconds / UnwindTime);
		return;
	}

	Meter = FMath::Min(1.0f, Meter + DeltaSeconds / WindTime * (Room->IsSilent() ? SilentWind : 1.0f));
	if (Meter < 1.0f)
	{
		return;
	}

	// Right in the face
	AFourFacingFearCharacter* Player = Holder;
	const FVector Back = -FRotator(0.0, Player->GetBaseAimRotation().Yaw, 0.0).Vector();
	Release(false);
	Meter = 0.0f;
	MulticastPunch();
	Player->LaunchCharacter(Back * PunchBack + FVector(0.0, 0.0, PunchUp), true, true);
}

void ASalonItem::MulticastPunch_Implementation()
{
	PunchAge = 0.0f;
	AHouseAmbience::PlayWorldSound(this, TEXT("S_BoxPop"), GetActorLocation());
}

// ---------------------------------------------------------------------------------------------- every machine

bool ASalonItem::IsCalling()
{
	// The clients are not told in which room it is
	if (!ShownRoom.IsValid())
	{
		ShownRoom = ADenActor::Find<ASalonPuzzle>(GetWorld());
	}
	return ShownRoom.IsValid() && ShownRoom->IsPlaying() && ShownRoom->GetWanted() == Kind && !Holder && !bDelivered;
}

void ASalonItem::UpdateLook(float DeltaSeconds)
{
	if (Kind == ESalonItem::Count)
	{
		return;
	}

	const double Time = GetWorld()->GetTimeSeconds();
	const FourFacingFearSalonItem::FKindData& Data = FourFacingFearSalonItem::Get(Kind);
	const bool bHeld = IsValid(Holder);
	Box->SetCollisionEnabled(bHeld || bDelivered ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);

	if (bHeld)
	{
		const FTransform Hands = GetHandTransform(*Holder);
		SetActorLocationAndRotation(Hands.GetLocation(), Hands.GetRotation());
	}
	else
	{
		const FVector Goal(NetLocation);
		const bool bSnap = HasAuthority() || FVector::Dist(GetActorLocation(), Goal) > 500.0;
		SetActorLocation(bSnap ? Goal : FMath::VInterpTo(GetActorLocation(), Goal, DeltaSeconds, 16.0f));
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0, NetYaw, 0.0), DeltaSeconds, 12.0f));
	}

	// The pivot of the meshes is under them
	const float Scale = FMath::FInterpTo(static_cast<float>(Look->GetRelativeScale3D().X), bHeld ? FourFacingFearSalonItem::HeldScale : 1.0f, DeltaSeconds, 12.0f);
	Look->SetRelativeScale3D(FVector(Scale));
	ShownMeter = FMath::FInterpTo(ShownMeter, Meter, DeltaSeconds, 8.0f);

	FVector Offset(0.0, 0.0, Kind == ESalonItem::Sausage ? 18.0 : 0.0);
	FRotator Tilt = FRotator::ZeroRotator;
	float Volume = 0.0f;
	switch (Kind)
	{
	case ESalonItem::Sausage:
		Glow->SetIntensity(bDelivered ? 0.0f : 0.15f + 2.6f * ShownMeter * (0.85f + 0.15f * static_cast<float>(FMath::Sin(Time * 21.0))));
		Volume = bHeld ? 0.25f + 0.75f * ShownMeter : 0.0f;
		Offset += FMath::VRand() * 1.6 * FMath::Square(ShownMeter) * (bHeld ? 1.0 : 0.0);
		break;

	case ESalonItem::Mouse:
	{
		const float Speed = bRunning ? 520.0f : (bHeld ? 90.0f + 900.0f * ShownMeter : 0.0f);
		SpinAngle = FMath::Fmod(SpinAngle + Speed * DeltaSeconds, 360.0f);
		Meshes[1]->SetRelativeRotation(FRotator(0.0f, SpinAngle, 0.0f));
		Volume = bRunning ? 1.0f : (bHeld ? 0.2f + 0.6f * ShownMeter : 0.0f);
		Tilt.Roll = bRunning ? 5.0 * FMath::Sin(Time * 30.0) : 0.0;
		Offset += FMath::VRand() * 2.0 * ShownMeter;
		break;
	}

	case ESalonItem::Clock:
	{
		const double Shake = bRinging ? 1.0 : FMath::Square(static_cast<double>(ShownMeter)) * 0.25;
		Tilt = FRotator(0.0, 0.0, 9.0 * Shake * FMath::Sin(Time * 62.0));
		Offset.Z += bRinging ? 9.0 * FMath::Abs(FMath::Sin(Time * 17.0)) : 0.0;
		Volume = bRinging ? 1.0f : 0.0f;
		break;
	}

	case ESalonItem::Box:
	{
		// The crank turns faster and faster, the lid trembles, then the glove comes out and goes back
		PunchAge += DeltaSeconds;
		const bool bPunches = PunchAge < 1.5f;
		const double Out = bPunches ? FMath::Clamp(PunchAge / 0.05, 0.0, 1.0) * FMath::Clamp((1.5 - PunchAge) / 0.35, 0.0, 1.0) : 0.0;
		const double Wobble = Out * FMath::Exp(-3.0 * PunchAge) * FMath::Sin(PunchAge * 38.0);
		const double Length = FMath::Max(0.05, 0.05 + Out * (1.15 + 0.45 * Wobble));
		const float Speed = bHeld ? 120.0f + 900.0f * FMath::Square(ShownMeter) : (ShownMeter > 0.02f ? -400.0f : 0.0f);
		SpinAngle = FMath::Fmod(SpinAngle + Speed * DeltaSeconds, 360.0f);
		const double Tremble = bHeld ? 7.0 * FMath::Square(FMath::Max(0.0, ShownMeter - 0.5) * 2.0) * FMath::Abs(FMath::Sin(Time * 31.0)) : 0.0;
		Meshes[1]->SetRelativeRotation(FRotator(112.0 * Out + Tremble, 0.0, 0.0));
		Meshes[2]->SetRelativeRotation(FRotator(SpinAngle, 0.0f, 0.0f));
		Meshes[3]->SetRelativeScale3D(FVector(1.0, 1.0, Length));
		Meshes[4]->SetRelativeLocation(FVector(12.0 * Wobble, 0.0, 7.0 + 100.0 * Length));
		Meshes[4]->SetRelativeScale3D(FVector(0.72 + 0.6 * Out));
		Volume = bHeld ? 0.35f + 0.65f * ShownMeter : 0.0f;
		Voice->SetPitchMultiplier(0.85f + 1.05f * ShownMeter);
		Offset += FMath::VRand() * 2.5 * FMath::Square(ShownMeter) * (bHeld ? 1.0 : 0.0);
		break;
	}

	default:
		break;
	}
	Look->SetRelativeLocation(Offset);
	Look->SetRelativeRotation(Tilt);

	// The one to find shines, and can be heard from far away
	const bool bCalls = IsCalling();
	Glow->SetRelativeLocation(bCalls ? FVector(0.0, 0.0, 170.0) : FVector(20.0, 0.0, 60.0));
	if (bCalls)
	{
		Glow->SetLightColor(FLinearColor(1.0f, 0.72f, 0.2f));
		Glow->SetIntensity(22.0f + 14.0f * static_cast<float>(FMath::Sin(Time * 3.5)));
	}
	else if (Kind == ESalonItem::Sausage)
	{
		Glow->SetLightColor(FLinearColor(1.0f, 0.2f, 0.03f));
	}
	else
	{
		Glow->SetIntensity(0.0f);
	}

	CallTime = bCalls ? CallTime - DeltaSeconds : 1.0f;
	if (bCalls && (Kind == ESalonItem::Box || Kind == ESalonItem::Sausage))
	{
		Volume = FMath::Max(Volume, 0.6f);
	}
	else if (bCalls && CallTime <= 0.0f)
	{
		CallTime = Kind == ESalonItem::Clock ? 1.0f : 3.0f;
		AHouseAmbience::PlayWorldSound(this, Kind == ESalonItem::Clock ? TEXT("S_Tick") : TEXT("S_Squeak"), GetActorLocation());
	}

	if (Data.Sound && Voice->GetSound())
	{
		const bool bHeard = Volume > 0.01f && !bDelivered;
		if (bHeard)
		{
			Voice->SetVolumeMultiplier(Volume);
			if (!Voice->IsPlaying())
			{
				Voice->Play();
			}
		}
		else if (Voice->IsPlaying())
		{
			Voice->Stop();
		}
	}
}
