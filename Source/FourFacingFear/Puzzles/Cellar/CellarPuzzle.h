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

UENUM()
enum class EObjectState : uint8
{
	Ready,

	/** Will work soon, or someone is inside */
	Armed,

	/** Cannot be used for a while */
	Resting
};

/**
 *  The players split up. The explorers look for two levers in a dark cellar, different every time.
 *  Each lever moves the walls, and both of them are needed to reach the room of the key. The key opens the
 *  way out, and falls on the floor if its owner is caught.
 *  The guides stay in front of a map that shows the rooms, the levers and the creature, but not the
 *  explorers, and close gates in front of it. A long corridor keeps them too far apart to hear each
 *  other without the walkie-talkies, and anybody can walk through it to change roles.
 *  The objects of the rooms help the players against the creature: hiding places, passages and traps,
 *  each kind with its own color in the rooms and on the map.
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

	static constexpr int32 NumLevers = 2;
	static constexpr int32 MaxClosedGates = 2;
	static constexpr float GateDuration = 20.0f;

	/** Time to repair a gate broken by the creature */
	static constexpr float RepairDuration = 30.0f;

	/** Pulls every lever */
	virtual void Skip() override;

	/** The players have arrived: releases the creature (server only) */
	void Open();
	bool IsOpen() const { return bOpen; }

	/** Where a player arrives, in the map room. Every index is a different place */
	FTransform GetArrival(int32 Index) const;

	/** True anywhere in the cellar, map room included */
	bool Contains(const FVector& Location) const;

	/** Where the trapdoor to the captives opens: in the map room, where the creature never comes */
	FTransform GetHatchPlace() const;

	/** The maze as it is now. It is another one after each lever */
	const FMazeGrid& GetGrid() const { return Grids[FMath::Clamp(MazeStage, 0, Grids.Num() - 1)]; }
	int32 GetMazeStage() const { return MazeStage; }

	/** The key can be on the floor, carried, or used. The location is in the space of this actor */
	bool IsKeyOnFloor() const { return !KeyHolder && !IsSolved(); }
	const FVector& GetKeyLocation() const { return KeyLocation; }
	const AFourFacingFearCharacter* GetKeyHolder() const { return KeyHolder; }

	/** First room of the maze. The creature never goes there */
	static FIntPoint GetEntrance() { return FIntPoint(0, GridSizeY / 2); }

	/** Center of a room on the floor, and room at a location. In the space of this actor */
	static FVector GetCellCenter(const FIntPoint& Cell);
	bool FindCell(const FVector& LocalLocation, FIntPoint& OutCell) const;

	/** Nothing in the entrance, in the rooms of the levers and of the key, and in a quarter of the other ones */
	bool HasObject(const FIntPoint& Cell) const { return Landmarks[GetGrid().GetIndex(Cell)] != INDEX_NONE; }

	/** Pictures of the map: object that makes a room recognizable, and color of its effect */
	FString GetObjectName(const FIntPoint& Cell) const;
	FString GetObjectDisc(const FIntPoint& Cell) const;

	const TArray<FIntPoint>& GetLeverCells() const { return LeverCells; }
	bool IsLeverPulled(int32 Index) const { return (PulledLevers & (1 << Index)) != 0; }
	int32 GetNumPulled() const;

	/** Gates closed by the guides. -1 for the ones that are not used */
	const TArray<int32>& GetClosedGates() const { return ClosedGates; }

	/** True if there is a way from a room to the next one, even behind a gate. Never through the entrance */
	bool CanCreaturePass(const FIntPoint& Cell, const FIntPoint& Step) const;
	bool IsGateClosed(const FIntPoint& Cell, const FIntPoint& Step) const;

	/** The gate falls in the direction of the step, and cannot be used for a while (server only) */
	void BreakGate(int32 Gate, const FIntPoint& Step);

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
	void PickLandmarks(const FRandomStream& Random);

	/** Adds rooms without an object to the ones that are given */
	void AddEmptyCells(TArray<FIntPoint>& Cells) const;
	void DigMazes(const FRandomStream& Random);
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

	UFUNCTION()
	void OnRep_MazeStage();

	UFUNCTION()
	void OnRep_KeyHolder();

	/** The walls start moving (server only) */
	void ChangeMaze();

	/** Slides the walls and the arches, and keeps the players out of them */
	void UpdateWalls(float DeltaSeconds);
	void PushPlayersAway(int32 Gate) const;

	/** Puts the key on the floor (server only) */
	void DropKey(const FVector& LocalLocation);
	void HandleKeyTaken(AInteractiveSpot* Spot, APawn* Player);
	void HandleExitUsed(AInteractiveSpot* Spot, APawn* Player);

	/** Drops the key if its owner has left, and shows it, on every machine */
	void UpdateKey();

	void HandleLeverUsed(AInteractiveSpot* Spot, APawn* Player);
	void HandleGateUsed(AInteractiveSpot* Spot, APawn* Player);
	void HandleObjectUsed(AInteractiveSpot* Spot, APawn* Player);

	/** Goes out of another passage, nobody knows which one */
	void Teleport(AFourFacingFearCharacter* Player, const FIntPoint& From) const;

	/** Shakes the object, with its sound and its line. Called when it is used, then when it works */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastUseObject(int32 CellIndex, bool bWorks, APawn* Player);

	/** Server only */
	void SetObjectState(int32 Index, EObjectState NewState, float Duration);
	void UpdateObjectStates(float DeltaSeconds);

	void UpdateObjects(float DeltaSeconds);

	/** Hides every light during a blackout */
	void UpdateBlackout();

	/** The gate mesh falls on the floor. Forwards is along its Y axis */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastBreakGate(int32 Slot, int32 Gate, bool bForwards);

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
	void AddSign(const FString& Text, const FVector& Location, double Yaw, float Size);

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

	/** Number of times the walls have moved */
	UPROPERTY(ReplicatedUsing=OnRep_MazeStage)
	int32 MazeStage = 0;

	/** By cell */
	UPROPERTY(Replicated)
	TArray<EObjectState> ObjectStates;

	UPROPERTY(ReplicatedUsing=OnRep_KeyHolder)
	TObjectPtr<AFourFacingFearCharacter> KeyHolder;

	UPROPERTY(Replicated)
	FVector KeyLocation = FVector::ZeroVector;

