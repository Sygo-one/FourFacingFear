// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractiveSpot.h"
#include "BurrowHatch.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/**
 *  Trapdoor to the burrow. Shows up in the house when the players who are left need it.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API ABurrowHatch : public AInteractiveSpot
{
	GENERATED_BODY()

public:

	ABurrowHatch();

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> HatchMesh;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPointLightComponent> Glow;
};
