// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EscapeZone.generated.h"

class AFourFacingFearCharacter;
class UBoxComponent;
class UPointLightComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class USceneComponent;
class UStaticMeshComponent;

/**
 *  Exit of the house: the run is won once every connected player stands inside.
 *  If some of them are held by the boar, the others are sent to save them first.
 *  The one of the house leads to the cellar, as long as it is not solved.
 *  The pivot is at the center of the floor.
 */
UCLASS()
class FOURFACINGFEAR_API AEscapeZone : public AActor
{
	GENERATED_BODY()

public:

	AEscapeZone();

protected:

	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** True if all of them stand in the zone */
	bool AreInside(const TArray<AFourFacingFearCharacter*>& Players) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> ZoneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> Trigger;

	/** Green carpet on the floor, with an arrow that glows */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Marker;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPointLightComponent> Glow;

	/** Flat color material with a "Base Color" parameter */
	UPROPERTY(EditDefaultsOnly, Category="Escape")
	TObjectPtr<UMaterialInterface> FlatColorMaterial;
};
