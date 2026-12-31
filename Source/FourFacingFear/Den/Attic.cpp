// Four Facing Fear

#include "Attic.h"
#include "ArmWrestling.h"
#include "Boar.h"
#include "Camera/CameraTypes.h"
#include "CaptivityComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrinkingDuel.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundWave.h"
#include "SpyScreen.h"
#include "UI/PaintedTextComponent.h"

namespace FourFacingFearAttic
{
	/** Same values as in RawMesh/Sculpt/attic.py */
	constexpr double FloorHeight = 334.0;
	const FVector PanelLocation(850.0, 0.0, FloorHeight);

	constexpr float StartX = 210.0f;
	constexpr float EndX = 846.0f;

	/** Boards that creak much more than the others */
	const FVector2f Zones[] = { FVector2f(330.0f, 400.0f), FVector2f(505.0f, 590.0f), FVector2f(680.0f, 745.0f) };

	/**
	 *  In cm per second for one player. The others help, but they are heavy too.
	 *  Being saved must take longer than winning the money: about two minutes for one rescuer
	 */
	constexpr float PushSpeed = 18.0f;
	constexpr float PushHelp = 0.45f;

	/** Part of the bar filled in one second */
	constexpr float PushNoise = 0.3f;
	constexpr float NoiseHelp = 0.3f;
	constexpr float ZoneNoise = 2.0f;
	constexpr float CoveredNoise = 0.5f;
	constexpr float QuietDecay = 0.22f;
	constexpr float QuietDelay = 0.2f;

	/** Times in seconds */
	constexpr float KnockDuration = 2.7f;
	constexpr float FirstKnock = 0.45f;
	constexpr float KnockInterval = 0.45f;
	constexpr int32 NumBroomKnocks = 4;
	constexpr float CrackDuration = 1.5f;
	constexpr float LandTime = 0.69f;

	/** They stay in the air for a moment before they understand */
	constexpr float DropTime = 1.5f;
	constexpr float DropDuration = 1.05f;
	constexpr float RopeTime = 2.2f;
	constexpr float RopeFall = 0.5f;
	constexpr float ClimbDuration = 1.9f;

	constexpr float RollBack = 130.0f;

	/** The broom in the right hand of the boar, under the ceiling then through it */
	const FVector BroomLocation(812.0, -52.0, 206.0);
	constexpr double BroomReach = 58.0;

	const FVector RopeTop(806.0, 58.0, 650.0);
	constexpr double RopeTravel = 420.0;

	constexpr float LampIntensity = 5.0f;
}

AAttic::AAttic()
{
	using namespace FourFacingFearAttic;

	PrimaryActorTick.bCanEverTick = true;

	AddMesh(TEXT("Room"), TEXT("AtticRoom"));

	Panel = AddMesh(TEXT("Panel"), TEXT("AtticPanel"));
	Panel->SetRelativeLocation(PanelLocation);
	Piano = AddMesh(TEXT("Piano"), TEXT("AtticPiano"));
	Piano->SetRelativeLocation(FVector(StartX, 0.0, FloorHeight));

	BrokenEdge = AddMesh(TEXT("BrokenEdge"), TEXT("AtticHole"));
	BrokenEdge->SetRelativeLocation(PanelLocation);
	Broom = AddMesh(TEXT("Broom"), TEXT("AtticBroom"));
	Broom->SetRelativeLocation(BroomLocation);
	Rope = AddMesh(TEXT("Rope"), TEXT("AtticRope"));
	Rope->SetRelativeLocation(RopeTop);
	for (int32 Index = 0; Index < NumPlanks; ++Index)
	{
		Planks.Add(AddMesh(*FString::Printf(TEXT("Plank%d"), Index), TEXT("AtticPlank")));
	}

	TArray<TObjectPtr<UStaticMeshComponent>> LooseParts = Planks;
	LooseParts.Add(BrokenEdge);
	LooseParts.Add(Broom);
	LooseParts.Add(Rope);
	for (UStaticMeshComponent* Part : LooseParts)
	{
		Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Part->SetVisibility(false);
	}

	// On the beam above the way of the piano, then on the last wall
	AddText(TEXT("GoalText"), FVector(382.0, 0.0, FloorHeight + 232.0), FRotator(0.0, 180.0, 0.0), 13.0f, EPaintedTextStyle::Wall)->SetText(TEXT("DROP THE PIANO ON HIS HEAD"));
	AddText(TEXT("QuietText"), FVector(996.0, 0.0, FloorHeight + 128.0), FRotator(0.0, 180.0, 0.0), 17.0f, EPaintedTextStyle::Wall)->SetText(TEXT("SHHH!<br>he hears everything"));

	for (const double X : { 200.0, 580.0 })
	{
		UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Lamp%d"), Lamps.Num()));
		Lamp->SetupAttachment(DenRoot);
		Lamp->SetRelativeLocation(FVector(X, 0.0, FloorHeight + 238.0));
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->IntensityUnits = ELightUnits::Candelas;
		Lamp->SetIntensity(0.0f);
		Lamp->SetAttenuationRadius(900.0f);
		Lamp->SetLightColor(FLinearColor(1.0f, 0.62f, 0.32f));
		Lamps.Add(Lamp);
	}
}

