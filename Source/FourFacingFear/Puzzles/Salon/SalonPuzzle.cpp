// Four Facing Fear

#include "SalonPuzzle.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Den/CaptivityComponent.h"
#include "Den/RescueHatch.h"
#include "Den/DenActor.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearGameMode.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Horror/HouseAmbience.h"
#include "Kismet/GameplayStatics.h"
#include "MomoFigure.h"
#include "Net/UnrealNetwork.h"
#include "Puzzles/Studio/StudioFigure.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"

namespace FourFacingFearSalon
{
	struct FPart
	{
		const TCHAR* Mesh;
		FVector Location;
		double Yaw;
		double Scale;
	};

	/** Made with RawMesh/Sculpt/salon.py and climb.py */
	const FPart Layout[] = {
		{ TEXT("SalonRoom"), FVector(0.0, 0.0, 0.0), 0.0, 1.0 },
		{ TEXT("Fireplace"), FVector(3200.0, 0.0, 0.0), 180.0, 8.0 },
		{ TEXT("SalonRug"), FVector(900.0, 0.0, 0.0), 0.0, 1.0 },
		{ TEXT("Armchair"), FVector(1750.0, -1600.0, 0.0), 135.0, 8.0 },
		{ TEXT("Bookcase"), FVector(-500.0, -2800.0, 0.0), 90.0, 8.0 },
		{ TEXT("CellarClock"), FVector(-2050.0, -2610.0, 0.0), 90.0, 8.0 },
		{ TEXT("CandleTable"), FVector(2550.0, 2150.0, 0.0), 0.0, 8.0 },
		{ TEXT("Chandelier"), FVector(0.0, 0.0, 2560.0), 0.0, 8.0 },
		{ TEXT("SalonMat"), FVector(-2700.0, 0.0, 0.0), 0.0, 1.0 },
		{ TEXT("SalonSofa"), FVector(500.0, 2330.0, 0.0), -90.0, 1.0 },
		{ TEXT("SalonTable"), FVector(-600.0, 650.0, 0.0), 12.0, 1.0 },
		{ TEXT("SalonPilesTable"), FVector(-1590.0, 420.0, 0.0), 0.0, 1.0 },
		{ TEXT("SalonPilesArmchair"), FVector(1240.0, -1740.0, 0.0), 0.0, 1.0 },
		{ TEXT("SalonPilesChair"), FVector(-1640.0, 2140.0, 0.0), 0.0, 1.0 },
		{ TEXT("SalonClimb"), FVector(0.0, 0.0, 0.0), 0.0, 1.0 },
		{ TEXT("SalonRopes"), FVector(0.0, 0.0, 0.0), 0.0, 1.0 },
		{ TEXT("SalonChair"), FVector(-1850.0, 1650.0, 0.0), -40.0, 1.0 },
		{ TEXT("SalonTruck"), FVector(350.0, -1250.0, 0.0), 25.0, 1.0 },
		{ TEXT("SalonSlipper"), FVector(-1700.0, -750.0, 0.0), 200.0, 1.0 },
		{ TEXT("SalonSlipper"), FVector(-1350.0, -1250.0, 0.0), 150.0, 1.0 },
		{ TEXT("SalonPaper"), FVector(1550.0, 1050.0, 0.0), 25.0, 1.0 },
		{ TEXT("SalonYarn"), FVector(2350.0, -2250.0, 0.0), 30.0, 1.0 },
		{ TEXT("SalonYarn"), FVector(-2650.0, -1900.0, 0.0), 200.0, 1.0 },
		{ TEXT("SalonBowl"), FVector(1150.0, -2300.0, 0.0), 0.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(-1050.0, -60.0, 0.0), 20.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(-1100.0, 110.0, 0.0), -15.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(-1070.0, 25.0, 136.0), 40.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(650.0, -450.0, 0.0), 30.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(850.0, -520.0, 0.0), 5.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(250.0, 1350.0, 0.0), 12.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(-1150.0, -2050.0, 0.0), 35.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(-1120.0, -2220.0, 0.0), 10.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(2450.0, -900.0, 0.0), 50.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(2500.0, 1100.0, 0.0), 18.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(-2400.0, 900.0, 0.0), 33.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(-2250.0, -350.0, 0.0), 60.0, 1.0 },
		{ TEXT("SalonBlock"), FVector(1050.0, 480.0, 0.0), 70.0, 1.0 },
	};

	struct FPost
	{
		FVector Location;

		/** Where he can go from there without walking through the furniture, up to -1 */
		int32 Next[6];
	};

	/** Where Momo stands. Checked with RawMesh/Sculpt/salonmap.py */
	const FPost Posts[] = {
		{ FVector(2050.0, 0.0, 0.0), { 1, 3, 6, 9, -1 } },
		{ FVector(300.0, -1950.0, 0.0), { 0, 4, 5, 8, -1 } },
		{ FVector(-900.0, 1650.0, 0.0), { 6, 8, -1 } },
		{ FVector(1500.0, -250.0, 0.0), { 0, -1 } },
		{ FVector(-300.0, -1500.0, 0.0), { 1, 5, 7, 8, 9, -1 } },
		{ FVector(-2050.0, -1700.0, 0.0), { 1, 4, -1 } },
		{ FVector(2000.0, 1650.0, 0.0), { 0, 2, -1 } },
		{ FVector(700.0, 900.0, 0.0), { 4, 9, -1 } },
		{ FVector(-2300.0, 450.0, 0.0), { 1, 2, 4, -1 } },
		{ FVector(-200.0, -350.0, 0.0), { 0, 4, 7, -1 } },
	};
	constexpr int32 NumPosts = UE_ARRAY_COUNT(Posts);

	/** Next to the doormat */
	constexpr int32 FlapPost = 8;
	constexpr double WalkSpeed = 640.0;
	constexpr double FootReach = 215.0;

	/** On the mantel of the fireplace, at the end of the long climb: the alarm clock or the box. Then where they come back */
	const FVector HighHome(2990.0, 60.0, 1098.0);
	const FVector HighNextHome(2700.0, -2050.0, 1.0);

	/** On the table, on the armchair and on the little chair: some books to climb for each one */
	const FVector ClimbHomes[] = { FVector(-420.0, 700.0, 364.0), FVector(1800.0, -1650.0, 386.0), FVector(-1850.0, 1650.0, 285.0) };
	constexpr int32 NumClimbHomes = UE_ARRAY_COUNT(ClimbHomes);

	/** The toy mouse is on the floor, but it runs away */
	const FVector MouseHomes[] = { FVector(500.0, 2330.0, 1.0), FVector(2900.0, 2450.0, 1.0), FVector(-650.0, -2250.0, 1.0), FVector(2500.0, 1350.0, 1.0) };

