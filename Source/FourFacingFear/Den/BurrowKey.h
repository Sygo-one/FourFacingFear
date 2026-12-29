// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractiveSpot.h"
#include "BurrowKey.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/**
 *  Key hidden in the burrow. Jingles from time to time, so that it can be found by ear.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API ABurrowKey : public AInteractiveSpot
{
	GENERATED_BODY()

public:

	ABurrowKey();

	virtual void Tick(float DeltaSeconds) override;

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> KeyMesh;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPointLightComponent> Glow;

private:

	float TimeToNextJingle = 1.0f;
};