void AAttic::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AAttic, Phase);
	DOREPLIFETIME(AAttic, PianoX);
	DOREPLIFETIME(AAttic, Noise);
	DOREPLIFETIME(AAttic, bCovered);
	DOREPLIFETIME(AAttic, RopeSpot);
}

void AAttic::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		PianoX = FourFacingFearAttic::StartX;
	}
	ShownPianoX = PianoX;
	LastPianoX = PianoX;
	OnRep_Phase();
}

void AAttic::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (RollAudio)
	{
		RollAudio->Stop();
	}

	Super::EndPlay(EndPlayReason);
}

FTransform AAttic::GetArrival(int32 Index) const
{
	const FVector Location(55.0 + 65.0 * (Index / 2 % 2), Index % 2 == 0 ? -65.0 : 65.0, FourFacingFearAttic::FloorHeight + 100.0);
	return FTransform(GetActorRotation(), GetActorTransform().TransformPosition(Location));
}

bool AAttic::IsBoarStunned() const
{
	return Phase == EAtticPhase::Fallen && PhaseAge >= FourFacingFearAttic::LandTime;
}

float AAttic::GetTimeLeft() const
{
	return FMath::Max(0.0f, FourFacingFearAttic::LandTime + StunDuration - PhaseAge);
}

bool AAttic::IsRope(const AActor* Actor) const
{
	return Actor && Actor == RopeSpot.Get();
}

FVector AAttic::GetRopeLocation() const
{
	return GetActorTransform().TransformPosition(FVector(FourFacingFearAttic::RopeTop.X, FourFacingFearAttic::RopeTop.Y, 190.0));
}

void AAttic::PlayAt(const TCHAR* SoundName, const FVector& Location, float Volume) const
{
	AHouseAmbience::PlayWorldSound(this, SoundName, GetActorTransform().TransformPosition(Location), Volume);
}

// ---------------------------------------------------------------------------------------------- server

void AAttic::Open()
{
	if (HasAuthority())
	{
		Close();
		SetPhase(EAtticPhase::Push);
	}
}

void AAttic::Close()
{
	if (!HasAuthority())
	{
		return;
	}

	if (RopeSpot)
	{
		RopeSpot->Destroy();
		RopeSpot = nullptr;
	}
	PianoX = FourFacingFearAttic::StartX;
	Noise = 0.0f;
	QuietTime = 0.0f;
	bCrashed = false;
	bRescuersDropped = false;
	SetPhase(EAtticPhase::Closed);
}

void AAttic::SetPhase(EAtticPhase NewPhase)
{
	Phase = NewPhase;
	OnRep_Phase();
	ForceNetUpdate();
}