	/** The vacuum cleaner goes around */
	const FVector2D VacuumPath[] = {
		FVector2D(-600.0, -1650.0), FVector2D(-650.0, -330.0), FVector2D(250.0, -250.0), FVector2D(480.0, 850.0), FVector2D(700.0, 1650.0),
		FVector2D(1950.0, 1700.0), FVector2D(2230.0, 750.0), FVector2D(1950.0, -350.0), FVector2D(1150.0, -850.0), FVector2D(850.0, -1750.0),
	};
	constexpr double VacuumSpeed = 400.0;
	constexpr double VacuumReach = 185.0;
	constexpr int32 VacuumAfter = 1;
	constexpr float SwallowDuration = 2.2f;

	const FVector HalfSize(3200.0, 2800.0, 2560.0);
	const FVector FlapHinge(-3160.0, 0.0, 330.0);
	const FBox MatZone(FVector(-3000.0, -400.0, -50.0), FVector(-2390.0, 400.0, 260.0));

	/** Plate of each thing, on the doormat */
	FVector GetPlate(int32 Index)
	{
		return FVector(-2640.0, -270.0 + 180.0 * Index, 16.0);
	}

	constexpr float FirstEngine = 13.0f;

	/** Shortest and longest time to move, depending on what has been brought */
	const FVector2f EngineTimes[] = { FVector2f(8.0f, 13.0f), FVector2f(7.0f, 12.0f), FVector2f(6.0f, 10.0f), FVector2f(5.0f, 8.5f) };
	const FVector2f SilenceTimes[] = { FVector2f(5.5f, 7.5f), FVector2f(6.0f, 9.0f), FVector2f(6.0f, 11.0f), FVector2f(7.0f, 13.0f) };
	static_assert(UE_ARRAY_COUNT(EngineTimes) == ASalonPuzzle::NumItems && UE_ARRAY_COUNT(SilenceTimes) == ASalonPuzzle::NumItems, "One for each step");

	/** The first ones are longer, to learn */
	constexpr float SlowCough = 1.6f;
	constexpr int32 NumSlowCoughs = 2;

	/** Time to stop after the last noise of the engine. Also covers the slow connections */
	constexpr float Mercy = 0.42f;

	/** Moving for that long, in plain sight, is enough */
	constexpr float SeeTime = 0.32f;
	constexpr float ForgetTime = 2.5f;
	constexpr double MoveSpeed = 45.0;
	constexpr double HearingDistance = 1500.0;

	/** Around the trapdoor to the den */
	constexpr double HatchSafety = 260.0;

	/** The catch: Momo jumps on his victim, stares at them, then the screen gets black */
	constexpr float RushDuration = 0.45f;
	constexpr float GrabDuration = 1.6f;
	constexpr float FadeDuration = 0.6f;
	constexpr float GrabPause = 4.0f;
	constexpr double ReturnSpeed = 900.0;

	/** Everybody can move for that long after a catch */
	constexpr float BreakTime = 9.0f;

	/** From the eyes of the victim to his head */
	constexpr double FaceDistance = 330.0;
	constexpr double FaceHeight = 200.0;

	const FLinearColor LampColor(1.0f, 0.70f, 0.42f);
	const FLinearColor AlarmColor(1.0f, 0.13f, 0.05f);

	const FLinearColor Hint(1.0f, 0.8f, 0.45f);
	const FLinearColor GoodNews(0.35f, 1.0f, 0.4f);
	const FLinearColor BadNews(1.0f, 0.25f, 0.2f);
}

ASalonPuzzle::ASalonPuzzle()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ASalonPuzzle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ASalonPuzzle, Phase);
	DOREPLIFETIME(ASalonPuzzle, Delivered);
	DOREPLIFETIME(ASalonPuzzle, Wanted);
	DOREPLIFETIME(ASalonPuzzle, Suspect);
	DOREPLIFETIME(ASalonPuzzle, Suspicion);
	DOREPLIFETIME(ASalonPuzzle, Victim);
	DOREPLIFETIME(ASalonPuzzle, GrabPlace);
	DOREPLIFETIME(ASalonPuzzle, GrabLean);
	DOREPLIFETIME(ASalonPuzzle, OldPost);
	DOREPLIFETIME(ASalonPuzzle, Post);
	DOREPLIFETIME(ASalonPuzzle, WalkStart);
	DOREPLIFETIME(ASalonPuzzle, VacuumStart);
}

// ---------------------------------------------------------------------------------------------- room

UStaticMeshComponent* ASalonPuzzle::AddMesh(const FString& MeshName, const FVector& Location, double Yaw, double Scale, bool bSolid)
{
	// Same name on every machine: the server cannot correct the place of a player who stands on something unknown
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Part%d"), Parts.Num()));
	Component->SetNetAddressable();
	Component->SetupAttachment(PuzzleRoot);
	Component->SetRelativeLocationAndRotation(Location, FRotator(0.0, Yaw, 0.0));
	Component->SetRelativeScale3D(FVector(Scale));
	Component->SetStaticMesh(ADenActor::LoadMesh(MeshName));
	Component->SetCollisionProfileName(bSolid ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	Component->RegisterComponent();
	Parts.Add(Component);
	return Component;
}

UPointLightComponent* ASalonPuzzle::AddLight(const FVector& Location, const FLinearColor& Color, float Radius)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(PuzzleRoot);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetRelativeLocation(Location);
	Light->IntensityUnits = ELightUnits::Candelas;
	Light->SetIntensity(0.0f);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(Color);
	Light->RegisterComponent();
	Lights.Add(Light);
	return Light;
}

UAudioComponent* ASalonPuzzle::AddLoop(const TCHAR* SoundName, USceneComponent* Parent, float FullDistance, float Falloff)
{
	UAudioComponent* Loop = NewObject<UAudioComponent>(this);
	Loop->SetupAttachment(Parent);
	Loop->bAutoActivate = false;
	Loop->bAllowSpatialization = true;
	Loop->bOverrideAttenuation = true;
	Loop->AttenuationOverrides.AttenuationShapeExtents = FVector(FullDistance, 0.0, 0.0);
	Loop->AttenuationOverrides.FalloffDistance = Falloff;
	if (USoundWave* Sound = AHouseAmbience::LoadSound(SoundName))
	{
		Sound->bLooping = true;
		Loop->SetSound(Sound);
	}
	Loop->RegisterComponent();
	return Loop;
}

