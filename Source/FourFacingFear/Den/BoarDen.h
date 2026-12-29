// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "BoarDen.generated.h"

class UAudioComponent;
class UPointLightComponent;
class USoundAttenuation;

/**
 *  Room of the boar, with its lamps and its music. The pivot is on the doorstep, and the room
 *  spreads along the X axis. The music can be heard from the end of the burrow.
 */
UCLASS()
class FOURFACINGFEAR_API ABoarDen : public ADenActor
{
	GENERATED_BODY()

public:

	ABoarDen();

	virtual void Tick(float DeltaSeconds) override;

	/** Where a player wakes up. Every index is a different place */
	FTransform GetArrival(int32 Index) const;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UPointLightComponent>> Lamps;

	/** Brightness of each lamp, in candelas */
	UPROPERTY(EditAnywhere, Category="Den", meta=(ClampMin="0"))
	float LampIntensity = 7.0f;

	UPROPERTY(EditAnywhere, Category="Den", meta=(ClampMin="0", ClampMax="1"))
	float MusicVolume = 0.14f;

private:

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Music;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> MusicAttenuation;
};
