// Four Facing Fear

#include "DenSigns.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"

ADenSigns::ADenSigns()
{
	struct FBoard
	{
		const TCHAR* Name;
		FVector Location;

		/** They are painted on both sides */
		double Yaw;
	};

	// The chains are 60 cm long, up to the ceiling
	const FBoard Boards[] = {
		{ TEXT("SignArmWrestling"), FVector(705.0, 0.0, 262.0), 0.0 },
		{ TEXT("SignBeerDuel"), FVector(705.0, -108.0, 262.0), 0.0 },
		{ TEXT("SignBlackjack"), FVector(745.0, -300.0, 262.0), 0.0 },
		{ TEXT("SignRoulette"), FVector(330.0, -198.0, 262.0), 90.0 },
		{ TEXT("SignDishes"), FVector(430.0, 360.0, 262.0), 90.0 },
		{ TEXT("SignTelevision"), FVector(230.0, 405.0, 262.0), 90.0 },
		{ TEXT("SignWayOut"), FVector(26.0, 0.0, 266.0), 0.0 }
	};
	for (const FBoard& Board : Boards)
	{
		UStaticMeshComponent* Mesh = AddMesh(Board.Name, Board.Name);
		Mesh->SetRelativeLocationAndRotation(Board.Location, FRotator(0.0, Board.Yaw, 0.0));
		Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Mesh->SetCastShadow(false);
	}
}