void ASalonPuzzle::Build()
{
	using namespace FourFacingFearSalon;

	for (const FPart& Part : Layout)
	{
		const bool bGhost = FCString::Strcmp(Part.Mesh, TEXT("SalonRopes")) == 0;
		UStaticMeshComponent* Component = AddMesh(Part.Mesh, Part.Location, Part.Yaw, Part.Scale, !bGhost);
		if (FCString::Strcmp(Part.Mesh, TEXT("Chandelier")) == 0)
		{
			// Its only light would draw its arms on the ceiling
			Component->SetCastShadow(false);
		}
	}
	Flap = AddMesh(TEXT("SalonFlap"), FlapHinge, 0.0, 1.0, true);
	Vacuum = AddMesh(TEXT("SalonVacuum"), FVector(0.0, 0.0, -400.0), 0.0, 1.0, false);
	Vacuum->SetVisibility(false);

	AddLight(FVector(0.0, 0.0, 1850.0), LampColor, 5600.0f)->SetSourceRadius(140.0f);
	AddLight(FVector(2720.0, 0.0, 330.0), FLinearColor(1.0f, 0.40f, 0.12f), 3400.0f)->SetCastShadows(false);
	AddLight(FVector(-3450.0, 0.0, 180.0), FLinearColor(0.2f, 1.0f, 0.35f), 1500.0f)->SetCastShadows(false);
	AddLight(FVector(2600.0, -1800.0, 1150.0), LampColor, 2300.0f)->SetCastShadows(false);

	Momo = UMomoFigure::Create(PuzzleRoot);
	EngineLoop = AddLoop(TEXT("S_SawLoop"), Momo, 1600.0f, 9000.0f);
	EngineLoop->SetRelativeLocation(FVector(40.0, 0.0, 100.0));
	VacuumLoop = AddLoop(TEXT("S_Vacuum"), Vacuum, 250.0f, 1900.0f);

	for (int32 Index = 0; Index < 4; ++Index)
	{
		Statues.Add(UStudioFigure::Create(PuzzleRoot, FVector::ZeroVector, 0.0));
		Models.Add(nullptr);
	}
}

void ASalonPuzzle::BeginPlay()
{
	Super::BeginPlay();

	Build();

	if (HasAuthority())
	{
		using namespace FourFacingFearSalon;

		// Never in the same place from one game to the next. Only one of them is really high
		const ESalonItem High = FMath::RandBool() ? ESalonItem::Clock : ESalonItem::Box;
		int32 Climb = FMath::RandHelper(NumClimbHomes);
		for (int32 Index = 0; Index < NumItems; ++Index)
		{
			const ESalonItem Kind = static_cast<ESalonItem>(Index);
			FVector First = HighHome;
			FVector Next = HighNextHome;
			if (Kind == ESalonItem::Mouse)
			{
				First = Next = MouseHomes[FMath::RandHelper(UE_ARRAY_COUNT(MouseHomes))];
			}
			else if (Kind != High)
			{
				First = Next = ClimbHomes[Climb];
				Climb = (Climb + 1) % NumClimbHomes;
			}
			Items.Add(ASalonItem::SpawnIn(this, Kind, First, Next));
		}
	}
}

FTransform ASalonPuzzle::GetArrival(int32 Index) const
{
	const FVector Location(-2880.0 + 90.0 * (Index / 2 % 3), Index % 2 == 0 ? -110.0 : 110.0, 115.0);
	return FTransform(FRotator::ZeroRotator, Location) * GetActorTransform();
}

FTransform ASalonPuzzle::GetHatchPlace() const
{
	return FTransform(FRotator(0.0, 0.0, 0.0), FVector(-3055.0, -560.0, 0.0)) * GetActorTransform();
}

bool ASalonPuzzle::Contains(const FVector& Location) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(Location);
	return Local.X > -3900.0 && Local.X < 3400.0 && FMath::Abs(Local.Y) < 3000.0 && Local.Z > -250.0 && Local.Z < 2800.0;
}

int32 ASalonPuzzle::GetNumDelivered() const
{
	return FMath::CountBits(static_cast<uint64>(Delivered));
}

double ASalonPuzzle::GetSharedTime() const
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

bool ASalonPuzzle::GetMomoPlace(FVector& OutLocation, FVector& OutDirection, double& OutWalked) const
{
	using namespace FourFacingFearSalon;

	const FVector& From = Posts[FMath::Clamp(OldPost, 0, NumPosts - 1)].Location;
	const FVector& To = Posts[FMath::Clamp(Post, 0, NumPosts - 1)].Location;
	const double Length = FVector::Dist(From, To);
	OutWalked = FMath::Clamp((GetSharedTime() - WalkStart) * WalkSpeed, 0.0, Length);
	const bool bWalking = OutWalked < Length - 1.0;
	OutLocation = Length > 1.0 ? FMath::Lerp(From, To, OutWalked / Length) : To;

	// Towards the middle of the room when he stands somewhere
	OutDirection = bWalking ? (To - From).GetSafeNormal2D() : (FVector(-850.0, 100.0, 0.0) - To).GetSafeNormal2D();
	return bWalking;
}

void ASalonPuzzle::GetVacuumPlace(FVector& OutLocation, FVector& OutDirection) const
{
	using namespace FourFacingFearSalon;

	constexpr int32 NumPoints = UE_ARRAY_COUNT(VacuumPath);
	double Total = 0.0;
	for (int32 Index = 0; Index < NumPoints; ++Index)
	{
		Total += FVector2D::Distance(VacuumPath[Index], VacuumPath[(Index + 1) % NumPoints]);
	}

	double Distance = FMath::Fmod(FMath::Max(0.0, GetSharedTime() - VacuumStart) * VacuumSpeed, Total);
	for (int32 Index = 0; Index < NumPoints; ++Index)
	{
		const FVector2D& From = VacuumPath[Index];
		const FVector2D& To = VacuumPath[(Index + 1) % NumPoints];
		const double Length = FVector2D::Distance(From, To);
		if (Distance <= Length)
		{
			const FVector2D Place = FMath::Lerp(From, To, Distance / Length);
			OutLocation = FVector(Place.X, Place.Y, 12.0);
			OutDirection = FVector((To - From) / Length, 0.0);
			return;
		}
		Distance -= Length;
	}
	OutLocation = FVector(VacuumPath[0], 12.0);
	OutDirection = FVector::ForwardVector;
}

// ---------------------------------------------------------------------------------------------- server

TArray<AFourFacingFearCharacter*> ASalonPuzzle::GetActivePlayers() const
{
	TArray<AFourFacingFearCharacter*> Players;
	for (TActorIterator<AFourFacingFearCharacter> It(GetWorld()); It; ++It)
	{
		const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(*It);
		if (PlayerInfo && PlayerInfo->GetPlace() == EPlayerPlace::House && !It->IsHiding() && Contains(It->GetActorLocation()))
		{
			Players.Add(*It);
		}
	}
	return Players;
}

void ASalonPuzzle::TellEveryone(const FString& Text, const FLinearColor& Color) const
{
	for (const AFourFacingFearCharacter* Player : GetActivePlayers())
	{
		if (AFourFacingFearPlayerController* PlayerController = Player->GetController<AFourFacingFearPlayerController>())
		{
			PlayerController->ClientShowMessage(Text, Color);
		}
	}
}

void ASalonPuzzle::Tell(const AFourFacingFearCharacter* Player, const FString& Text) const
{
	if (AFourFacingFearPlayerController* PlayerController = Player ? Player->GetController<AFourFacingFearPlayerController>() : nullptr)
	{
		PlayerController->ClientShowMessage(Text, FourFacingFearSalon::Hint);
	}
}

