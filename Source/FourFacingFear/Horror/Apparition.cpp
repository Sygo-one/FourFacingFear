// Four Facing Fear

#include "Apparition.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "FourFacingFear.h"
#include "HouseAmbience.h"
#include "GameFramework/PlayerController.h"

namespace FourFacingFearApparition
{
	const TCHAR* const BodyMesh = TEXT("/Game/Monster/SM_MonsterBody.SM_MonsterBody");
	const TCHAR* const HeadMesh = TEXT("/Game/Monster/SM_MonsterHead.SM_MonsterHead");
	const TCHAR* const ArmMesh = TEXT("/Game/Monster/SM_MonsterArm.SM_MonsterArm");

	const TCHAR* const MomoBodyMesh = TEXT("/Game/Momo/SM_MomoBody.SM_MomoBody");
	const TCHAR* const MomoHeadMesh = TEXT("/Game/Momo/SM_MomoHead.SM_MomoHead");
	const TCHAR* const MomoArmsMesh = TEXT("/Game/Momo/SM_MomoArms.SM_MomoArms");
	const TCHAR* const ChainsawMesh = TEXT("/Game/Den/SM_Chainsaw.SM_Chainsaw");

	/** Between the shoulders of Momo: his arms turn around it */
	const FVector MomoShoulders(4.0, 0.0, 124.0);
	const FVector MomoNeck(4.0, 0.0, 138.0);
	const FVector MomoHead(8.0, 0.0, 157.0);

	/** Place of the chainsaw in his paws, from the shoulders. Same values as in RawMesh/Sculpt/momo.py, with Y the other way */
	const FVector ChainsawLocation(43.0, -2.0, -31.0);
	const FVector ChainsawBlade(0.4212, -0.7421, 0.5215);
	const FVector ChainsawTop(-0.2574, 0.4535, 0.8533);

	/** Momo is too big to come as close as the monster */
	constexpr float MomoFaceDistance = 72.0f;

	/** Between the eyes and the mouth */
	FVector GetFaceCenter(EApparitionFigure Figure)
	{
		return Figure == EApparitionFigure::Momo ? FVector(18.0, 0.0, 158.0) : FVector(7.0, 0.0, 178.0);
	}

	UStaticMesh* LoadMesh(const TCHAR* Path)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Path);
		if (!Mesh)
		{
			UE_LOG(LogFourFacingFear, Warning, TEXT("Missing mesh: %s. Run Tools/SetupProject.bat"), Path);
		}
		return Mesh;
	}
}

AApparition::AApparition()
{
	PrimaryActorTick.bCanEverTick = true;

	FigureRoot = CreateDefaultSubobject<USceneComponent>(TEXT("FigureRoot"));
	SetRootComponent(FigureRoot);

	Neck = CreateDefaultSubobject<USceneComponent>(TEXT("Neck"));
	Neck->SetupAttachment(FigureRoot);
	Neck->SetRelativeLocation(FVector(0.0, 0.0, 158.0));

	Body = AddPart(TEXT("Body"), FigureRoot, FVector::ZeroVector);
	Head = AddPart(TEXT("Head"), Neck, FVector(7.0, 0.0, 28.0));
	LeftArm = AddPart(TEXT("LeftArm"), FigureRoot, FVector(-4.0, -20.5, 149.0));
	RightArm = AddPart(TEXT("RightArm"), FigureRoot, FVector(-4.0, 20.5, 149.0));
	RightArm->SetRelativeScale3D(FVector(1.0, -1.0, 1.0));

	Chainsaw = AddPart(TEXT("Chainsaw"), LeftArm, FourFacingFearApparition::ChainsawLocation);

	// Lit from below
	FaceLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FaceLight"));
	FaceLight->SetupAttachment(FigureRoot);
	FaceLight->SetRelativeLocation(FVector(45.0, 0.0, 150.0));
	FaceLight->IntensityUnits = ELightUnits::Candelas;
	FaceLight->SetIntensity(1.0f);
	FaceLight->SetAttenuationRadius(200.0f);
	FaceLight->SetCastShadows(false);
}

UStaticMeshComponent* AApparition::AddPart(FName PartName, USceneComponent* Parent, const FVector& Location)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
	Part->SetupAttachment(Parent);
	Part->SetRelativeLocation(Location);
	Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	return Part;
}

void AApparition::LoadAssets(TArray<TObjectPtr<UObject>>& OutAssets)
{
	using namespace FourFacingFearApparition;

	for (const TCHAR* Path : { BodyMesh, HeadMesh, ArmMesh, MomoBodyMesh, MomoHeadMesh, MomoArmsMesh, ChainsawMesh })
	{
		if (UStaticMesh* Mesh = LoadMesh(Path))
		{
			OutAssets.Add(Mesh);
		}
	}
}

AApparition* AApparition::Spawn(UWorld* World, EApparitionFigure NewFigure, const FVector& Location, const FRotator& Rotation)
{
	const FTransform Transform(Rotation, Location);
	AApparition* Apparition = World->SpawnActorDeferred<AApparition>(AApparition::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Apparition)
	{
		Apparition->Figure = NewFigure;
		Apparition->FinishSpawning(Transform);
	}
	return Apparition;
}

USoundWave* AApparition::LoadAttackSound(EApparitionFigure OfFigure)
{
	return AHouseAmbience::LoadSound(OfFigure == EApparitionFigure::Momo ? TEXT("S_MomoAttack") : TEXT("S_Stinger"));
}

