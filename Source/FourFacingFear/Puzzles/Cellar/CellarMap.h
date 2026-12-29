// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "CellarMap.generated.h"

class ACellarPuzzle;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 *  Map of the cellar on a wall. Shows the rooms, the levers, the closed gates and the creature,
 *  but never the players: they have to tell where they are.
 *  Faces the X axis. The pivot is at the bottom, in the middle.
 */
UCLASS()
class FOURFACINGFEAR_API UCellarMap : public USceneComponent
{
	GENERATED_BODY()

public:

	void Build(const ACellarPuzzle& Cellar);
	void Refresh(const ACellarPuzzle& Cellar, float DeltaSeconds);

	/** Bar of a gate, in the space of this component */
	FVector GetGateLocation(const ACellarPuzzle& Cellar, int32 Gate) const;

private:

	/** Draws the walls and the passages of the current maze */
	void DrawWalls(const ACellarPuzzle& Cellar);

	/** Location on the map from a place in the maze, counted in rooms */
	static FVector GetLocation(double CellX, double CellY, double Depth);

	/** Boxes of one material */
	UInstancedStaticMeshComponent* AddBoxes(const TCHAR* Material);
	UStaticMeshComponent* AddMarker(const TCHAR* Material, const FVector& Size);
	void AddLabel(const FString& Text, const FVector& Location, float Size, const FColor& Color, bool bCentered = true);

	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Parts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> LeverMarkers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> GateMarkers;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> CreatureMarker;

	/** Hidden while someone carries the key: the map never shows the players */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> KeyMarker;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> KeyLight;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Walls;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Passages;

	/** The creature is only seen from time to time, like on a radar */
	float TimeToNextBlip = 0.0f;
	int32 ShownLevers = 0;
	int32 ShownStage = 0;
};