void ASalonPuzzle::Open()
{
	if (HasAuthority() && Phase == ESalonPhase::Closed)
	{
		PickWanted();
		SetPhase(ESalonPhase::Engine, FourFacingFearSalon::FirstEngine);
		FTimerHandle RulesTimerHandle;
		GetWorld()->GetTimerManager().SetTimer(RulesTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			MulticastHint(TEXT("While the chainsaw runs, you can move. When it stops, DON'T."));
		}), 5.0f, false);
	}
}

void ASalonPuzzle::SetPhase(ESalonPhase NewPhase, float Duration)
{
	Phase = NewPhase;
	PhaseTime = Duration;
	if (NewPhase != ESalonPhase::Silence)
	{
		Suspect = nullptr;
		Suspicion = 0.0f;
		Suspicions.Reset();
	}
	OnRep_Phase();
	ForceNetUpdate();
}

void ASalonPuzzle::UpdatePhase(float DeltaSeconds)
{
	using namespace FourFacingFearSalon;

	if (!IsPlaying())
	{
		return;
	}

	// Waits for the players, and until Momo has finished walking
	FVector Location;
	FVector Direction;
	double Walked = 0.0;
	const bool bWalking = GetMomoPlace(Location, Direction, Walked);
	const bool bReady = !GetActivePlayers().IsEmpty() && !bWalking;
	if (Phase == ESalonPhase::Engine && !bReady && PhaseTime < 1.5f)
	{
		return;
	}

	PhaseTime -= DeltaSeconds;
	if (PhaseTime > 0.0f)
	{
		return;
	}

	const int32 NumDelivered = GetNumDelivered();
	const FVector2f& SilenceRange = SilenceTimes[FMath::Clamp(NumDelivered, 0, NumItems - 1)];
	switch (Phase)
	{
	case ESalonPhase::Engine:
		// He learns to cheat
		bFakeCough = NumSilences >= NumSlowCoughs && !bFakeCough && FMath::FRand() < 0.4f;
		SetPhase(ESalonPhase::Cough, NumSilences < NumSlowCoughs ? SlowCough : FMath::FRandRange(0.75f, 1.45f));
		break;

	case ESalonPhase::Cough:
		if (bFakeCough)
		{
			SetPhase(ESalonPhase::Engine, FMath::FRandRange(2.0f, 5.0f));
		}
		else
		{
			++NumSilences;
			bAlertGiven = false;
			SetPhase(ESalonPhase::Silence, FMath::FRandRange(SilenceRange.X, SilenceRange.Y));
		}
		break;

	case ESalonPhase::Silence:
		// Never watches twice from the same place
		SetPhase(ESalonPhase::Engine, GetEngineTime());
		MoveMomo(PickPost());
		break;

	default:
		break;
	}
}

float ASalonPuzzle::GetEngineTime() const
{
	// Shorter when they are many to look for things
	const FVector2f& Range = FourFacingFearSalon::EngineTimes[FMath::Clamp(GetNumDelivered(), 0, NumItems - 1)];
	return FMath::FRandRange(Range.X, Range.Y) * (1.08f - 0.07f * FMath::Max(0, GetActivePlayers().Num() - 1));
}

int32 ASalonPuzzle::PickPost() const
{
	using namespace FourFacingFearSalon;

	const TArray<AFourFacingFearCharacter*> Players = GetActivePlayers();
	const bool bHunts = !Players.IsEmpty() && FMath::FRand() < 0.65f;
	const FVector Prey = bHunts ? GetActorTransform().InverseTransformPosition(Players[FMath::RandHelper(Players.Num())]->GetActorLocation()) : FVector::ZeroVector;

	int32 Best = INDEX_NONE;
	double BestScore = 0.0;
	for (const int32 Next : Posts[FMath::Clamp(Post, 0, NumPosts - 1)].Next)
	{
		if (Next < 0)
		{
			break;
		}

		// Not next to the doormat at the beginning, and he does not like to go back
		if (Next == FlapPost && GetNumDelivered() == 0)
		{
			continue;
		}
		const double Score = (bHunts ? FVector::Dist2D(Posts[Next].Location, Prey) : FMath::FRandRange(0.0, 3000.0)) + (Next == LastPost ? 2500.0 : 0.0);
		if (Best == INDEX_NONE || Score < BestScore)
		{
			BestScore = Score;
			Best = Next;
		}
	}
	return Best == INDEX_NONE ? Post : Best;
}

void ASalonPuzzle::UpdateFeet()
{
	FVector Location;
	FVector Direction;
	double Walked = 0.0;
	if (bGrabs || GrabRest > 0.0f || !GetMomoPlace(Location, Direction, Walked) || Walked < 1.0)
	{
		return;
	}
	for (AFourFacingFearCharacter* Player : GetActivePlayers())
	{
		const FVector Feet = GetActorTransform().InverseTransformPosition(Player->GetActorLocation() - FVector(0.0, 0.0, Player->GetDefaultHalfHeight()));
		if (Feet.Z < 200.0 && FVector::Dist2D(Feet, Location) < FourFacingFearSalon::FootReach && !Excuses.Contains(Player))
		{
			MulticastSound(TEXT("S_Splat"), Player->GetActorLocation());
			Grab(Player);
			return;
		}
	}
}

bool ASalonPuzzle::IsSeen(const FVector& WorldLocation) const
{
	FVector Location;
	FVector Direction;
	double Walked = 0.0;
	GetMomoPlace(Location, Direction, Walked);

	const FVector Feet = GetActorTransform().TransformPosition(Location);
	const FVector Eyes = Feet + (WorldLocation - Feet).GetSafeNormal2D() * UMomoFigure::EyeForward + FVector(0.0, 0.0, UMomoFigure::EyeHeight);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByObjectType(Hit, Eyes, WorldLocation, FCollisionObjectQueryParams(ECC_WorldStatic));
}

void ASalonPuzzle::UpdateWatch(float DeltaSeconds)
{
	using namespace FourFacingFearSalon;

	for (auto It = Excuses.CreateIterator(); It; ++It)
	{
		It.Value() -= DeltaSeconds;
		if (It.Value() <= 0.0f)
		{
			It.RemoveCurrent();
		}
	}
	if (Phase != ESalonPhase::Silence || PhaseAge < Mercy)
	{
		return;
	}

	AFourFacingFearCharacter* Worst = nullptr;
	float WorstSuspicion = 0.0f;
	for (AFourFacingFearCharacter* Player : GetActivePlayers())
	{
		const FVector Chest = Player->GetActorLocation();

		// Nobody is caught while they go to save the others
		const ARescueHatch* Hatch = ARescueHatch::FindClosest(GetWorld(), Chest);
		const bool bLeaving = Hatch && FVector::Dist2D(Hatch->GetActorLocation(), Chest) < HatchSafety;
		const bool bMoves = Player->GetVelocity().Size() > MoveSpeed && !Excuses.Contains(Player) && !bLeaving;
		const bool bSeen = bMoves && (IsSeen(Chest + FVector(0.0, 0.0, 75.0)) || IsSeen(Chest));

		float& Value = Suspicions.FindOrAdd(Player);
		Value = FMath::Clamp(Value + (bSeen ? DeltaSeconds / SeeTime : -DeltaSeconds / ForgetTime), 0.0f, 1.0f);
		if (Value > WorstSuspicion)
		{
			WorstSuspicion = Value;
			Worst = Player;
		}
	}
	Suspect = Worst;
	Suspicion = WorstSuspicion;

	// One warning for each silence
	if (Suspicion > 0.25f && !bAlertGiven)
	{
		bAlertGiven = true;
		MulticastMomoSound(TEXT("S_MomoMrrp"));
		ForceNetUpdate();
	}
	if (Suspicion >= 1.0f)
	{
		Grab(Worst);
	}
}

