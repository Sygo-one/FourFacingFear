// Four Facing Fear

#include "BurrowKey.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DenActor.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "FourFacingFearPlayerState.h"
#include "Horror/HouseAmbience.h"

ABurrowKey::ABurrowKey()
{
	PrimaryActorTick.bCanEverTick = true;

	Prompt = TEXT("Take the key");
	bGrab = true;

	KeyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KeyMesh"));
	KeyMesh->SetupAttachment(Box);
	KeyMesh->SetRelativeLocation(FVector(0.0, 0.0, -11.0));
	KeyMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	// Just enough to see it from the end of a corridor
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Box);
	Glow->IntensityUnits = ELightUnits::Candelas;
	Glow->SetIntensity(0.25f);
	Glow->SetAttenuationRadius(220.0f);
	Glow->SetLightColor(FLinearColor(1.0f, 0.7f, 0.25f));
	Glow->SetCastShadows(false);
}

void ABurrowKey::BeginPlay()
{
	Super::BeginPlay();

	KeyMesh->SetStaticMesh(ADenActor::LoadMesh(TEXT("Key")));
}

void ABurrowKey::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Time = GetWorld()->GetTimeSeconds();
	KeyMesh->SetRelativeRotation(FRotator(0.0f, Time * 60.0f, FMath::Sin(Time * 2.0f) * 12.0f));

	TimeToNextJingle -= DeltaSeconds;
	if (TimeToNextJingle <= 0.0f)
	{
		TimeToNextJingle = FMath::FRandRange(3.0f, 5.0f);
		if (AFourFacingFearPlayerState::GetLocalPlace(GetWorld()) == EPlayerPlace::Burrow)
		{
			AHouseAmbience::PlayWorldSound(this, TEXT("S_Key"), GetActorLocation(), 0.55f);
		}
	}
}
