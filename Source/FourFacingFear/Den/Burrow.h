// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "Burrow.generated.h"

class ABurrowKey;
class AInteractiveSpot;
class UInstancedStaticMeshComponent;
class UPointLightComponent;

/**
 *  Maze between the house and the den, different every time. The rescuers must find the keys
 *  of the door before they can save the others.
 *  The pivot is on the doorstep of the den, and the maze spreads along the -X axis.
 *  Every machine builds the same maze from the same seed.
 */
UCLASS()
class FOURFACINGFEAR_API ABurrow : public ADenActor
{
	GENERATED_BODY()

public:

	ABurrow();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Builds a new maze and hides the keys (server only) */
	void Open();

	/** Removes everything and closes the door (server only) */
	void Close();

	/** Where a rescuer starts. Every index is a different place */
	FTransform GetEntrance(int32 Index) const;

	int32 GetNumKeys() const { return NumKeys; }
	static constexpr int32 GetNumLocks() { return NumLocks; }
	bool IsDoorOpen() const { return bDoorOpen; }

protected:

	static constexpr int32 NumLocks = 3;

	/** Cells on each side. Must be odd, the door is in the middle */
	static constexpr int32 GridSize = 9;
	static constexpr float CellSize = 300.0f;

	virtual void BeginPlay() override;

	/** Digs the maze. Open walls are stored by cell: X is the one towards the door, Y the one on the right */
	void Dig();

	UFUNCTION()
	void OnRep_Seed();

	UFUNCTION()
	void OnRep_NumKeys();

	UFUNCTION()
	void OnRep_DoorOpen();

	/** Dead ends far from the entrance, from the door and from each other */
	TArray<FIntPoint> PickKeyCells() const;

	/** Number of steps from a cell to all the others */
	TArray<int32> GetDistances(const FIntPoint& Start) const;

	void HandleKeyTaken(AInteractiveSpot* Spot, APawn* Player);
	void HandleDoorUsed(AInteractiveSpot* Spot, APawn* Player);
	void RefreshDoorPrompt();

	/** Center of a cell on the floor, relative to the pivot */
	static FVector GetCellLocation(const FIntPoint& Cell);
	static int32 GetCellIndex(const FIntPoint& Cell) { return Cell.Y * GridSize + Cell.X; }
	static bool IsInside(const FIntPoint& Cell);
	bool IsPassage(const FIntPoint& Cell, const FIntPoint& Step) const;
	void AddPassage(const FIntPoint& Cell, const FIntPoint& Step);

	UInstancedStaticMeshComponent* AddInstances(FName ComponentName);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UInstancedStaticMeshComponent> Walls;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UInstancedStaticMeshComponent> Floors;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UInstancedStaticMeshComponent> Ceilings;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UInstancedStaticMeshComponent> Posts;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> DoorHinge;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Padlocks;

	/** Small light above the door */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPointLightComponent> DoorLight;

	/** 0 while the burrow is closed */
	UPROPERTY(ReplicatedUsing=OnRep_Seed)
	int32 Seed = 0;

	UPROPERTY(ReplicatedUsing=OnRep_NumKeys)
	int32 NumKeys = 0;

	UPROPERTY(ReplicatedUsing=OnRep_DoorOpen)
	bool bDoorOpen = false;

private:

	TArray<bool> OpenTowardsDoor;
	TArray<bool> OpenTowardsRight;

	/** Only filled on the server */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ABurrowKey>> Keys;

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> DoorSpot;
};