void ASalonPuzzle::HearNoise(const FVector& WorldLocation)
{
	AFourFacingFearCharacter* Closest = nullptr;
	double BestDistance = FourFacingFearSalon::HearingDistance;
	for (AFourFacingFearCharacter* Player : GetActivePlayers())
	{
		const double Distance = FVector::Dist(Player->GetActorLocation(), WorldLocation);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Closest = Player;
		}
	}
	if (Closest && Phase == ESalonPhase::Silence)
	{
		Grab(Closest);
	}
}

void ASalonPuzzle::Grab(AFourFacingFearCharacter* Player)
{
	using namespace FourFacingFearSalon;

	// One at a time
	if (!Player || bGrabs || GrabRest > 0.0f)
	{
		return;
	}
	if (ASalonItem* Item = ASalonItem::GetHeldBy(Player))
	{
		Item->ReturnHome(nullptr);
	}

	Player->GetCharacterMovement()->StopMovementImmediately();
	if (AFourFacingFearPlayerController* PlayerController = Player->GetController<AFourFacingFearPlayerController>())
	{
		PlayerController->ClientIgnoreMoveInput(true);
	}
	PlanGrab(*Player);
	Victim = Player;
	GrabTime = 0.0f;
	bGrabs = true;
	bTaken = false;

	// The others can move again at once
	if (IsPlaying())
	{
		SetPhase(ESalonPhase::Engine, FMath::Max(BreakTime, GetEngineTime()));
	}
	ForceNetUpdate();
}

void ASalonPuzzle::PlanGrab(const AFourFacingFearCharacter& Player)
{
	using namespace FourFacingFearSalon;

	const FVector Eyes = GetActorTransform().InverseTransformPosition(Player.GetPawnViewLocation());

	// He bends until his head has the right height
	const FVector2D Head(UMomoFigure::HeadForward, UMomoFigure::HeadHeight);
	const double Reach = Head.Size();
	const double Angle = FMath::Acos(FMath::Clamp((Eyes.Z + FaceHeight) / Reach, 0.1, 0.94));
	GrabLean = static_cast<float>(FMath::RadiansToDegrees(Angle - FMath::Atan2(Head.X, Head.Y)));
	const double Distance = FaceDistance + Reach * FMath::Sin(Angle);

	// From where he is, or from the closest side where nothing hides him
	FVector Place;
	FVector Direction;
	double Walked = 0.0;
	GetMomoPlace(Place, Direction, Walked);
	FVector Side = (Place - Eyes).GetSafeNormal2D();
	if (Side.IsNearlyZero())
	{
		Side = FVector::ForwardVector;
	}
	GrabPlace = FVector(Eyes.X, Eyes.Y, 0.0) + Side * Distance;

	constexpr int32 NumSides = 16;
	for (int32 Index = 0; Index < NumSides; ++Index)
	{
		const double Turn = 360.0 / NumSides * ((Index + 1) / 2) * (Index % 2 == 0 ? 1.0 : -1.0);
		const FVector Tried = Side.RotateAngleAxis(Turn, FVector::UpVector);
		const FVector Feet = FVector(Eyes.X, Eyes.Y, 0.0) + Tried * Distance;
		const FVector Face = Eyes + Tried * FaceDistance + FVector(0.0, 0.0, FaceHeight);
		FHitResult Hit;
		if (FMath::Abs(Feet.X) < HalfSize.X - 300.0 && FMath::Abs(Feet.Y) < HalfSize.Y - 300.0
			&& !GetWorld()->LineTraceSingleByObjectType(Hit, GetActorTransform().TransformPosition(Eyes), GetActorTransform().TransformPosition(Face), FCollisionObjectQueryParams(ECC_WorldStatic)))
		{
			GrabPlace = Feet;
			return;
		}
	}
}

void ASalonPuzzle::UpdateGrab(float DeltaSeconds)
{
	using namespace FourFacingFearSalon;

	GrabRest = FMath::Max(0.0f, GrabRest - DeltaSeconds);
	if (!bGrabs)
	{
		return;
	}

	GrabTime += DeltaSeconds;
	const bool bHere = IsValid(Victim);
	if (bHere && !bTaken && GrabTime >= GrabDuration)
	{
		bTaken = true;
		if (UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld()))
		{
			Captivity->TakePlayer(Victim, TEXT("YOU HAVE BEEN TAKEN."));
		}
	}

	// He stays there until the screen is black
	if (!bHere || GrabTime >= GrabDuration + FadeDuration)
	{
		if (AFourFacingFearPlayerController* PlayerController = bHere ? Victim->GetController<AFourFacingFearPlayerController>() : nullptr)
		{
			PlayerController->ClientIgnoreMoveInput(false);
		}
		bGrabs = false;
		Victim = nullptr;
		GrabRest = GrabPause;
		ForceNetUpdate();
	}
}

void ASalonPuzzle::MoveMomo(int32 NewPost)
{
	// Still on his way: he finishes first
	FVector Location;
	FVector Direction;
	double Walked = 0.0;
	if (NewPost == Post || GetMomoPlace(Location, Direction, Walked))
	{
		return;
	}
	LastPost = Post;
	OldPost = Post;
	Post = NewPost;
	WalkStart = GetSharedTime() + 0.9;
	ForceNetUpdate();
}

void ASalonPuzzle::TryDeliver(ASalonItem* Item)
{
	const FVector Local = GetActorTransform().InverseTransformPosition(Item->GetActorLocation());
	if (!IsPlaying() || !FourFacingFearSalon::MatZone.IsInside(Local))
	{
		return;
	}
	if (Item->GetKind() == Wanted)
	{
		AcceptItem(Item);
	}
	else if (RefusalTime <= 0.0f && Item->GetHolder())
	{
		RefusalTime = 5.0f;
		Tell(Item->GetHolder(), TEXT("NOT THIS ONE YET!"));
	}
}

void ASalonPuzzle::PickWanted()
{
	TArray<ESalonItem> Missing;
	for (int32 Index = 0; Index < NumItems; ++Index)
	{
		if (!IsDelivered(static_cast<ESalonItem>(Index)))
		{
			Missing.Add(static_cast<ESalonItem>(Index));
		}
	}
	Wanted = Missing.IsEmpty() ? ESalonItem::Count : Missing[FMath::RandHelper(Missing.Num())];
}

