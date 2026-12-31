// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "DenSink.generated.h"

class AInteractiveSpot;

/**
 *  Dirty dishes of the boar. Pays very little, but nobody can stay stuck without money.
 */
UCLASS()
class FOURFACINGFEAR_API ADenSink : public ADenActor
{
	GENERATED_BODY()

public:

	ADenSink();

	virtual void Tick(float DeltaSeconds) override;
	virtual bool IsNoisy() const override { return ScrubTime < 1.5f; }

protected:

	virtual void BeginPlay() override;

	void HandleScrub(AInteractiveSpot* Spot, APawn* Player);
	void RefreshPrompt();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastScrub(APawn* Player, bool bFinished);

	/** Moves the arm that holds the sponge, from the shoulder of the player who washes */
	void UpdateArm(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Plate;

	/** Hand with the sponge, and the rest of the arm */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Forearm;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Sleeve;

	/** Key presses needed to clean a plate */
	UPROPERTY(EditAnywhere, Category="Dishes", meta=(ClampMin="1"))
	int32 ScrubsPerPlate = 10;

	UPROPERTY(EditAnywhere, Category="Dishes", meta=(ClampMin="1"))
	int32 PlatePrice = 10;

	/** Players who have this much money must gamble it instead */
	UPROPERTY(EditAnywhere, Category="Dishes", meta=(ClampMin="1"))
	int32 MaxMoney = 30;

private:

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> ScrubSpot;

	int32 NumScrubs = 0;
	float ScrubTime = 100.0f;

	/** Who scrubbed last, and where the sponge is, from -1 to 1. On every machine */
	TWeakObjectPtr<APawn> Washer;
	float SpongeTarget = 1.0f;
	float SpongePlace = 0.0f;
	bool bHidesOwnArms = false;
};
