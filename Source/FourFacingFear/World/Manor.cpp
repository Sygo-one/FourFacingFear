// Four Facing Fear

#include "Manor.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GreyboxRoom.h"
#include "Puzzles/Glyphs/GlyphPanel.h"
#include "World/EscapeZone.h"

namespace FourFacingFearManor
{
	struct FPart
	{
		const TCHAR* Mesh;
		FVector Location;
		double Yaw;
	};

	/** Made with RawMesh/Sculpt/layout.py. The room on the -Y side, the other one, then the hall */
	const FPart Parts[] = {
		{ TEXT("ManorFloor"), FVector(-450.0, -750.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(-450.0, -750.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(-450.0, -250.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(-450.0, -250.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(50.0, -750.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(50.0, -750.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(50.0, -250.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(50.0, -250.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(-700.0, -750.0, 0.0), 90.0 },
		{ TEXT("ManorWall"), FVector(-700.0, -250.0, 0.0), 90.0 },
		{ TEXT("ManorWall"), FVector(-450.0, -1000.0, 0.0), 0.0 },
		{ TEXT("ManorWindow"), FVector(50.0, -1000.0, 0.0), 0.0 },
		{ TEXT("ManorDoorway"), FVector(300.0, -500.0, 0.0), 90.0 },
		{ TEXT("ManorWallHalf"), FVector(300.0, -875.0, 0.0), 90.0 },
		{ TEXT("ManorWallHalf"), FVector(300.0, -125.0, 0.0), 90.0 },
		{ TEXT("Chandelier"), FVector(-200.0, -500.0, 300.0), 0.0 },
		{ TEXT("Rug"), FVector(-200.0, -500.0, 0.2), 90.0 },
		{ TEXT("Fireplace"), FVector(-330.0, -988.0, 0.0), 90.0 },
		{ TEXT("Bookcase"), FVector(-688.0, -790.0, 0.0), 0.0 },
		{ TEXT("Bookcase"), FVector(-688.0, -210.0, 0.0), 0.0 },
		{ TEXT("Bookcase"), FVector(-420.0, -12.0, 0.0), -90.0 },
		{ TEXT("Bookcase"), FVector(-262.0, -12.0, 0.0), -90.0 },
		{ TEXT("Armchair"), FVector(-240.0, -830.0, 0.0), -130.0 },
		{ TEXT("CandleTable"), FVector(-420.0, -830.0, 0.0), 0.0 },
		{ TEXT("CellarClock"), FVector(-60.0, -30.0, 0.0), -90.0 },
		{ TEXT("PictureFrame"), FVector(-330.0, -952.0, 226.0), 90.0 },
		{ TEXT("PictureBoar"), FVector(-330.0, -946.0, 226.0), 90.0 },
		{ TEXT("CellarDummy"), FVector(240.0, -930.0, 0.0), 140.0 },
		{ TEXT("ManorFloor"), FVector(-450.0, 250.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(-450.0, 250.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(-450.0, 750.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(-450.0, 750.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(50.0, 250.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(50.0, 250.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(50.0, 750.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(50.0, 750.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(-700.0, 250.0, 0.0), 90.0 },
		{ TEXT("ManorWall"), FVector(-700.0, 750.0, 0.0), 90.0 },
		{ TEXT("ManorWall"), FVector(-450.0, 1000.0, 0.0), 0.0 },
		{ TEXT("ManorWindow"), FVector(50.0, 1000.0, 0.0), 0.0 },
		{ TEXT("ManorDoorway"), FVector(300.0, 500.0, 0.0), 90.0 },
		{ TEXT("ManorWallHalf"), FVector(300.0, 125.0, 0.0), 90.0 },
		{ TEXT("ManorWallHalf"), FVector(300.0, 875.0, 0.0), 90.0 },
		{ TEXT("Chandelier"), FVector(-200.0, 500.0, 300.0), 0.0 },
		{ TEXT("Rug"), FVector(-200.0, 500.0, 0.2), 90.0 },
		{ TEXT("Fireplace"), FVector(-330.0, 988.0, 0.0), -90.0 },
		{ TEXT("CellarPiano"), FVector(-420.0, 40.0, 0.0), 90.0 },
		{ TEXT("CellarGramophone"), FVector(-250.0, 45.0, 0.0), 90.0 },
		{ TEXT("CellarMirror"), FVector(-600.0, 830.0, 0.0), -30.0 },
		{ TEXT("Armchair"), FVector(-240.0, 830.0, 0.0), 130.0 },
		{ TEXT("CandleTable"), FVector(-420.0, 830.0, 0.0), 0.0 },
		{ TEXT("Bookcase"), FVector(-688.0, 210.0, 0.0), 0.0 },
		{ TEXT("CellarWardrobe"), FVector(-30.0, 45.0, 0.0), 90.0 },
		{ TEXT("PictureFrame"), FVector(-330.0, 952.0, 226.0), -90.0 },
		{ TEXT("PictureMonster"), FVector(-330.0, 946.0, 226.0), -90.0 },
		{ TEXT("CellarWheelchair"), FVector(220.0, 920.0, 0.0), -140.0 },
		{ TEXT("ManorWall"), FVector(-450.0, 0.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(50.0, 0.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(550.0, -500.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(550.0, -500.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(550.0, 0.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(550.0, 0.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(550.0, 500.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(550.0, 500.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(1050.0, -500.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(1050.0, -500.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(1050.0, 0.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(1050.0, 0.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(1050.0, 500.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(1050.0, 500.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(550.0, -750.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(550.0, 750.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(1050.0, -750.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(1050.0, 750.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(1300.0, -500.0, 0.0), 90.0 },
		{ TEXT("ManorWall"), FVector(1300.0, 0.0, 0.0), 90.0 },
		{ TEXT("ManorWall"), FVector(1300.0, 500.0, 0.0), 90.0 },
		{ TEXT("CellarClock"), FVector(335.0, -90.0, 0.0), 0.0 },
		{ TEXT("CellarDummy"), FVector(350.0, 110.0, 0.0), 10.0 },
		{ TEXT("CellarBarrels"), FVector(1225.0, -640.0, 0.0), 180.0 },
		{ TEXT("CellarWheelchair"), FVector(1210.0, 650.0, 0.0), 215.0 },
		{ TEXT("Chandelier"), FVector(800.0, -440.0, 300.0), 0.0 },
		{ TEXT("Chandelier"), FVector(800.0, 440.0, 300.0), 0.0 },
		{ TEXT("PictureFrame"), FVector(1286.0, -460.0, 170.0), 180.0 },
		{ TEXT("PictureBoar"), FVector(1280.0, -460.0, 170.0), 180.0 },
		{ TEXT("PictureFrame"), FVector(1286.0, 460.0, 170.0), 180.0 },
		{ TEXT("PictureMonster"), FVector(1280.0, 460.0, 170.0), 180.0 },
	};

	/** Back walls of the rooms, where the panels are */
	constexpr double PanelX = -672.0;

	const FLinearColor CandleColor(1.0f, 0.68f, 0.38f);
	const FLinearColor FireColor(1.0f, 0.42f, 0.14f);
	constexpr float LampIntensity = 9.0f;
	constexpr float FireIntensity = 3.0f;
}

AManor::AManor()
{
	using namespace FourFacingFearManor;

	PrimaryActorTick.bCanEverTick = true;

	int32 NumParts = 0;
	for (const FPart& Part : Parts)
	{
		UStaticMeshComponent* Component = AddMesh(*FString::Printf(TEXT("Part%d"), NumParts++), Part.Mesh);
		Component->SetRelativeLocationAndRotation(Part.Location, FRotator(0.0, Part.Yaw, 0.0));

		// One light stands for all the candles: it would draw the arms of the chandelier on the ceiling
		if (FCString::Strcmp(Part.Mesh, TEXT("Chandelier")) == 0)
		{
			Component->SetCastShadow(false);
		}
	}

	for (const double Side : { -1.0, 1.0 })
	{
		Lamps.Add(AddLight(FVector(-200.0, Side * 500.0, 212.0), CandleColor, LampIntensity, 1300.0f));
		Lamps.Add(AddLight(FVector(800.0, Side * 440.0, 212.0), CandleColor, LampIntensity * 0.6f, 1100.0f));
		Fires.Add(AddLight(FVector(-330.0, Side * 925.0, 45.0), FireColor, FireIntensity, 650.0f));
	}
}

UPointLightComponent* AManor::AddLight(const FVector& Location, const FLinearColor& Color, float Intensity, float Radius)
{
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Light%d"), NumLights++));
	Light->SetupAttachment(DenRoot);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetRelativeLocation(Location);
	Light->IntensityUnits = ELightUnits::Candelas;
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(Radius);

	// As wide as a ring of candles or a fire: the edges of the shadows are soft
	Light->SetSourceRadius(20.0f);
	Light->SetLightColor(Color);
	return Light;
}

void AManor::BeginPlay()
{
	Super::BeginPlay();

	// The prototype rooms are smaller: everything that was on their walls goes on the new ones
	const FVector Center = GetActorLocation();
	for (TActorIterator<AGreyboxRoom> It(GetWorld()); It; ++It)
	{
		It->SetActorHiddenInGame(true);
		It->SetActorEnableCollision(false);
	}
	for (TActorIterator<AGlyphPanel> It(GetWorld()); It; ++It)
	{
		FVector Location = It->GetActorLocation();
		Location.X = Center.X + FourFacingFearManor::PanelX;
		It->SetActorLocation(Location);
	}
	for (TActorIterator<AEscapeZone> It(GetWorld()); It; ++It)
	{
		// Not the one of the cellar
		FVector Location = It->GetActorLocation();
		if (FVector::Dist2D(Location, Center) < 2000.0)
		{
			Location.Z = Center.Z;
			It->SetActorLocation(Location);
		}
	}
}

FTransform AManor::GetHatchPlace(const FVector& Location) const
{
	// Next to the wall between the two rooms, turned towards the middle of the room
	const double Side = GetActorTransform().InverseTransformPosition(Location).Y < 0.0 ? -1.0 : 1.0;
	return FTransform(FRotator(0.0, 90.0 * Side, 0.0), FVector(180.0, 200.0 * Side, 0.0)) * GetActorTransform();
}

void AManor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	using namespace FourFacingFearManor;

	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		// The second one of each side is in the hall
		Lamps[Index]->SetIntensity(LampIntensity * (Index % 2 == 0 ? 1.0f : 0.6f) * LampMultiplier);
	}

	const float Time = GetWorld()->GetTimeSeconds();
	for (int32 Index = 0; Index < Fires.Num(); ++Index)
	{
		const float Flicker = 0.8f + 0.35f * FMath::PerlinNoise1D(Time * 5.0f + 37.0f * Index);
		Fires[Index]->SetIntensity(FireIntensity * Flicker * FMath::Lerp(0.12f, 1.0f, LampMultiplier));
	}
}
