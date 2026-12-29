// Four Facing Fear

#include "EscapeZone.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Den/CaptivityComponent.h"
#include "Den/DenActor.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearGameMode.h"
#include "FourFacingFearPlayerState.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Puzzles/Cellar/CellarPuzzle.h"
#include "UObject/ConstructorHelpers.h"

AEscapeZone::AEscapeZone()
{
	ZoneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ZoneRoot"));
	SetRootComponent(ZoneRoot);

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(ZoneRoot);
	Trigger->SetRelativeLocation(FVector(0.0f, 0.0f, 100.0f));
	Trigger->SetBoxExtent(FVector(200.0f, 200.0f, 100.0f));
	Trigger->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));

	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	Marker->SetupAttachment(ZoneRoot);
	Marker->SetRelativeScale3D(FVector(4.0f, 4.0f, 0.02f));
	Marker->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Marker->SetStaticMesh(CubeMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlatMaterial(TEXT("/Game/LevelPrototyping/Materials/M_FlatCol.M_FlatCol"));
	if (FlatMaterial.Succeeded())
	{
		FlatColorMaterial = FlatMaterial.Object;
	}
}

void AEscapeZone::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* MarkerMaterial = Marker->CreateDynamicMaterialInstance(0, FlatColorMaterial))
	{
		MarkerMaterial->SetVectorParameterValue(TEXT("Base Color"), FLinearColor::Green);
	}

	// Only the server decides when the run is won
	if (HasAuthority())
	{
		Trigger->OnComponentBeginOverlap.AddDynamic(this, &AEscapeZone::HandleBeginOverlap);
	}
}

void AEscapeZone::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AFourFacingFearGameMode* GameMode = GetWorld()->GetAuthGameMode<AFourFacingFearGameMode>();
	UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	if (!GameMode || !Captivity)
	{
		return;
	}

	const ACellarPuzzle* Cellar = ADenActor::Find<ACellarPuzzle>(GetWorld());
	const bool bLeadsToCellar = Cellar && !Cellar->Contains(GetActorLocation());
	if (bLeadsToCellar && Cellar->IsOpen())
	{
		Captivity->JoinCellar(Cast<AFourFacingFearCharacter>(OtherActor), TEXT("THE OTHERS ARE HERE."));
		return;
	}

	if (!AreInside(Captivity->GetPlayers(EPlayerPlace::House)))
	{
		return;
	}

	// Nobody leaves without the others
	if (Captivity->IsAnyoneHeld())
	{
		Captivity->StartRescue();
	}
	else if (Captivity->GetPlayers(EPlayerPlace::Burrow).IsEmpty())
	{
		if (bLeadsToCellar)
		{
			Captivity->GoToCellar();
		}
		else
		{
			GameMode->NotifyEscaped();
		}
	}
}

bool AEscapeZone::AreInside(const TArray<AFourFacingFearCharacter*>& Players) const
{
	for (const AFourFacingFearCharacter* Player : Players)
	{
		if (!Trigger->IsOverlappingActor(Player))
		{
			return false;
		}
	}
	return !Players.IsEmpty();
}
