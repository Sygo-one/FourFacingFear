// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "InteractiveDoor.generated.h"

class USceneComponent;
class UStaticMeshComponent;

/**
 *  A door that any player can open or close.
 *  The server owns the open/closed state, each machine plays the rotation locally.
 */
UCLASS()
class FOURFACINGFEAR_API AInteractiveDoor : public AActor, public IInteractable
{
	GENERATED_BODY()

public:

	AInteractiveDoor();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Toggles the door (server only) */
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FString GetPrompt() const override;

	/** Unlocks and opens the door, typically when a puzzle is solved (server only) */
	void UnlockAndOpen();

protected:

	virtual void BeginPlay() override;

	/** Starts rotating towards the current state */
	UFUNCTION()
	void OnRep_IsOpen();

	/** Hinge yaw matching the current state */
	float GetTargetYaw() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> DoorRoot;

	/** Rotation point of the door */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> Hinge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	/** Hinge yaw when the door is open, in degrees */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door", meta=(ClampMin="-170", ClampMax="170"))
	float OpenAngle = 90.0f;

	/** Rotation speed, in degrees per second */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door", meta=(ClampMin="1"))
	float RotationSpeed = 32.0f;

	/** Current state, replicated to every client */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, ReplicatedUsing=OnRep_IsOpen, Category="Door")
	bool bIsOpen = false;

	/** If true, players cannot use the door until something unlocks it */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Replicated, Category="Door")
	bool bIsLocked = false;
};