double AApparition::GetFaceHeight(EApparitionFigure OfFigure)
{
	return FourFacingFearApparition::GetFaceCenter(OfFigure).Z;
}

void AApparition::BeginPlay()
{
	Super::BeginPlay();

	using namespace FourFacingFearApparition;

	if (Figure == EApparitionFigure::Momo)
	{
		Body->SetStaticMesh(LoadMesh(MomoBodyMesh));
		Head->SetStaticMesh(LoadMesh(MomoHeadMesh));
		LeftArm->SetStaticMesh(LoadMesh(MomoArmsMesh));
		Chainsaw->SetStaticMesh(LoadMesh(ChainsawMesh));

		Neck->SetRelativeLocation(MomoNeck);
		Head->SetRelativeLocation(MomoHead - MomoNeck);
		LeftArm->SetRelativeLocation(MomoShoulders);
		Chainsaw->SetRelativeRotation(FRotationMatrix::MakeFromXZ(ChainsawBlade, ChainsawTop).Rotator());
		FaceLight->SetRelativeLocation(FVector(78.0, 14.0, 138.0));
		FaceDistance = MomoFaceDistance;
	}
	else
	{
		Body->SetStaticMesh(LoadMesh(BodyMesh));
		Head->SetStaticMesh(LoadMesh(HeadMesh));
		LeftArm->SetStaticMesh(LoadMesh(ArmMesh));
		RightArm->SetStaticMesh(LoadMesh(ArmMesh));
	}

	StartTransform = GetActorTransform();
	UpdatePose();
}

void AApparition::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;

	TimeToNextJerk -= DeltaSeconds;
	if (TimeToNextJerk <= 0.0f)
	{
		TimeToNextJerk = FMath::FRandRange(0.03f, 0.07f);
		HeadJerk = FRotator(FMath::FRandRange(-5.0f, 5.0f), FMath::FRandRange(-7.0f, 7.0f), FMath::FRandRange(-9.0f, 9.0f));
		ArmJerk = FMath::FRandRange(-5.0f, 5.0f);
	}

	UpdatePose();
}

void AApparition::UpdatePose()
{
	// Gets faster on the way, but the first frames must already move
	const float Lunge = FMath::Pow(FMath::Clamp(Age / LungeDuration, 0.0f, 1.0f), 1.3f);

	// Ends up in front of the camera, wherever the player looks
	if (const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController())
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);

		const FVector ViewDirection = ViewRotation.Vector();
		const FQuat EndRotation = (-ViewDirection).ToOrientationQuat();
		const FVector EndLocation = ViewLocation + ViewDirection * FaceDistance - EndRotation.RotateVector(FourFacingFearApparition::GetFaceCenter(Figure));

		SetActorLocationAndRotation(FMath::Lerp(StartTransform.GetLocation(), EndLocation, Lunge),
			FQuat::Slerp(StartTransform.GetRotation(), EndRotation, Lunge));
	}

	if (Figure == EApparitionFigure::Momo)
	{
		UpdateMomoPose(Lunge);
		return;
	}

	// The head starts on one side
	const float Shake = FMath::Lerp(0.5f, 1.0f, Lunge);
	Neck->SetRelativeRotation(FRotator(0.0f, 0.0f, FMath::Lerp(16.0f, -8.0f, Lunge)) + HeadJerk * Shake);

	// The jaw drops during the lunge
	Head->SetRelativeScale3D(FVector(1.0f, 1.0f, FMath::Lerp(0.85f, 1.1f, Lunge)));

	// The arms go from hanging down to grabbing the player
	const float ArmPitch = FMath::Lerp(-75.0f, 20.0f, Lunge) + ArmJerk * Shake;
	LeftArm->SetRelativeRotation(FRotator(ArmPitch, -4.0f, 0.0f));
	RightArm->SetRelativeRotation(FRotator(ArmPitch, 4.0f, 0.0f));
}

void AApparition::UpdateMomoPose(float Lunge)
{
	// Tilts his head like a curious cat, then stares. He never blinks
	Neck->SetRelativeRotation(FRotator(FMath::Lerp(0.0f, -4.0f, Lunge), 0.0f, FMath::Lerp(24.0f, -5.0f, Lunge)) + HeadJerk * 0.35f);

	// The chainsaw goes up next to his face, and shakes everything
	const float ArmPitch = FMath::Lerp(-6.0f, 42.0f, Lunge) + FMath::FRandRange(-1.3f, 1.3f);
	LeftArm->SetRelativeRotation(FRotator(ArmPitch, ArmJerk * 0.4f, FMath::FRandRange(-0.8f, 0.8f)));
	Chainsaw->SetRelativeLocation(FourFacingFearApparition::ChainsawLocation + FMath::VRand() * 0.45);
	Body->SetRelativeLocation(FMath::VRand() * 0.25);
}

float AApparition::GetFlashlightMultiplier() const
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!PlayerController)
	{
		return 1.0f;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);

	// The light on the face depends on the square of the distance
	const double Distance = FVector::Dist(ViewLocation, GetActorTransform().TransformPosition(FourFacingFearApparition::GetFaceCenter(Figure)));
	return static_cast<float>(FMath::Clamp(FMath::Square(Distance / 170.0), 0.1, 1.0));
}
