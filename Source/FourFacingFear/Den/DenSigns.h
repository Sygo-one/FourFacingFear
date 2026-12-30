// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "DenSigns.generated.h"

/**
 *  Boards that hang above each game of the den and above the way out. The pivot is on the doorstep, like the den.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API ADenSigns : public ADenActor
{
	GENERATED_BODY()

public:

	ADenSigns();
};
