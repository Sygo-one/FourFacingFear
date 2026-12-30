// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "BoarTable.generated.h"

class AInteractiveSpot;

/**
 *  Table of the boar, with the box to pay and leave. The players stand on the -X side.
 *  Also brings the games that are not in the level: arm wrestling, beer duel, blackjack, and the spy screen.
 */
UCLASS()
class FOURFACINGFEAR_API ABoarTable : public ADenActor
{
	GENERATED_BODY()

public:

	ABoarTable();

protected:

	virtual void BeginPlay() override;

	void HandlePay(AInteractiveSpot* Spot, APawn* Player);

private:

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> PaySpot;
};