int32 AAttic::CountPushers() const
{
	int32 NumPushers = 0;
	for (TActorIterator<AFourFacingFearCharacter> It(GetWorld()); It; ++It)
	{
		const AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(*It);
		if (!State || State->GetPlace() != EPlayerPlace::Attic)
		{
			continue;
		}

		// Against the keys, and trying to go forward
		const FVector Local = GetActorTransform().InverseTransformPosition(It->GetActorLocation());
		const double Behind = PianoX - Local.X;
		const FVector Wanted = GetActorTransform().InverseTransformVectorNoScale(It->GetCharacterMovement()->GetCurrentAcceleration());
		if (Behind > 25.0 && Behind < 100.0 && FMath::Abs(Local.Y) < 100.0 && Wanted.X > 1.0 && Wanted.GetSafeNormal().X > 0.6)
		{
			++NumPushers;
		}
	}
	return NumPushers;
}

void AAttic::UpdatePush(float DeltaSeconds)
{
	using namespace FourFacingFearAttic;

	bCovered = false;
	for (TActorIterator<ADenActor> It(GetWorld()); It && !bCovered; ++It)
	{
		bCovered = It->IsNoisy();
	}

	TimeToNextLine -= DeltaSeconds;
	const int32 NumPushers = CountPushers();
	if (NumPushers == 0)
	{
		QuietTime += DeltaSeconds;
		if (QuietTime > QuietDelay)
		{
			Noise = FMath::Max(0.0f, Noise - QuietDecay * DeltaSeconds);
		}
		return;
	}

	QuietTime = 0.0f;
	PianoX = FMath::Min(EndX, PianoX + PushSpeed * (1.0f + PushHelp * (NumPushers - 1)) * DeltaSeconds);

	float Added = PushNoise * (1.0f + NoiseHelp * (NumPushers - 1));
	for (const FVector2f& Zone : Zones)
	{
		// Any wheel is enough
		if (PianoX > Zone.X - 25.0f && PianoX < Zone.Y + 20.0f)
		{
			Added *= ZoneNoise;
			break;
		}
	}
	const float OldNoise = Noise;
	Noise += Added * (bCovered ? CoveredNoise : 1.0f) * DeltaSeconds;

	ABoar* Boar = Find<ABoar>(GetWorld());
	if (PianoX >= EndX)
	{
		SetPhase(EAtticPhase::Crack);
		if (Boar)
		{
			Boar->React(EBoarEmote::Grunt, TEXT("Hm? Is it raining dust?"));
		}
	}
	else if (Noise >= 1.0f)
	{
		KnockCeiling();
	}
	else if (Boar && OldNoise < 0.6f && Noise >= 0.6f && TimeToNextLine <= 0.0f)
	{
		TimeToNextLine = 9.0f;
		const TCHAR* const Lines[] = { TEXT("Did the ceiling just burp?"), TEXT("Hm? Who is playing the piano?"), TEXT("Mice. Heavy mice.") };
		Boar->React(EBoarEmote::Grunt, Lines[FMath::RandHelper(3)]);
	}
}

void AAttic::KnockCeiling()
{
	Noise = 1.0f;
	KnockStartX = PianoX;
	SetPhase(EAtticPhase::Knock);

	// The ones behind the piano must not be under its wheels
	for (TActorIterator<AFourFacingFearCharacter> It(GetWorld()); It; ++It)
	{
		const AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(*It);
		const double Behind = PianoX - GetActorTransform().InverseTransformPosition(It->GetActorLocation()).X;
		if (State && State->GetPlace() == EPlayerPlace::Attic && Behind > 0.0 && Behind < 180.0)
		{
			It->LaunchCharacter(GetActorTransform().TransformVectorNoScale(FVector(-330.0, 0.0, 190.0)), true, true);
		}
	}

	if (ABoar* Boar = Find<ABoar>(GetWorld()))
	{
		const TCHAR* const Lines[] = { TEXT("WHO IS UP THERE?!"), TEXT("RATS! BIG FAT RATS!"), TEXT("STOP DANCING ON MY CEILING!"), TEXT("I HAVE A BROOM, AND I KNOW HOW TO USE IT!") };
		Boar->React(EBoarEmote::Angry, Lines[FMath::RandHelper(4)]);
	}
}