void ASalonPuzzle::AcceptItem(ASalonItem* Item)
{
	using namespace FourFacingFearSalon;

	const int32 Index = static_cast<int32>(Item->GetKind());
	Delivered |= 1 << Index;
	Item->Deliver(GetActorTransform().TransformPosition(GetPlate(Index)));
	MulticastSound(TEXT("S_Tada"), Item->GetActorLocation());
	PickWanted();

	const int32 NumDelivered = GetNumDelivered();
	if (NumDelivered >= NumItems)
	{
		TellEveryone(TEXT("THE CAT FLAP IS OPEN. RUN!"), GoodNews);
		SetPhase(ESalonPhase::Escape, 0.0f);
		MulticastMomoSound(TEXT("S_MomoAttack"));
		VacuumStart = -1.0;
		return;
	}

	TellEveryone(FString::Printf(TEXT("%d / %d!"), NumDelivered, NumItems), GoodNews);
	MulticastMomoSound(TEXT("S_MomoMrrp"));
	if (NumDelivered == VacuumAfter)
	{
		VacuumStart = GetSharedTime() + 4.0;
		MulticastHint(TEXT("Someone has started the vacuum cleaner. It never stops."));
	}

	// Nobody stays under his feet in silence
	if (Phase != ESalonPhase::Engine)
	{
		SetPhase(ESalonPhase::Engine, GetEngineTime());
		MoveMomo(PickPost());
	}
	ForceNetUpdate();
}

void ASalonPuzzle::Skip()
{
	if (!HasAuthority() || !IsPlaying())
	{
		return;
	}
	for (ASalonItem* Item : Items)
	{
		if (Item && Item->GetKind() == Wanted)
		{
			AcceptItem(Item);
			return;
		}
	}
}

void ASalonPuzzle::UpdateVacuum(float DeltaSeconds)
{
	using namespace FourFacingFearSalon;

	VacuumRest = FMath::Max(0.0f, VacuumRest - DeltaSeconds);
	const bool bThere = VacuumStart >= 0.0 && GetSharedTime() >= VacuumStart;
	FVector Location;
	FVector Direction;
	GetVacuumPlace(Location, Direction);

	if (SwallowTime > 0.0f)
	{
		SwallowTime -= DeltaSeconds;
		AFourFacingFearCharacter* Player = Swallowed.Get();
		if (SwallowTime <= 0.0f || !bThere)
		{
			SwallowTime = 0.0f;
			Swallowed = nullptr;
			VacuumRest = 1.5f;

			// They may have come out by themselves, or be with the boar
			if (Player && Player->IsHiding() && Contains(Player->GetActorLocation()))
			{
				const FVector Out = GetActorTransform().TransformPosition(Location + FVector(0.0, 0.0, 210.0));
				Player->StopHiding(false);
				Player->TeleportTo(Out, Player->GetActorRotation(), false, true);
				Player->LaunchCharacter(GetActorTransform().TransformVectorNoScale(-Direction) * 420.0 + FVector(0.0, 0.0, 620.0), true, true);
				Excuses.Add(Player, 2.5f);
				MulticastSound(TEXT("S_Pop"), Out);
				MulticastSound(TEXT("S_Burp"), Out);
			}
		}
		return;
	}
	if (!bThere || VacuumRest > 0.0f)
	{
		return;
	}

	for (AFourFacingFearCharacter* Player : GetActivePlayers())
	{
		const FVector Feet = GetActorTransform().InverseTransformPosition(Player->GetActorLocation() - FVector(0.0, 0.0, Player->GetDefaultHalfHeight()));
		if (Player != Victim && Feet.Z < 80.0 && FVector::Dist2D(Feet, Location) < VacuumReach)
		{
			if (ASalonItem* Item = ASalonItem::GetHeldBy(Player))
			{
				Item->Release(false);
			}
			Swallowed = Player;
			SwallowTime = SwallowDuration;
			Player->StartHiding(FVector::ZeroVector, FVector::ZeroVector);
			Tell(Player, TEXT("SWALLOWED BY THE VACUUM CLEANER."));
			MulticastSound(TEXT("S_Slurp"), Player->GetActorLocation());
			return;
		}
	}
}

void ASalonPuzzle::UpdateEnd(float DeltaSeconds)
{
	UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	if (Phase != ESalonPhase::Escape || !Captivity)
	{
		return;
	}

	// He comes too, once he has finished walking
	MoveMomo(FourFacingFearSalon::FlapPost);

	// Everybody goes through the flap
	const TArray<AFourFacingFearCharacter*> Players = Captivity->GetPlayers(EPlayerPlace::House);
	bool bAllOut = !Players.IsEmpty();
	for (const AFourFacingFearCharacter* Player : Players)
	{
		bAllOut &= Contains(Player->GetActorLocation()) && GetActorTransform().InverseTransformPosition(Player->GetActorLocation()).X < -3230.0;
	}
	EndTime = bAllOut ? EndTime + DeltaSeconds : 0.0f;
	if (EndTime < 0.4f)
	{
		return;
	}

	// Nobody leaves without the others
	if (Captivity->IsAnyoneHeld())
	{
		EndTime = 0.0f;
		Captivity->StartRescue();
	}
	else if (Captivity->GetPlayers(EPlayerPlace::Attic).IsEmpty() && !IsSolved())
	{
		Solve();
		if (AFourFacingFearGameMode* GameMode = GetWorld()->GetAuthGameMode<AFourFacingFearGameMode>())
		{
			GameMode->NotifyEscaped();
		}
	}
}

// ---------------------------------------------------------------------------------------------- every machine

bool ASalonPuzzle::IsLocalPlayerHere() const
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	return Pawn && Contains(Pawn->GetActorLocation()) && AFourFacingFearPlayerState::GetLocalPlace(GetWorld()) == EPlayerPlace::House;
}

void ASalonPuzzle::OnRep_Phase()
{
	const ESalonPhase NewPhase = Phase;
	PhaseAge = 0.0f;
	++PoseSeed;
	if (!HasActorBegunPlay() || !IsLocalPlayerHere())
	{
		return;
	}

	// Heard by everybody in the room: the whole game depends on it
	const TCHAR* Name = nullptr;
	switch (NewPhase)
	{
	case ESalonPhase::Engine: Name = TEXT("S_SawStart"); break;
	case ESalonPhase::Cough: Name = TEXT("S_SawCough"); break;
	case ESalonPhase::Silence: Name = TEXT("S_SawStop"); break;
	default: break;
	}
	if (USoundWave* Sound = Name ? AHouseAmbience::LoadSound(Name) : nullptr)
	{
		if (IsValid(Cue))
		{
			Cue->FadeOut(0.06f, 0.0f);
		}
		Cue = UGameplayStatics::SpawnSound2D(this, Sound, NewPhase == ESalonPhase::Engine ? 0.22f : 0.38f, FMath::FRandRange(0.88f, 1.12f));
	}
}

