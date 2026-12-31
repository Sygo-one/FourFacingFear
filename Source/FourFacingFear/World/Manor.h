// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Den/DenActor.h"
#include "Manor.generated.h"

class UPointLightComponent;

/**
 *  Two living rooms of an old house, side by side, and the hall behind their doors.
 *  Takes the place of the prototype rooms of the glyph puzzle, which stay in the level to edit it easily.
 *  The pivot is on the floor, at the center of the prototype rooms. Spawned by the puzzle.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API AManor : public ADenActor
{
	GENERATED_BODY()

public:

	AManor();

	virtual void Tick(float DeltaSeconds) override;

	/** Where the trapdoor opens for someone in one of the rooms: next to their door */
	FTransform GetHatchPlace(const FVector& Location) const;

	/** Dims the lamps, from 0 (off) to 1. Local to this machine */
	void SetLampMultiplier(float Multiplier) { LampMultiplier = Multiplier; }

protected:

	virtual void BeginPlay() override;

private:

	UPointLightComponent* AddLight(const FVector& Location, const FLinearColor& Color, float Intensity, float Radius);

	/** Of the chandeliers */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UPointLightComponent>> Lamps;

	/** The fires resist the darkness a little */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UPointLightComponent>> Fires;

	int32 NumLights = 0;
	float LampMultiplier = 1.0f;
};