void AAttic::HandleCrash()
{
	bCrashed = true;

	// Nobody plays anymore
	if (AArmWrestling* Match = Find<AArmWrestling>(GetWorld()))
	{
		Match->Interrupt();
	}
	if (ADrinkingDuel* Duel = Find<ADrinkingDuel>(GetWorld()))
	{
		Duel->Interrupt();
	}
	if (UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld()))
	{
		for (AFourFacingFearCharacter* Character : Captivity->GetPlayers(EPlayerPlace::Den))
		{
			if (ASpyScreen* Screen = ASpyScreen::GetUsedBy(Character))
			{
				Screen->StopWatching(Character);
			}
		}
		Captivity->HandleBoarStunned();
	}
}

void AAttic::DropRescuers()
{
	bRescuersDropped = true;

	const UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	if (!Captivity)
	{
		return;
	}

	int32 Index = 0;
	const FTransform& Room = GetActorTransform();
	for (AFourFacingFearCharacter* Character : Captivity->GetPlayers(EPlayerPlace::Attic))
	{
		// One on each side of the table, then between the others
		const double Side = (Index % 2 == 0 ? -1.0 : 1.0) * (55.0 + 75.0 * (Index / 2));
		++Index;

		// From where they are if they are close to the hole
		FVector Start = Room.InverseTransformPosition(Character->GetActorLocation());
		if (Start.X < 640.0 || FMath::Abs(Start.Y) > 160.0)
		{
			Start = FVector(735.0, FMath::Clamp(Side, -60.0, 60.0), FourFacingFearAttic::FloorHeight + 97.0);
		}

		FStunt Stunt;
		Stunt.Start = Room.TransformPosition(Start);
		Stunt.StartPull = Room.TransformPosition(FVector(850.0, FMath::Clamp(Side, -45.0, 45.0), 570.0));
		Stunt.EndPull = Room.TransformPosition(FVector(840.0, FMath::Clamp(Side, -60.0, 60.0), 240.0));
		Stunt.End = Room.TransformPosition(FVector(610.0, Side, 97.0));
		Stunt.Duration = FourFacingFearAttic::DropDuration;
		Stunt.bFalling = true;
		Character->StartStunt(Stunt);

		if (AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Character))
		{
			State->SetPlace(EPlayerPlace::Den);
		}

		// They look at their victim
		if (AFourFacingFearPlayerController* PlayerController = Character->GetController<AFourFacingFearPlayerController>())
		{
			PlayerController->ClientSetRotation(FRotator(-12.0, GetActorRotation().Yaw, 0.0));
		}
	}
}

void AAttic::SpawnRope()
{
	const FVector Middle(FourFacingFearAttic::RopeTop.X, FourFacingFearAttic::RopeTop.Y, 200.0);
	RopeSpot = AInteractiveSpot::SpawnOn(this, Middle, FVector(80.0, 80.0, 230.0), TEXT("Climb the rope"));
	if (RopeSpot)
	{
		RopeSpot->OnUsed.AddUObject(this, &AAttic::HandleRope);
	}
}

void AAttic::HandleRope(AInteractiveSpot* Spot, APawn* Player)
{
	AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(Player);
	UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	if (!Character || !Captivity || Character->IsInStunt() || !IsBoarStunned())
	{
		return;
	}

	const FTransform& Room = GetActorTransform();
	const FVector Foot(FourFacingFearAttic::RopeTop.X, FourFacingFearAttic::RopeTop.Y, 0.0);
	FStunt Stunt;
	Stunt.Start = Character->GetActorLocation();
	Stunt.StartPull = Room.TransformPosition(Foot + FVector(-8.0, 0.0, 150.0));
	Stunt.EndPull = Room.TransformPosition(Foot + FVector(0.0, 0.0, 250.0));
	Stunt.End = Room.TransformPosition(Foot + FVector(0.0, 0.0, 500.0));
	Stunt.Duration = FourFacingFearAttic::ClimbDuration;
	Character->StartStunt(Stunt);
	Captivity->LeaveWithRope(Character, FourFacingFearAttic::ClimbDuration * 0.7f);
}

