// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FootstepComponent.generated.h"

class ACharacter;
class USoundWave;

/**
 *  Footsteps of a character, played on every machine from its movement.
 *  Sometimes, the local player also hears one step too many right after stopping.
 */
UCLASS(ClassGroup=(Horror), meta=(BlueprintSpawnableComponent))
class FOURFACINGFEAR_API UFootstepComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UFootstepComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:

	/** Distance between two steps, in cm */
	UPROPERTY(EditAnywhere, Category="Footsteps", meta=(ClampMin="10"))
	float StrideLength = 210.0f;

	/** Volume of our own steps */
	UPROPERTY(EditAnywhere, Category="Footsteps", meta=(ClampMin="0"))
	float OwnVolume = 0.4f;

	/** Volume of the steps of the others */
	UPROPERTY(EditAnywhere, Category="Footsteps", meta=(ClampMin="0"))
	float OtherVolume = 0.8f;

	/** Chance to hear steps behind us after stopping, from 0 to 1. Up to three times more when the house is angry */
	UPROPERTY(EditAnywhere, Category="Footsteps", meta=(ClampMin="0", ClampMax="1"))
	float ExtraStepChance = 0.12f;

	/** Shortest walk that can be followed by an extra step */
	UPROPERTY(EditAnywhere, Category="Footsteps", meta=(ClampMin="0", Units="s"))
	float MinWalkDuration = 2.5f;

private:

	void PlayStep(const FVector& Location, float Volume);
	void PlayExtraStep();
	void HandleStopped(const ACharacter& Character);

	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundWave>> StepSounds;

	int32 LastSoundIndex = INDEX_NONE;
	float DistanceSinceStep = 0.0f;
	float WalkDuration = 0.0f;

	int32 NumExtraSteps = 0;
	FTimerHandle ExtraStepTimerHandle;
};
