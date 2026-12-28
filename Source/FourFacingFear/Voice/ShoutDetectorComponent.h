// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShoutDetectorComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnShout);

/**
 *  Notices when the local player shouts in the microphone.
 *  Every microphone is different, so a shout is compared to the usual voice of the player.
 */
UCLASS()
class FOURFACINGFEAR_API UShoutDetectorComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UShoutDetectorComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	FOnShout OnShout;

protected:

	/** How many times louder than the usual voice a shout is */
	UPROPERTY(EditAnywhere, Category="Shout", meta=(ClampMin="1"))
	float ShoutRatio = 2.0f;

	/** Nothing quieter than this is a shout, from 0 to 1 */
	UPROPERTY(EditAnywhere, Category="Shout", meta=(ClampMin="0", ClampMax="1"))
	float MinShoutLevel = 0.15f;

	/** How long the voice must stay loud. Ignores the coughs and the bumps on the microphone */
	UPROPERTY(EditAnywhere, Category="Shout", meta=(ClampMin="0", Units="s"))
	float MinShoutDuration = 0.35f;

private:

	/** Usual level of the player while talking */
	float UsualLevel = 0.1f;

	float LoudDuration = 0.0f;

	/** Avoids reporting the same shout several times */
	float TimeToNextShout = 0.0f;
};