// ---------------------------------------------------------------------------------------------- every machine

void AAttic::OnRep_Phase()
{
	using namespace FourFacingFearAttic;

	PhaseAge = 0.0f;
	NumKnocks = 0;
	if (!HasActorBegunPlay() && Phase == EAtticPhase::Closed)
	{
		return;
	}

	const bool bFallen = Phase == EAtticPhase::Fallen;
	Panel->SetVisibility(!bFallen);
	BrokenEdge->SetVisibility(bFallen);
	bLanded = false;
	if (!bFallen)
	{
		Panel->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Piano->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Rope->SetVisibility(false);
	}
	for (UStaticMeshComponent* Plank : Planks)
	{
		Plank->SetVisibility(bFallen);
	}

	switch (Phase)
	{
	case EAtticPhase::Closed:
		ShownPianoX = StartX;
		LastPianoX = StartX;
		ShownNoise = 0.0f;
		break;
	case EAtticPhase::Push:
		break;
	case EAtticPhase::Knock:
		PlayAt(TEXT("S_BadPiano"), FVector(PianoX, 0.0, FloorHeight + 80.0), 0.7f);
		break;
	case EAtticPhase::Crack:
		PlayAt(TEXT("S_CeilingCrack"), PanelLocation);
		break;
	case EAtticPhase::Fallen:
	{
		// The pieces of the panel go everywhere
		Piano->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		PlankSpeeds.Reset();
		for (int32 Index = 0; Index < Planks.Num(); ++Index)
		{
			const FVector Place(FMath::FRandRange(-70.0, 70.0), FMath::FRandRange(-90.0, 90.0), -8.0);
			Planks[Index]->SetRelativeLocationAndRotation(PanelLocation + Place, FRotator(0.0, FMath::FRandRange(0.0, 180.0), 0.0));
			PlankSpeeds.Add(FVector(Place.X * 1.6 - 110.0, Place.Y * 2.2, FMath::FRandRange(-120.0, 190.0)));
		}
		Shake = FMath::Max(Shake, 0.5f);
		break;
	}
	default:
		break;
	}
}

void AAttic::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	using namespace FourFacingFearAttic;

	PhaseAge += DeltaSeconds;
	Shake = FMath::Max(0.0f, Shake - DeltaSeconds * 1.4f);

	if (HasAuthority())
	{
		switch (Phase)
		{
		case EAtticPhase::Push:
			UpdatePush(DeltaSeconds);
			break;
		case EAtticPhase::Knock:
			PianoX = FMath::Max(StartX, KnockStartX - RollBack * FMath::SmoothStep(0.5f, 2.3f, PhaseAge));
			Noise = 1.0f - FMath::Clamp(PhaseAge / KnockDuration, 0.0f, 1.0f);
			if (PhaseAge >= KnockDuration)
			{
				SetPhase(EAtticPhase::Push);
			}
			break;
		case EAtticPhase::Crack:
			if (PhaseAge >= CrackDuration)
			{
				SetPhase(EAtticPhase::Fallen);
			}
			break;
		case EAtticPhase::Fallen:
			if (!bCrashed && PhaseAge >= LandTime)
			{
				HandleCrash();
			}
			if (!bRescuersDropped && PhaseAge >= DropTime)
			{
				DropRescuers();
			}
			if (!RopeSpot && PhaseAge >= RopeTime + RopeFall && GetTimeLeft() > 0.0f)
			{
				SpawnRope();
			}
			break;
		default:
			break;
		}
	}

	ShownNoise = FMath::FInterpTo(ShownNoise, Noise, DeltaSeconds, 12.0f);
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		const float Flicker = 0.9f + 0.15f * FMath::PerlinNoise1D(GetWorld()->GetTimeSeconds() * 2.1f + 30.0f * Index);
		Lamps[Index]->SetIntensity(Phase == EAtticPhase::Closed ? 0.0f : LampIntensity * Flicker);
	}
	UpdatePiano(DeltaSeconds);
	UpdateBroom();
	UpdatePlanks(DeltaSeconds);
	UpdateBoar();
	UpdateRoll(DeltaSeconds);
}

