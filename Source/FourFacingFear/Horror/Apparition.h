// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Apparition.generated.h"

class UMaterialInterface;
class UPointLightComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 *  Placeholder figure that shows up for a moment in front of a player.
 *  Spawned locally, never replicated. The pivot is at its feet and it faces the X axis.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API AApparition : public AActor
{
	GENERATED_BODY()

public:

	AApparition();

	virtual void Tick(float DeltaSeconds) override;

protected:

	virtual void BeginPlay() override;

	UStaticMeshComponent* AddPart(FName PartName, UStaticMesh* Mesh, const FVector& Center, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> FigureRoot;

	/** Moves the whole figure when it trembles */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> Body;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPointLightComponent> FaceLight;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> DarkParts;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> PaleParts;

	/** Flat color material with a "Base Color" parameter */
	UPROPERTY(EditDefaultsOnly, Category="Apparition")
	TObjectPtr<UMaterialInterface> FlatColorMaterial;
};