private:

	/** One for each stage */
	TArray<FMazeGrid> Grids;

	/** Room of the key, closed until the last stage */
	FIntPoint VaultCell = FIntPoint::ZeroValue;
	TArray<FIntPoint> LeverCells;

	/** By cell. Index of the object, and corner where it stands */
	TArray<int32> Landmarks;
	TArray<int32> Corners;
	bool bBuilt = false;

	/** Objects by cell, and time since each one was used */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ObjectMeshes;
	TArray<float> ObjectAges;
	TArray<float> ObjectStrengths;
	TArray<float> ObjectIdleTimes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> ObjectLights;

	/** Keeps the parts made in game in memory */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Parts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> LeverHandles;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> LeverLights;

	/** One wall and one arch between each pair of rooms: one of them is always hidden in the floor or above the ceiling */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> MovingWalls;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> MovingArches;

	/** By instance: gate, and how much it is open, from 0 to 1 */
	TArray<int32> MovingGates;
	TArray<float> MovingAlphas;
	bool bWallsMoving = false;
	bool bBlackout = false;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> KeyMesh;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> KeyLight;

	/** One for each gate that can be closed at the same time */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> GateMeshes;
	TArray<int32> ShownGates;

	/** Time since each gate mesh fell, or -1, and angle on the floor */
	TArray<float> FallAges;
	TArray<double> FallAngles;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ExitGate;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> ExitLight;

	/** Server only */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AInteractiveSpot>> LeverSpots;

	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<AInteractiveSpot>> GateSpots;

	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<AInteractiveSpot>> ObjectSpots;

	/** Time left in the state of each object */
	TArray<float> ObjectTimes;

	/** Players inside the objects, by cell, and the ones that the creature saw */
	TMap<int32, TWeakObjectPtr<AFourFacingFearCharacter>> HiddenPlayers;
	TArray<TWeakObjectPtr<AFourFacingFearCharacter>> SeenPlayers;

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> KeySpot;

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> ExitSpot;

	/** Last known place of the player who has the key */
	FVector HolderLocation = FVector::ZeroVector;
	FTimerHandle MazeTimerHandle;

	TArray<float> GateTimes;

	/** Broken gates, and time left before they can be used again */
	TMap<int32, float> BrokenGates;
	bool bOpen = false;
};