void AAttic::UpdatePiano(float DeltaSeconds)
{
	using namespace FourFacingFearAttic;

	ShownPianoX = HasAuthority() ? PianoX : FMath::FInterpTo(ShownPianoX, PianoX, DeltaSeconds, 14.0f);

	const float Time = GetWorld()->GetTimeSeconds();
	FVector Location(ShownPianoX, 0.0, FloorHeight);
	FRotator Rotation = FRotator::ZeroRotator;
	if (Phase == EAtticPhase::Crack)
	{
		// The planks bend under it
		const float Weight = PhaseAge / CrackDuration;
		Location.Z -= 7.0 * Weight;
		Rotation = FRotator(-5.0f * Weight, 0.0f, 3.0f * Weight * FMath::Sin(Time * 31.0f));
		Panel->SetRelativeLocation(PanelLocation + FVector(0.0, 0.0, -6.0 * Weight + 0.8 * Weight * FMath::Sin(Time * 47.0f)));
	}
	else if (Phase == EAtticPhase::Fallen)
	{
		const float Fall = FMath::Min(1.0f, PhaseAge / LandTime);
		const float AfterLanding = FMath::Max(0.0f, PhaseAge - LandTime);
		const float Bounce = FMath::Abs(FMath::Sin(AfterLanding * 11.0f)) * FMath::Exp(-AfterLanding * 5.0f);
		Location.Z = (FloorHeight - 7.0) * (1.0 - FMath::Square(Fall)) + 26.0 * Bounce;
		Rotation = FRotator(-5.0f - 4.0f * Fall, 0.0f, 9.0f * Fall + 5.0f * Bounce);
		if (Fall >= 1.0f && !bLanded)
		{
			bLanded = true;
			Shake = 1.0f;
			TimeToNextBirds = 1.6f;
			PlayAt(TEXT("S_PianoCrash"), FVector(EndX, 0.0, 90.0), 1.0f);
			Piano->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		}

		// The floor only disappears once everybody has looked down
		if (PhaseAge >= DropTime && Panel->GetCollisionEnabled() != ECollisionEnabled::NoCollision)
		{
			Panel->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
			PlayAt(TEXT("S_SlideDown"), PanelLocation, 0.6f);
		}

		if (PhaseAge >= RopeTime)
		{
			const float Drop = FMath::Clamp((PhaseAge - RopeTime) / RopeFall, 0.0f, 1.0f);
			Rope->SetVisibility(true);
			Rope->SetRelativeLocation(RopeTop + FVector(0.0, 0.0, RopeTravel * (1.0 - FMath::Square(Drop))));
			Rope->SetRelativeRotation(FRotator(1.6f * FMath::Sin(Time * 1.4f), 0.0f, 1.8f * FMath::Sin(Time * 1.1f)));
		}
	}
	else
	{
		Panel->SetRelativeLocation(PanelLocation);
	}
	Piano->SetRelativeLocationAndRotation(Location, Rotation);
}

void AAttic::UpdateBroom()
{
	using namespace FourFacingFearAttic;

	// Up at each knock. The end of the handle goes through the floor
	const bool bKnocking = Phase == EAtticPhase::Knock && PhaseAge < FirstKnock + KnockInterval * NumBroomKnocks;
	Broom->SetVisibility(bKnocking);
	if (!bKnocking)
	{
		return;
	}

	const float Beat = (PhaseAge - FirstKnock) / KnockInterval;
	const float Raise = FMath::Pow(FMath::Abs(FMath::Cos(Beat * UE_PI)), 3.0f);
	Broom->SetRelativeLocation(BroomLocation + FVector(0.0, 0.0, BroomReach * Raise));
	if (Beat >= NumKnocks)
	{
		++NumKnocks;
		Shake = FMath::Max(Shake, 0.35f);
		PlayAt(TEXT("S_Knock"), FVector(BroomLocation.X, BroomLocation.Y, FloorHeight), 1.0f);
	}
}