void ASalonPuzzle::MulticastSound_Implementation(const FString& SoundName, FVector_NetQuantize Location)
{
	AHouseAmbience::PlayWorldSound(this, *SoundName, Location, 1.0f);
}

void ASalonPuzzle::MulticastMomoSound_Implementation(const FString& SoundName)
{
	USoundWave* Sound = IsLocalPlayerHere() ? AHouseAmbience::LoadSound(*SoundName) : nullptr;
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound, 0.5f);
	}
}

void ASalonPuzzle::MulticastHint_Implementation(const FString& Text)
{
	AFourFacingFearPlayerController* PlayerController = Cast<AFourFacingFearPlayerController>(GetWorld()->GetFirstPlayerController());
	if (PlayerController && IsLocalPlayerHere())
	{
		PlayerController->ShowSubtitle(Text);
	}
}

void ASalonPuzzle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Phase == ESalonPhase::Closed || !Momo)
	{
		return;
	}
	PhaseAge += DeltaSeconds;
	RefusalTime = FMath::Max(0.0f, RefusalTime - DeltaSeconds);

	if (HasAuthority())
	{
		UpdatePhase(DeltaSeconds);
		UpdateWatch(DeltaSeconds);
		UpdateFeet();
		UpdateGrab(DeltaSeconds);
		UpdateVacuum(DeltaSeconds);
		UpdateEnd(DeltaSeconds);
	}

	UpdateMomo(DeltaSeconds);
	UpdateSounds(DeltaSeconds);
	UpdateLights(DeltaSeconds);
	UpdateStatues(DeltaSeconds);

	const bool bVacuum = VacuumStart >= 0.0 && GetSharedTime() >= VacuumStart;
	Vacuum->SetVisibility(bVacuum);
	if (bVacuum)
	{
		FVector Location;
		FVector Direction;
		GetVacuumPlace(Location, Direction);
		Vacuum->SetRelativeLocationAndRotation(Location, FMath::RInterpTo(Vacuum->GetRelativeRotation(), Direction.Rotation(), DeltaSeconds, 5.0f));
	}

	// Opens towards the outside
	const float FlapGoal = Phase == ESalonPhase::Escape ? 1.0f : 0.0f;
	if (!FMath::IsNearlyEqual(FlapAngle, FlapGoal))
	{
		FlapAngle = FMath::FInterpConstantTo(FlapAngle, FlapGoal, DeltaSeconds, 1.4f);
		Flap->SetRelativeRotation(FRotator(-88.0f * FlapAngle, 0.0f, 0.0f));
		Flap->SetCollisionProfileName(FlapAngle > 0.5f ? UCollisionProfile::NoCollision_ProfileName : UCollisionProfile::BlockAll_ProfileName);
	}
}

void ASalonPuzzle::UpdateMomo(float DeltaSeconds)
{
	FVector Location;
	FVector Direction;
	FMomoMood Mood;
	Mood.bWalking = GetMomoPlace(Location, Direction, Mood.Walked);
	Mood.bEngine = Phase != ESalonPhase::Silence;
	Mood.bWatching = Phase == ESalonPhase::Silence;
	Mood.Alert = Suspicion;

	if (Mood.bWatching)
	{
		if (Suspect && Suspicion > 0.1f)
		{
			Mood.LookAt = Suspect->GetActorLocation();
		}
		else
		{
			// Searches the room from one side to the other
			const double Angle = 62.0 * FMath::Sin(PhaseAge * 0.95 + PoseSeed);
			const double Distance = 2300.0 + 900.0 * FMath::Sin(PhaseAge * 1.7 + PoseSeed * 2.0);
			Mood.LookAt = GetActorTransform().TransformPosition(Location + Direction.RotateAngleAxis(Angle, FVector::UpVector) * Distance);
		}
	}

	UpdateRush(DeltaSeconds, Location, Direction, Mood);

	const FRotator Goal = Direction.Rotation();
	Momo->SetRelativeLocationAndRotation(Location, FMath::RInterpTo(Momo->GetRelativeRotation(), Goal, DeltaSeconds, bRushing ? 14.0f : 2.2f));
	Momo->Animate(DeltaSeconds, Mood);

	// The victim cannot look away
	if (bRushing && Victim->IsLocallyControlled() && IsLocalPlayerHere())
	{
		if (AController* Eyes = Victim->GetController())
		{
			const FRotator Look = (Momo->GetHeadLocation() - Victim->GetPawnViewLocation()).Rotation();
			const FRotator Shake(FMath::FRandRange(-1.0, 1.0) * Mood.Attack, FMath::FRandRange(-1.0, 1.0) * Mood.Attack, 0.0);
			Eyes->SetControlRotation(FMath::RInterpTo(Eyes->GetControlRotation(), Look + Shake, DeltaSeconds, 11.0f));
		}
	}

	// The whole room hears his steps
	const int32 Step = FMath::FloorToInt32(Mood.Walked / UMomoFigure::StepLength);
	if (Step != NumSteps)
	{
		NumSteps = Step;
		if (Mood.bWalking && IsLocalPlayerHere())
		{
			if (USoundWave* Sound = AHouseAmbience::LoadSound(TEXT("S_GiantStep")))
			{
				const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
				const double Distance = FVector::Dist2D(PlayerController->GetPawn()->GetActorLocation(), Momo->GetComponentLocation());
				UGameplayStatics::PlaySound2D(this, Sound, static_cast<float>(FMath::GetMappedRangeValueClamped(FVector2D(500.0, 4500.0), FVector2D(0.7, 0.25), Distance)), FMath::FRandRange(0.9f, 1.05f));
			}
		}
	}
}

void ASalonPuzzle::UpdateRush(float DeltaSeconds, FVector& InOutLocation, FVector& InOutDirection, FMomoMood& InOutMood)
{
	using namespace FourFacingFearSalon;

	const bool bCatches = IsValid(Victim);
	RushAge += DeltaSeconds;
	if (bCatches != bRushing)
	{
		bRushing = bCatches;
		RushAge = 0.0f;
		RushFrom = Momo->GetRelativeLocation();
		ReturnDuration = bCatches ? 0.0f : FMath::Max(0.8f, static_cast<float>(FVector::Dist2D(RushFrom, InOutLocation) / ReturnSpeed));
		USoundWave* Sound = bCatches && IsLocalPlayerHere() ? AHouseAmbience::LoadSound(TEXT("S_MomoAttack")) : nullptr;
		if (Sound)
		{
			UGameplayStatics::PlaySound2D(this, Sound, Victim->IsLocallyControlled() ? 1.0f : 0.45f);
		}
	}

	if (bRushing)
	{
		const float Rush = FMath::Clamp(RushAge / RushDuration, 0.02f, 1.0f);
		InOutLocation = FMath::Lerp(RushFrom, GrabPlace, static_cast<double>(Rush * Rush));
		InOutDirection = (GetActorTransform().InverseTransformPosition(Victim->GetActorLocation()) - InOutLocation).GetSafeNormal2D();
		InOutMood.bEngine = true;
		InOutMood.bWatching = true;
		InOutMood.bWalking = false;
		InOutMood.LookAt = Victim->GetPawnViewLocation();
		InOutMood.Alert = 1.0f;
		InOutMood.Attack = Rush;
		InOutMood.Lean = GrabLean * Rush * Rush;
	}
	else if (RushAge < ReturnDuration)
	{
		const FVector Way = InOutLocation - RushFrom;
		const double Alpha = FMath::SmoothStep(0.0, 1.0, static_cast<double>(RushAge / ReturnDuration));
		InOutLocation = RushFrom + Way * Alpha;
		InOutMood.bWalking = Way.Size2D() > 50.0;
		InOutMood.Walked = Way.Size2D() * Alpha;
		if (InOutMood.bWalking)
		{
			InOutDirection = Way.GetSafeNormal2D();
		}
	}
}

