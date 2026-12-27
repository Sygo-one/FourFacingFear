// Four Facing Fear

#include "Apparition.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AApparition::AApparition()
{
	PrimaryActorTick.bCanEverTick = true;

	FigureRoot = CreateDefaultSubobject<USceneComponent>(TEXT("FigureRoot"));
	SetRootComponent(FigureRoot);

	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(FigureRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	// Tall and thin, with arms that are too long
	DarkParts.Add(AddPart(TEXT("Robe"), Cone.Object, FVector(0.0f, 0.0f, 85.0f), FVector(55.0f, 60.0f, 170.0f)));
	DarkParts.Add(AddPart(TEXT("Shoulders"), Sphere.Object, FVector(0.0f, 0.0f, 150.0f), FVector(24.0f, 48.0f, 26.0f)));
	DarkParts.Add(AddPart(TEXT("LeftArm"), Cylinder.Object, FVector(8.0f, -26.0f, 100.0f), FVector(6.0f, 6.0f, 110.0f), FRotator(8.0f, 0.0f, 0.0f)));
	DarkParts.Add(AddPart(TEXT("RightArm"), Cylinder.Object, FVector(8.0f, 26.0f, 100.0f), FVector(6.0f, 6.0f, 110.0f), FRotator(8.0f, 0.0f, 0.0f)));
	DarkParts.Add(AddPart(TEXT("Mouth"), Sphere.Object, FVector(17.0f, 0.0f, 169.0f), FVector(5.0f, 7.0f, 13.0f)));
	DarkParts.Add(AddPart(TEXT("LeftEye"), Sphere.Object, FVector(17.0f, -5.5f, 184.0f), FVector(5.0f, 6.0f, 6.0f)));
	DarkParts.Add(AddPart(TEXT("RightEye"), Sphere.Object, FVector(17.0f, 5.5f, 184.0f), FVector(5.0f, 6.0f, 6.0f)));
	PaleParts.Add(AddPart(TEXT("Head"), Sphere.Object, FVector(8.0f, 0.0f, 178.0f), FVector(22.0f, 20.0f, 34.0f)));

	FaceLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FaceLight"));
	FaceLight->SetupAttachment(Body);
	FaceLight->SetRelativeLocation(FVector(45.0f, 0.0f, 150.0f));
	FaceLight->IntensityUnits = ELightUnits::Candelas;
	FaceLight->SetIntensity(1.0f);
	FaceLight->SetAttenuationRadius(200.0f);
	FaceLight->SetCastShadows(false);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlatMaterial(TEXT("/Game/LevelPrototyping/Materials/M_FlatCol.M_FlatCol"));
	if (FlatMaterial.Succeeded())
	{
		FlatColorMaterial = FlatMaterial.Object;
	}
}

UStaticMeshComponent* AApparition::AddPart(FName PartName, UStaticMesh* Mesh, const FVector& Center, const FVector& Size, const FRotator& Rotation)
{
	// The engine shapes are 100 cm wide
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
	Part->SetupAttachment(Body);
	Part->SetStaticMesh(Mesh);
	Part->SetRelativeLocationAndRotation(Center, Rotation);
	Part->SetRelativeScale3D(Size / 100.0);
	Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	return Part;
}

void AApparition::BeginPlay()
{
	Super::BeginPlay();

	for (UStaticMeshComponent* Part : DarkParts)
	{
		if (UMaterialInstanceDynamic* Material = Part->CreateDynamicMaterialInstance(0, FlatColorMaterial))
		{
			Material->SetVectorParameterValue(TEXT("Base Color"), FLinearColor(0.004f, 0.004f, 0.005f));
		}
	}

	for (UStaticMeshComponent* Part : PaleParts)
	{
		if (UMaterialInstanceDynamic* Material = Part->CreateDynamicMaterialInstance(0, FlatColorMaterial))
		{
			Material->SetVectorParameterValue(TEXT("Base Color"), FLinearColor(0.55f, 0.52f, 0.47f));
		}
	}
}

void AApparition::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Body->SetRelativeLocation(FVector(0.0f, FMath::FRandRange(-1.5f, 1.5f), FMath::FRandRange(-1.0f, 1.0f)));
}