void AAttic::UpdatePlanks(float DeltaSeconds)
{
	if (Phase != EAtticPhase::Fallen || PhaseAge > 4.0f)
	{
		return;
	}

	for (int32 Index = 0; Index < Planks.Num() && Index < PlankSpeeds.Num(); ++Index)
	{
		FVector Location = Planks[Index]->GetRelativeLocation();
		FVector& Speed = PlankSpeeds[Index];
		if (Location.Z <= 3.0)
		{
			continue;
		}
		Speed.Z -= 980.0 * DeltaSeconds;
		Location += Speed * DeltaSeconds;
		FRotator Rotation = Planks[Index]->GetRelativeRotation() + FRotator(150.0f, 60.0f, 210.0f) * DeltaSeconds;
		if (Location.Z <= 3.0)
		{
			Location.Z = 3.0;
			Rotation = FRotator(0.0, Rotation.Yaw, 0.0);
		}
		Planks[Index]->SetRelativeLocationAndRotation(Location, Rotation);
	}
}

void AAttic::UpdateBoar()
{
	using namespace FourFacingFearAttic;

	ABoar* Boar = Find<ABoar>(GetWorld());
	if (!Boar)
	{
		return;
	}

	const bool bStunned = IsBoarStunned();
	Boar->SetAttic(Phase == EAtticPhase::Closed ? 0.0f : ShownNoise, Broom->IsVisible(), Broom->GetComponentLocation(), bStunned);
	if (bStunned)
	{
		TimeToNextBirds -= GetWorld()->GetDeltaSeconds();
		if (TimeToNextBirds <= 0.0f)
		{
			TimeToNextBirds = 3.0f;
			PlayAt(TEXT("S_StunBirds"), FVector(EndX, 0.0, 230.0), 0.7f);
		}
	}
}

void AAttic::UpdateRoll(float DeltaSeconds)
{
	RollSpeed = FMath::FInterpTo(RollSpeed, FMath::Abs(ShownPianoX - LastPianoX) / FMath::Max(DeltaSeconds, 0.001f), DeltaSeconds, 9.0f);
	LastPianoX = ShownPianoX;

	const bool bMoves = RollSpeed > 6.0f && (Phase == EAtticPhase::Push || Phase == EAtticPhase::Knock);
	if (!RollAudio && bMoves)
	{
		if (USoundWave* Sound = AHouseAmbience::LoadSound(TEXT("S_PianoRoll")))
		{
			Sound->bLooping = true;
			Sound->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
			RollAudio = UGameplayStatics::SpawnSoundAttached(Sound, Piano, NAME_None, FVector(0.0, 0.0, 60.0), EAttachLocation::KeepRelativeOffset, false, 0.01f, 1.0f, 0.0f, AHouseAmbience::GetAttenuation(GetWorld()), nullptr, false);
		}
	}
	if (RollAudio)
	{
		RollVolume = FMath::FInterpConstantTo(RollVolume, bMoves ? 0.75f + 0.35f * ShownNoise : 0.0f, DeltaSeconds, 5.0f);
		RollAudio->SetVolumeMultiplier(FMath::Max(0.0001f, RollVolume));
	}
}

void AAttic::ShakeView(FMinimalViewInfo& View) const
{
	if (Shake <= 0.0f || FVector::Dist(View.Location, GetActorTransform().TransformPosition(FourFacingFearAttic::PanelLocation)) > 1100.0)
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	const float Strength = Shake * Shake;
	View.Location += FVector(0.0, 0.0, 5.0 * Strength * FMath::PerlinNoise1D(Time * 19.0f));
	View.Rotation += FRotator(2.6f * FMath::PerlinNoise1D(Time * 23.0f), 2.0f * FMath::PerlinNoise1D(Time * 21.0f + 40.0f), 2.4f * FMath::PerlinNoise1D(Time * 17.0f + 80.0f)) * Strength;
}
