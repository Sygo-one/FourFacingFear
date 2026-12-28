// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Apparition.generated.h"

class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

/**
 *  Figure that shows up in front of a player and lunges at their face.
 *  Spawned locally, never replicated. The pivot is at its feet and it faces the X axis.
 *  The meshes are created by Tools/ImportMonster.bat.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API AApparition : public AActor
{
	GENERATED_BODY()

public:

	AApparition();

	/** Loads the meshes early, so that the game does not freeze when it shows up */
	static void LoadAssets(TArray<TObjectPtr<UObject>>& OutAssets);

	/** Dims the flashlights when it gets close, or its face would be all white */
	float GetFlashlightMultiplier() const;

	virtual void Tick(float DeltaSeconds) override;

protected:

	virtual void BeginPlay() override;

	UStaticMeshComponent* AddPart(FName PartName, USceneComponent* Parent, const FVector& Location);

	/** Places every part for the current age */
	void UpdatePose();

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> FigureRoot;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Base of the neck */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> Neck;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> LeftArm;

	/** Same mesh as the left one, mirrored */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> RightArm;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPointLightComponent> FaceLight;

	/** It starts moving as soon as it shows up */
	UPROPERTY(EditDefaultsOnly, Category="Apparition", meta=(Units="s"))
	float LungeDuration = 0.25f;

	/** Distance between the eyes of the player and its face at the end */
	UPROPERTY(EditDefaultsOnly, Category="Apparition", meta=(Units="cm"))
	float FaceDistance = 50.0f;

private:

	FTransform StartTransform;
	float Age = 0.0f;

	/** The shaking changes direction a few times per second, not at every frame */
	float TimeToNextJerk = 0.0f;
	FRotator HeadJerk = FRotator::ZeroRotator;
	float ArmJerk = 0.0f;
};
