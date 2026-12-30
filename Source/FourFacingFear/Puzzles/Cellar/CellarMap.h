// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "CellarMap.generated.h"

class ACellarPuzzle;
class UInstancedStaticMeshComponent;
class UPaintedTextComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 *  Map of the cellar on a wall, drawn with pictures only: the object of each room on the color of its
 *  effect, the doorways, the gates, the levers to pull, the key and the creature. It never shows the
 *  players: they have to tell where they are.
 *  Faces the X axis. The pivot is at the bottom, in the middle.
 */
UCLASS()
class FOURFACINGFEAR_API UCellarMap : public USceneComponent
{
	GENERATED_BODY()

public:

	void Build(const ACellarPuzzle& Cellar);
	void Refresh(const ACellarPuzzle& Cellar, float DeltaSeconds);

	/** Middle of a doorway, in the space of this component */
	FVector GetGateLocation(const ACellarPuzzle& Cellar, int32 Gate) const;

private:

	/** Draws the walls of the current maze, with a hole for each doorway */
	void DrawWalls(const ACellarPuzzle& Cellar);

	/** Gate that the player of this computer can close or open now, or -1 */
	int32 FindAimedGate(const ACellarPuzzle& Cellar) const;

	/** Shows the gate before it is closed, and the key to press next to it */
	void UpdatePreview(const ACellarPuzzle& Cellar, int32 AimedGate);

	/** Turned like the wall. The size is in cm */
	void PlaceGate(const ACellarPuzzle& Cellar, UStaticMeshComponent& Picture, int32 Gate, double Size) const;

	/** Location on the map from a place in the maze, counted in rooms */
	static FVector GetLocation(double CellX, double CellY, double Depth);

	/** Same thing, from the space of the cellar */
	static FVector FindLocation(const FVector& CellarLocation, double Depth);

	/** Boxes of one material */
	UInstancedStaticMeshComponent* AddBoxes(const TCHAR* Material);

	/** Picture made by RawMesh/Sculpt/icons.py */
	UStaticMeshComponent* AddPicture(const FString& Name, const FVector& Location, double Size);

	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Parts;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Walls;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> LeverPictures;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> GatePictures;

	/** See-through gate, where the player is about to close one */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> GhostGate;

	/** Part of the map: it does not follow the size of the screen */
	UPROPERTY(Transient)
	TObjectPtr<UPaintedTextComponent> KeyToPress;

	/** Red disc, then face */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> CreaturePictures;

	/** Hidden while someone carries the key */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> KeyPicture;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> KeyLight;

	/** The creature is only seen from time to time, like on a radar */
	float TimeToNextBlip = 0.0f;
	int32 ShownStage = 0;
};
