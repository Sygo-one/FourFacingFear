// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Puzzles/PuzzleBase.h"
#include "World/MazeGrid.h"
#include "CellarPuzzle.generated.h"

class ACellarCreature;
class AFourFacingFearCharacter;
class AInteractiveSpot;
class UCellarMap;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UPrimitiveComponent;
class UStaticMeshComponent;

/**
 *  The players split up. The explorers look for three levers in a dark cellar, different every time.
 *  The guides stay in front of a map that shows the rooms, the levers and the creature, but not the
 *  explorers, and close gates in front of it. A long corridor keeps them too far apart to hear each
 *  other without the walkie-talkies, and anybody can walk through it to change roles.
 *
 *  Along the X axis: the way out, the map room, the corridor, then the maze. The pivot is on the floor,
 *  between the map room and the corridor. Every machine builds the same cellar from the same seed.
 */
UCLASS()
class FOURFACINGFEAR_API ACellarPuzzle : public APuzzleBase
{
	GENERATED_BODY()

public:

	ACellarPuzzle();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static constexpr int32 NumLevers = 3;
	static constexpr int32 MaxClosedGates = 2;
	static constexpr float GateDuration = 20.0f;

	/** Pulls every lever */
	virtual void Skip() override;

	/** The players have arrived: releases the creature (server only) */
	void Open();
	bool IsOpen() const { return bOpen; }

	/** Where a player arrives, in the map room. Every index is a different place */
	FTransform GetArrival(int32 Index) const;

	/** True anywhere in the cellar, map room included */
	bool Contains(const FVector& Location) const;

	const FMazeGrid& GetGrid() const { return Grid; }

	/** First room of the maze. The creature never goes there */
	static FIntPoint GetEntrance() { return FIntPoint(0, GridSizeY / 2); }

	/** Center of a room on the floor, and room at a location. In the space of this actor */
	static FVector GetCellCenter(const FIntPoint& Cell);
	bool FindCell(const FVector& LocalLocation, FIntPoint& OutCell) const;

	/** Object that makes a room recognizable. Empty for the entrance */
	FString GetLandmark(const FIntPoint& Cell) const;

	const TArray<FIntPoint>& GetLeverCells() const { return LeverCells; }
	bool IsLeverPulled(int32 Index) const { return (PulledLevers & (1 << Index)) != 0; }
	int32 GetNumPulled() const;

	/** Gates closed by the guides. -1 for the ones that are not used */
	const TArray<int32>& GetClosedGates() const { return ClosedGates; }

	/** True if the creature can go from a room to the next one */
	bool CanCreaturePass(const FIntPoint& Cell, const FIntPoint& Step) const;

	/** Players who are in the maze, except in the entrance (server only) */
	TArray<AFourFacingFearCharacter*> GetExplorers() const;

	/** Sends a player to the boar (server only) */
	void CatchPlayer(AFourFacingFearCharacter* Player);

	/** Null until the players arrive */
	const ACellarCreature* GetCreature() const { return Creature; }

	static constexpr int32 GridSizeX = 5;
	static constexpr int32 GridSizeY = 7;
	static constexpr double CellSize = 500.0;

protected:

	static constexpr double CorridorLength = 2000.0;

	virtual void BeginPlay() override;

	/** Digs the maze and places everything, on every machine */
	void Build();
	void PickLeverCells(const FRandomStream& Random);
	void BuildRooms();
	void BuildMaze();
	void BuildLevers();
	void SpawnSpots();

	UFUNCTION()
	void OnRep_Seed();

	UFUNCTION()
	void OnRep_PulledLevers(uint8 OldLevers);

	UFUNCTION()
	void OnRep_ClosedGates();

	void HandleLeverUsed(AInteractiveSpot* Spot, APawn* Player);
	void HandleGateUsed(AInteractiveSpot* Spot, APawn* Player);

	/** Opens the gates that were closed for too long (server only) */
	void UpdateGateTimers(float DeltaSeconds);
	void RefreshGatePrompts();

	/** Moves the gates and the levers */
	void UpdateMovingParts(float DeltaSeconds);

	/** Between two rooms, in the space of this actor */
	FTransform GetGateTransform(int32 Gate) const;

	void ShowMessage(const FString& Text, const FLinearColor& Color) const;

	UInstancedStaticMeshComponent* AddInstances(const FString& MeshName);
	UStaticMeshComponent* AddMesh(const FString& MeshName, const FVector& Location, double Yaw, bool bSolid = true);
	UPointLightComponent* AddLight(const FVector& Location, const FLinearColor& Color, float Intensity, float Radius, bool bShadows);
	void AddSign(const FString& Text, const FVector& Location, double Yaw, float Size, const FColor& Color);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UCellarMap> Map;

	/** 0 until the server has picked one */
	UPROPERTY(ReplicatedUsing=OnRep_Seed)
	int32 Seed = 0;

	/** One bit for each lever */
	UPROPERTY(ReplicatedUsing=OnRep_PulledLevers)
	uint8 PulledLevers = 0;

	UPROPERTY(ReplicatedUsing=OnRep_ClosedGates)
	TArray<int32> ClosedGates;

	UPROPERTY(Replicated)
	TObjectPtr<ACellarCreature> Creature;

private:

	FMazeGrid Grid = FMazeGrid(GridSizeX, GridSizeY);
	TArray<FIntPoint> LeverCells;

	/** By cell. Index of the object, and corner where it stands */
	TArray<int32> Landmarks;
	TArray<int32> Corners;
	bool bBuilt = false;

	/** Keeps the parts made in game in memory */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Parts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> LeverHandles;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> LeverLights;

	/** One for each gate that can be closed at the same time */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> GateMeshes;
	TArray<int32> ShownGates;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ExitGate;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> ExitLight;

	/** Server only */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AInteractiveSpot>> LeverSpots;

	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<AInteractiveSpot>> GateSpots;

	TArray<float> GateTimes;
	bool bOpen = false;
};