void ASalonPuzzle::UpdateSounds(float DeltaSeconds)
{
	const auto Keep = [](UAudioComponent* Loop, bool bPlaying)
	{
		if (Loop && Loop->GetSound() && Loop->IsPlaying() != bPlaying)
		{
			if (bPlaying)
			{
				Loop->Play();
			}
			else
			{
				Loop->Stop();
			}
		}
	};
	const bool bHere = IsLocalPlayerHere();
	const bool bRuns = Phase == ESalonPhase::Engine || Phase == ESalonPhase::Escape;
	Keep(EngineLoop, bHere && (bRushing || (bRuns && PhaseAge > 0.35f)));

	// Idles, hesitates, and gets angry for no reason
	ThrottleTime -= DeltaSeconds;
	if (ThrottleTime <= 0.0f)
	{
		const float Luck = FMath::FRand();
		if (Luck < 0.2f)
		{
			ThrottleGoal = FMath::FRandRange(1.35f, 1.9f);
			ThrottleTime = FMath::FRandRange(0.2f, 0.9f);
		}
		else if (Luck < 0.4f)
		{
			ThrottleGoal = FMath::FRandRange(0.68f, 0.8f);
			ThrottleTime = FMath::FRandRange(0.25f, 0.8f);
		}
		else
		{
			ThrottleGoal = FMath::FRandRange(0.86f, 1.12f);
			ThrottleTime = FMath::FRandRange(0.5f, 3.2f);
		}
	}
	if (bRushing)
	{
		ThrottleGoal = 2.0f;
		ThrottleTime = 0.3f;
	}
	Throttle = FMath::FInterpTo(Throttle, ThrottleGoal, DeltaSeconds, bRushing ? 9.0f : 4.5f);
	if (EngineLoop && EngineLoop->IsPlaying())
	{
		EngineLoop->SetPitchMultiplier(Throttle);
		EngineLoop->SetVolumeMultiplier(FMath::Clamp(0.12f + 0.2f * Throttle, 0.15f, 0.5f) * (bRushing ? 1.5f : 1.0f));
	}
	Keep(VacuumLoop, bHere && Vacuum->IsVisible());
	VacuumLoop->SetVolumeMultiplier(0.6f);
}

void ASalonPuzzle::UpdateLights(float DeltaSeconds)
{
	const float Time = GetWorld()->GetTimeSeconds();
	const float Fire = 0.8f + 0.2f * FMath::PerlinNoise1D(Time * 5.0f) + 0.08f * FMath::PerlinNoise1D(Time * 13.0f);

	// Can be read without looking at anything: warm and bright to move, red and dark to stay still
	const bool bCaught = bRushing && Victim && Victim->IsLocallyControlled();
	const float AlarmGoal = Phase == ESalonPhase::Silence || bCaught ? 1.0f : (Phase == ESalonPhase::Cough ? 0.3f + 0.25f * FMath::Sin(Time * 14.0f) : 0.0f);
	Alarm = FMath::FInterpTo(Alarm, AlarmGoal, DeltaSeconds, 9.0f);
	Lights[0]->SetLightColor(FMath::Lerp(FourFacingFearSalon::LampColor, FourFacingFearSalon::AlarmColor, Alarm));
	Lights[0]->SetIntensity(850.0f * FMath::Lerp(1.0f, 0.5f, Alarm) * LampMultiplier);

	// Not a lamp, but the dark must stay dark
	Lights[1]->SetIntensity(330.0f * Fire * FMath::Clamp(LampMultiplier * 2.0f, 0.0f, 1.0f));
	Lights[2]->SetIntensity(Phase == ESalonPhase::Escape ? 30.0f : 0.0f);

	// The long climb is far from the chandelier
	Lights[3]->SetIntensity(70.0f * FMath::Lerp(1.0f, 0.5f, Alarm) * LampMultiplier);
	Lights[3]->SetLightColor(FMath::Lerp(FourFacingFearSalon::LampColor, FourFacingFearSalon::AlarmColor, Alarm));
}

void ASalonPuzzle::HideStatues()
{
	for (int32 Index = 0; Index < Statues.Num(); ++Index)
	{
		if (Models[Index])
		{
			if (IsValid(Models[Index]))
			{
				Models[Index]->SetBodyShown(true);
			}
			Models[Index] = nullptr;
			Statues[Index]->Hide();
		}
	}
}

void ASalonPuzzle::UpdateStatues(float DeltaSeconds)
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (Phase != ESalonPhase::Silence || PhaseAge < 0.35f || !GameState)
	{
		HideStatues();
		return;
	}

	for (int32 Index = 0; Index < Statues.Num(); ++Index)
	{
		AFourFacingFearCharacter* Player = GameState->PlayerArray.IsValidIndex(Index) ? Cast<AFourFacingFearCharacter>(GameState->PlayerArray[Index]->GetPawn()) : nullptr;
		const bool bStill = Player && !Player->IsLocallyControlled() && !Player->IsHiding() && Contains(Player->GetActorLocation()) && Player->GetVelocity().Size() < FourFacingFearSalon::MoveSpeed;
		if (Models[Index] && (Models[Index] != Player || !bStill))
		{
			if (IsValid(Models[Index]))
			{
				Models[Index]->SetBodyShown(true);
			}
			Models[Index] = nullptr;
			Statues[Index]->Hide();
		}
		if (!bStill)
		{
			continue;
		}

		if (!Models[Index])
		{
			// Any pose but the normal one, and never the same twice in a row
			Models[Index] = Player;
			Player->SetBodyShown(false);
			const int32 NumPoses = static_cast<int32>(EStudioPose::Count) - 1;
			Statues[Index]->Set(EStudioKind::Player, static_cast<EStudioPose>(1 + (PoseSeed + Index * 2) % NumPoses), EStudioProp::None, FPlayerLook::Of(Player), true);
		}
		const FVector Feet = Player->GetActorLocation() - FVector(0.0, 0.0, Player->GetDefaultHalfHeight());
		Statues[Index]->SetWorldLocationAndRotation(Feet, FRotator(0.0, Player->GetActorRotation().Yaw, 0.0));
	}
}
