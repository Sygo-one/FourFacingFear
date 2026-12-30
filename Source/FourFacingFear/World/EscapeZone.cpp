// Four Facing Fear

#include "EscapeZone.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Den/CaptivityComponent.h"
#include "Den/DenActor.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearGameMode.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Puzzles/Cellar/CellarPuzzle.h"
#include "Puzzles/Studio/StudioPuzzle.h"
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

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(ZoneRoot);
	Glow->SetMobility(EComponentMobility::Movable);
	Glow->SetRelativeLocation(FVector(0.0f, 0.0f, 60.0f));
	Glow->IntensityUnits = ELightUnits::Candelas;
	Glow->SetIntensity(1.0f);
	Glow->SetAttenuationRadius(450.0f);
	Glow->SetLightColor(FLinearColor(0.2f, 1.0f, 0.35f));
	Glow->SetCastShadows(false);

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

	if (UStaticMesh* Carpet = ADenActor::LoadMesh(TEXT("ExitMat")))
	{
		Marker->SetStaticMesh(Carpet);
		Marker->SetRelativeScale3D(FVector::OneVector);
		Marker->SetRelativeRotation(FRotator(0.0, 90.0, 0.0));
	}
	else if (UMaterialInstanceDynamic* MarkerMaterial = Marker->CreateDynamicMaterialInstance(0, FlatColorMaterial))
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


	// The cellar leads to the photo studio
	const AStudioPuzzle* Studio = bLeadsToCellar ? nullptr : ADenActor::Find<AStudioPuzzle>(GetWorld());
	if (Studio && Studio->IsOpen())
	{
		Captivity->JoinStudio(Cast<AFourFacingFearCharacter>(OtherActor), TEXT("THE OTHERS ARE HERE."));
		return;
	}

	if (!AreInside(Captivity->GetPlayers(EPlayerPlace::House)))
	{
		const APawn* Player = Cast<APawn>(OtherActor);
		if (AFourFacingFearPlayerController* PlayerController = Player ? Player->GetController<AFourFacingFearPlayerController>() : nullptr)
		{
			PlayerController->ClientShowMessage(TEXT("WAIT FOR THE OTHERS."), FLinearColor(1.0f, 0.8f, 0.45f));
		}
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
		else if (Studio)
		{
			Captivity->GoToStudio();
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
