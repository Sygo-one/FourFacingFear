// Four Facing Fear

#include "BurrowHatch.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DenActor.h"
#include "Horror/HouseAmbience.h"

ABurrowHatch::ABurrowHatch()
{
	Prompt = TEXT("Go down and save them");
	Size = FVector(126.0, 126.0, 30.0);
	OnRep_Size();

	HatchMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HatchMesh"));
	HatchMesh->SetupAttachment(Box);

	// Light that comes out between the planks
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Box);
	Glow->SetRelativeLocation(FVector(0.0, 0.0, 30.0));
	Glow->IntensityUnits = ELightUnits::Candelas;
	Glow->SetIntensity(1.5f);
	Glow->SetAttenuationRadius(400.0f);
	Glow->SetLightColor(FLinearColor(1.0f, 0.2f, 0.06f));
	Glow->SetCastShadows(false);
}

void ABurrowHatch::BeginPlay()
{
	Super::BeginPlay();

	HatchMesh->SetStaticMesh(ADenActor::LoadMesh(TEXT("Hatch")));
	AHouseAmbience::PlayWorldSound(this, TEXT("S_DoorOpen"), GetActorLocation());
}
