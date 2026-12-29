// Four Facing Fear

#include "InteractiveDoor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Den/DenActor.h"
#include "Engine/StaticMesh.h"
#include "Horror/HouseAmbience.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AInteractiveDoor::AInteractiveDoor()
{
	bReplicates = true;

	// Only tick while the door is moving
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	DoorRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DoorRoot"));
	SetRootComponent(DoorRoot);

	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(DoorRoot);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(Hinge);
	DoorMesh->SetMobility(EComponentMobility::Movable);

	// Placeholder: a 100 x 10 x 210 cm panel, with the hinge on its edge
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		DoorMesh->SetStaticMesh(CubeMesh.Object);
	}
	DoorMesh->SetRelativeLocation(FVector(50.0f, 0.0f, 105.0f));
	DoorMesh->SetRelativeScale3D(FVector(1.0f, 0.1f, 2.1f));
}

void AInteractiveDoor::BeginPlay()
{
	Super::BeginPlay();

	// Replaces the placeholder. The hinge is on the edge of this mesh
	if (UStaticMesh* Mesh = ADenActor::LoadMesh(TEXT("ManorDoor")))
	{
		DoorMesh->SetStaticMesh(Mesh);
		DoorMesh->SetRelativeLocation(FVector::ZeroVector);
		DoorMesh->SetRelativeScale3D(FVector::OneVector);
	}

	// Snap to the initial state without playing the rotation
	Hinge->SetRelativeRotation(FRotator(0.0f, GetTargetYaw(), 0.0f));
}

void AInteractiveDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float TargetYaw = GetTargetYaw();
	const float CurrentYaw = Hinge->GetRelativeRotation().Yaw;
	const float NewYaw = FMath::FInterpConstantTo(CurrentYaw, TargetYaw, DeltaSeconds, RotationSpeed);

	Hinge->SetRelativeRotation(FRotator(0.0f, NewYaw, 0.0f));

	if (FMath::IsNearlyEqual(NewYaw, TargetYaw, 0.1f))
	{
		SetActorTickEnabled(false);
	}
}

void AInteractiveDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AInteractiveDoor, bIsOpen);
	DOREPLIFETIME(AInteractiveDoor, bIsLocked);
}

void AInteractiveDoor::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || bIsLocked)
	{
		return;
	}

	bIsOpen = !bIsOpen;

	// OnRep functions are not called automatically on the server
	OnRep_IsOpen();
}

FString AInteractiveDoor::GetPrompt() const
{
	return bIsLocked ? FString() : FString(bIsOpen ? TEXT("Close") : TEXT("Open"));
}

void AInteractiveDoor::UnlockAndOpen()
{
	if (!HasAuthority())
	{
		return;
	}

	bIsLocked = false;

	if (!bIsOpen)
	{
		bIsOpen = true;
		OnRep_IsOpen();
	}
}

void AInteractiveDoor::OnRep_IsOpen()
{
	SetActorTickEnabled(true);

	// Silent for a door that was already open when the player joined
	if (bIsOpen && HasActorBegunPlay())
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_DoorOpen"), DoorMesh->GetComponentLocation());
	}
}

float AInteractiveDoor::GetTargetYaw() const
{
	return bIsOpen ? OpenAngle : 0.0f;
}
