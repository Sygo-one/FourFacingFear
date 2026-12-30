// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "BoarTable.generated.h"

class AInteractiveSpot;

/**
 *  Table of the boar. The players stand on the -X side.
 *  Also brings what is not in the level: arm wrestling, beer duel, blackjack, spy screen, signs, and the door
 *  where the players pay to leave.
 */
UCLASS()
class FOURFACINGFEAR_API ABoarTable : public ADenActor
{
	GENERATED_BODY()

public:

	ABoarTable();

	/** Middle of the door, where the players pay and leave */
	FVector GetWayOut() const;

protected:

	virtual void BeginPlay() override;

	void RefreshPayPrompt();
	void HandlePay(AInteractiveSpot* Spot, APawn* Player);

private:

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> PaySpot;

	FTimerHandle PayTimerHandle;
};
