// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "StudioSpot.generated.h"

class AStudioPuzzle;
class UBoxComponent;

UENUM()
enum class EStudioSpot : uint8
{
	Place,
	Prop,
	Pile,
	Camera
};

/**
 *  Invisible box on a part of the photo studio. What it does depends on the player who looks at it, so the
 *  texts come from the puzzle, which is its owner. Spawned by the server.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API AStudioSpot : public AActor, public IInteractable
{
	GENERATED_BODY()

public:

	AStudioSpot();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual void UseAction(EActionKey Key, APawn* InstigatorPawn) override;
	virtual FString GetPrompt() const override;
	virtual FString GetActionPrompt(EActionKey Key) const override;
	virtual bool IsUsable() const override;
	virtual FVector GetMarkerOffset() const override;

	/** The location and the size are relative to the puzzle (server only) */
	static AStudioSpot* SpawnOn(AStudioPuzzle* Studio, EStudioSpot SpotKind, int32 SpotIndex, const FVector& Location, const FVector& SpotSize);

protected:

	/** For the player of this machine. Starts with ! if it is only an explanation */
	FString Describe(bool bGrab) const;

	/** True on a figure, whose pose changes with a left click */
	bool IsOnFigure() const;

	UFUNCTION()
	void OnRep_Size();

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(ReplicatedUsing=OnRep_Size)
	FVector Size = FVector(40.0, 40.0, 40.0);

	UPROPERTY(Replicated)
	EStudioSpot Kind = EStudioSpot::Place;

	/** Place or accessory */
	UPROPERTY(Replicated)
	int32 Index = 0;
};
