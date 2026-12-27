// Four Facing Fear

#include "GreyboxRoom.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AGreyboxRoom::AGreyboxRoom()
{
	RoomRoot = CreateDefaultSubobject<USceneComponent>(TEXT("RoomRoot"));
	SetRootComponent(RoomRoot);

	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(RoomRoot);
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->IntensityUnits = ELightUnits::Candelas;
	Lamp->SetAttenuationRadius(1000.0f);
	Lamp->SetLightColor(FLinearColor(1.0f, 0.72f, 0.42f));

	CeilingPart = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CeilingPart"));
	CeilingPart->SetVisibility(false);

	FloorPart = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FloorPart"));
	BackWall = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BackWall"));
	LeftWall = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftWall"));
	RightWall = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightWall"));
	FrontWallLeft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrontWallLeft"));
	FrontWallRight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrontWallRight"));
	FrontWallTop = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrontWallTop"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	UStaticMeshComponent* const Parts[] = { CeilingPart, FloorPart, BackWall, LeftWall, RightWall, FrontWallLeft, FrontWallRight, FrontWallTop };
	for (UStaticMeshComponent* Part : Parts)
	{
		Part->SetupAttachment(RoomRoot);

		if (CubeMesh.Succeeded())
		{
			Part->SetStaticMesh(CubeMesh.Object);
		}
	}
}

void AGreyboxRoom::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const double HalfX = RoomSize.X * 0.5;
	const double HalfY = RoomSize.Y * 0.5;
	const double HalfZ = RoomSize.Z * 0.5;
	const double T = WallThickness;

	// The top of the floor is at Z = 0
	SetBox(FloorPart, FVector(0.0, 0.0, -T * 0.5), FVector(RoomSize.X + T, RoomSize.Y + T, T));

	SetBox(CeilingPart, FVector(0.0, 0.0, RoomSize.Z + T * 0.5), FVector(RoomSize.X + T, RoomSize.Y + T, T));

	Lamp->SetRelativeLocation(FVector(0.0, 0.0, RoomSize.Z - 40.0));
	Lamp->SetIntensity(LampIntensity);

	SetBox(BackWall, FVector(-HalfX, 0.0, HalfZ), FVector(T, RoomSize.Y + T, RoomSize.Z));
	SetBox(LeftWall, FVector(0.0, -HalfY, HalfZ), FVector(RoomSize.X - T, T, RoomSize.Z));
	SetBox(RightWall, FVector(0.0, HalfY, HalfZ), FVector(RoomSize.X - T, T, RoomSize.Z));

	// Front wall, split around the doorway
	const double DoorwayWidth = FMath::Clamp(DoorwaySize.X, 1.0, RoomSize.Y - T);
	const double DoorwayHeight = FMath::Clamp(DoorwaySize.Y, 1.0, RoomSize.Z - 1.0);
	const double SideWidth = (RoomSize.Y + T - DoorwayWidth) * 0.5;
	const double SideOffset = (DoorwayWidth + SideWidth) * 0.5;
	const double TopHeight = RoomSize.Z - DoorwayHeight;

	SetBox(FrontWallLeft, FVector(HalfX, -SideOffset, HalfZ), FVector(T, SideWidth, RoomSize.Z));
	SetBox(FrontWallRight, FVector(HalfX, SideOffset, HalfZ), FVector(T, SideWidth, RoomSize.Z));
	SetBox(FrontWallTop, FVector(HalfX, 0.0, DoorwayHeight + TopHeight * 0.5), FVector(T, DoorwayWidth, TopHeight));
}

void AGreyboxRoom::BeginPlay()
{
	Super::BeginPlay();

	CeilingPart->SetVisibility(true);
}

void AGreyboxRoom::SetLampMultiplier(float Multiplier)
{
	Lamp->SetIntensity(LampIntensity * Multiplier);
}

void AGreyboxRoom::SetBox(UStaticMeshComponent* Part, const FVector& Center, const FVector& Size)
{
	// The engine cube is 100 cm wide
	Part->SetRelativeLocation(Center);
	Part->SetRelativeScale3D(Size / 100.0);
}
