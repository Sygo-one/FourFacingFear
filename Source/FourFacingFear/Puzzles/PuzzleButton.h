// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "PuzzleButton.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE(FOnPuzzleButtonEvent);

/**
 *  A button that stays pressed for a short time, then pops back out.
 *  Its local X axis points towards the player.
 */
UCLASS()
class FOURFACINGFEAR_API APuzzleButton : public AActor, public IInteractable
{
	GENERATED_BODY()

public:

	APuzzleButton();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

	bool IsPressed() const { return bIsPressed; }

	/** Keeps the button pressed for good (server only) */
	void LockPressed();

	/** Broadcast on the server each time the button gets pressed */
	FOnPuzzleButtonEvent OnPressed;

	/** Broadcast on the server when the button pops back out */
	FOnPuzzleButtonEvent OnReleased;

protected:

	virtual void BeginPlay() override;

	void Release();

	/** Applies position and color for the current state */
	UFUNCTION()
	void OnRep_IsPressed();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> ButtonRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> ButtonMesh;

	/** How long the button stays pressed, which is the time window left to the other player */
	UPROPERTY(EditAnywhere, Category="Puzzle", meta=(ClampMin="0.1", Units="s"))
	float PressDuration = 3.0f;

	UPROPERTY(ReplicatedUsing=OnRep_IsPressed)
	bool bIsPressed = false;

	/** Flat color material with a "Base Color" parameter */
	UPROPERTY(EditDefaultsOnly, Category="Puzzle")
	TObjectPtr<UMaterialInterface> FlatColorMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ButtonMaterial;

	FTimerHandle ReleaseTimerHandle;
};
