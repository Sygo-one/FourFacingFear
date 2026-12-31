// Four Facing Fear

#include "BoarDen.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Horror/HouseAmbience.h"
#include "Kismet/GameplayStatics.h"
#include "Settings/FourFacingFearSettings.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

ABoarDen::ABoarDen()
{
	PrimaryActorTick.bCanEverTick = true;

	AddMesh(TEXT("Room"), TEXT("DenRoom"));

	// The way out of those who pay. Nobody else has ever opened it
	AddMesh(TEXT("Door"), TEXT("DenDoor"))->SetRelativeLocation(FVector(-10.0, -70.0, 0.0));

	// Right under the lampshades of the mesh
	const FVector LampLocations[] = { FVector(330.0, -230.0, 212.0), FVector(740.0, 0.0, 212.0), FVector(430.0, 300.0, 212.0) };
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(LampLocations)); ++Index)
	{
		UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Lamp%d"), Index));
		Lamp->SetupAttachment(DenRoot);
		Lamp->SetRelativeLocation(LampLocations[Index]);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->IntensityUnits = ELightUnits::Candelas;
		Lamp->SetIntensity(LampIntensity);
		Lamp->SetAttenuationRadius(1100.0f);
		Lamp->SetLightColor(FLinearColor(1.0f, 0.6f, 0.3f));
		Lamps.Add(Lamp);
	}
}

void ABoarDen::BeginPlay()
{
	Super::BeginPlay();

	if (USoundWave* Sound = AHouseAmbience::LoadSound(TEXT("S_DenMusic")))
	{
		MusicAttenuation = NewObject<USoundAttenuation>(this);
		MusicAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
		MusicAttenuation->Attenuation.AttenuationShapeExtents = FVector(700.0, 0.0, 0.0);
		MusicAttenuation->Attenuation.FalloffDistance = 1500.0f;

		Sound->bLooping = true;
		Sound->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
		const FVector Location = GetActorTransform().TransformPosition(FVector(900.0, 200.0, 150.0));
		Music = UGameplayStatics::SpawnSoundAtLocation(this, Sound, Location, FRotator::ZeroRotator, MusicVolume, 1.0f, 0.0f, MusicAttenuation, nullptr, false);
		UFourFacingFearSettings::AddMusic(Music, MusicVolume);
	}
}

void ABoarDen::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Music)
	{
		Music->Stop();
	}

	Super::EndPlay(EndPlayReason);
}

void ABoarDen::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// The electricity is not better here than in the house
	const float Time = GetWorld()->GetTimeSeconds();
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		Lamps[Index]->SetIntensity(LampIntensity * (0.9f + 0.12f * FMath::PerlinNoise1D(Time * 1.7f + 50.0f * Index)));
	}
}

FTransform ABoarDen::GetArrival(int32 Index) const
{
	const FVector Location(150.0 + 90.0 * (Index / 2), Index % 2 == 0 ? 60.0 : 160.0, 100.0);
	return FTransform(GetActorRotation(), GetActorTransform().TransformPosition(Location));
}
