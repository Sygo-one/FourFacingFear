// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GreyboxRoom.generated.h"

class USceneComponent;
class UStaticMeshComponent;

/**
 *  Resizable prototype room: a floor and four walls, with a doorway centered on the +X wall.
 *  The pivot is at the center of the floor.
 */
UCLASS()
class FOURFACINGFEAR_API AGreyboxRoom : public AActor
{
	GENERATED_BODY()

public:

	AGreyboxRoom();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:

	/** Turns a part into a box of the given size, in cm */
	static void SetBox(UStaticMeshComponent* Part, const FVector& Center, const FVector& Size);

	/** Length (X), width (Y) and height (Z) of the room, in cm */
	UPROPERTY(EditAnywhere, Category="Room")
	FVector RoomSize = FVector(600.0f, 500.0f, 300.0f);

	/** Width (X) and height (Y) of the doorway, in cm */
	UPROPERTY(EditAnywhere, Category="Room")
	FVector2D DoorwaySize = FVector2D(100.0f, 210.0f);

	UPROPERTY(EditAnywhere, Category="Room", meta=(ClampMin="1"))
	float WallThickness = 20.0f;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> RoomRoot;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> FloorPart;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> BackWall;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> LeftWall;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> RightWall;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> FrontWallLeft;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> FrontWallRight;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> FrontWallTop;
};
