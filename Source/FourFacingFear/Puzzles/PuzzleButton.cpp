// Four Facing Fear

#include "PuzzleButton.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

APuzzleButton::APuzzleButton()
{
	bReplicates = true;

	ButtonRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ButtonRoot"));
	SetRootComponent(ButtonRoot);

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(ButtonRoot);
	BaseMesh->SetRelativeScale3D(FVector(0.05f, 0.3f, 0.3f));

	ButtonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ButtonMesh"));
	ButtonMesh->SetupAttachment(ButtonRoot);
	ButtonMesh->SetMobility(EComponentMobility::Movable);
	ButtonMesh->SetRelativeLocation(FVector(7.0f, 0.0f, 0.0f));
	ButtonMesh->SetRelativeScale3D(FVector(0.1f, 0.2f, 0.2f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		BaseMesh->SetStaticMesh(CubeMesh.Object);
		ButtonMesh->SetStaticMesh(CubeMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlatMaterial(TEXT("/Game/LevelPrototyping/Materials/M_FlatCol.M_FlatCol"));
	if (FlatMaterial.Succeeded())
	{
		FlatColorMaterial = FlatMaterial.Object;
	}
}

void APuzzleButton::BeginPlay()
{
	Super::BeginPlay();

	ButtonMaterial = ButtonMesh->CreateDynamicMaterialInstance(0, FlatColorMaterial);
	OnRep_IsPressed();
}

void APuzzleButton::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(APuzzleButton, bIsPressed);
}

void APuzzleButton::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || bIsPressed)
	{
		return;
	}

	bIsPressed = true;
	OnRep_IsPressed();

	// Start the timer first: a listener may lock the button and cancel it
	GetWorldTimerManager().SetTimer(ReleaseTimerHandle, this, &APuzzleButton::Release, PressDuration, false);
	OnPressed.Broadcast();
}

void APuzzleButton::LockPressed()
{
	if (HasAuthority())
	{
		GetWorldTimerManager().ClearTimer(ReleaseTimerHandle);
		bIsPressed = true;
		OnRep_IsPressed();
	}
}

void APuzzleButton::Release()
{
	bIsPressed = false;
	OnRep_IsPressed();
	OnReleased.Broadcast();
}

void APuzzleButton::OnRep_IsPressed()
{
	ButtonMesh->SetRelativeLocation(FVector(bIsPressed ? 2.0f : 7.0f, 0.0f, 0.0f));

	if (ButtonMaterial)
	{
		ButtonMaterial->SetVectorParameterValue(TEXT("Base Color"), bIsPressed ? FLinearColor::Green : FLinearColor::Red);
	}
}
