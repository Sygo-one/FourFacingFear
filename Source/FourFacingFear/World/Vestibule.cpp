// Four Facing Fear

#include "Vestibule.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

namespace FourFacingFearVestibule
{
	/** Size of a part of the floor or of a wall */
	constexpr double PartSize = 500.0;

	/** The hall starts at the front walls of the rooms */
	constexpr double Start = 310.0;
	constexpr double End = Start + PartSize * 2.0;
	constexpr double HalfWidth = PartSize * 1.5;
}

AVestibule::AVestibule()
{
	using namespace FourFacingFearVestibule;

	for (const double X : { Start + PartSize * 0.5, Start + PartSize * 1.5 })
	{
		for (const double Y : { -PartSize, 0.0, PartSize })
		{
			// Just above the floor of the level, and under the green marker
			AddPart(TEXT("CellarFloor"), FVector(X, Y, 0.3));
			AddPart(TEXT("CellarCeiling"), FVector(X, Y, 0.0));
		}
		AddPart(TEXT("CellarWall"), FVector(X, -HalfWidth, 0.0));
		AddPart(TEXT("CellarWall"), FVector(X, HalfWidth, 0.0));
	}

	for (const double Y : { -PartSize, 0.0, PartSize })
	{
		AddPart(TEXT("CellarWall"), FVector(End, Y, 0.0), 90.0);
	}

	// Between the two rooms, which close the rest of this side
	AddPart(TEXT("CellarWall"), FVector(Start, 0.0, 0.0), 90.0);

	for (const double Side : { -1.0, 1.0 })
	{
		AddPart(TEXT("CellarPost"), FVector(End, Side * HalfWidth, 0.0));
		AddPart(TEXT("CellarPost"), FVector(End, Side * PartSize * 0.5, 0.0));
		AddPart(TEXT("CellarPost"), FVector(Start, Side * PartSize * 0.5, 0.0));
		AddLamp(FVector(Start + PartSize, Side * PartSize, 268.0));
	}

	// Old furniture, away from the doors
	AddPart(TEXT("CellarClock"), FVector(Start + 45.0, -90.0, 0.3));
	AddPart(TEXT("CellarDummy"), FVector(Start + 60.0, 110.0, 0.3), 10.0);
	AddPart(TEXT("CellarBarrels"), FVector(End - 75.0, -HalfWidth + 110.0, 0.3), 180.0);
	AddPart(TEXT("CellarWheelchair"), FVector(End - 90.0, HalfWidth - 100.0, 0.3), 215.0);

	UTextRenderComponent* Sign = AddText(TEXT("Sign"), FVector(End - 13.0, 0.0, 190.0), FRotator(0.0, 180.0, 0.0), 22.0f);
	Sign->SetText(FText::FromString(TEXT("THE CELLAR<br>EVERYBODY ON THE GREEN SQUARE")));
	Sign->SetTextRenderColor(FColor(200, 170, 120));
}

UStaticMeshComponent* AVestibule::AddPart(const TCHAR* MeshName, const FVector& Location, double Yaw)
{
	UStaticMeshComponent* Part = AddMesh(*FString::Printf(TEXT("Part%d"), NumParts++), MeshName);
	Part->SetRelativeLocationAndRotation(Location, FRotator(0.0, Yaw, 0.0));
	return Part;
}

void AVestibule::AddLamp(const FVector& Location)
{
	AddPart(TEXT("CellarLamp"), Location);

	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Light%d"), NumParts));
	Light->SetupAttachment(DenRoot);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetRelativeLocation(Location - FVector(0.0, 0.0, 46.0));
	Light->IntensityUnits = ELightUnits::Candelas;
	Light->SetIntensity(3.5f);
	Light->SetAttenuationRadius(1000.0f);
	Light->SetLightColor(FLinearColor(1.0f, 0.68f, 0.38f));
}
