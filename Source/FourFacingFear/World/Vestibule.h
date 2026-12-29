// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Den/DenActor.h"
#include "Vestibule.generated.h"

/**
 *  Closed hall between the two rooms of the glyph puzzle and the way down to the cellar.
 *  The pivot is on the floor, between the two rooms, and the hall is along the X axis.
 *  Spawned by the puzzle, so that nothing has to be placed in the level.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API AVestibule : public ADenActor
{
	GENERATED_BODY()

public:

	AVestibule();

private:

	/** Adds a part with a unique name */
	UStaticMeshComponent* AddPart(const TCHAR* MeshName, const FVector& Location, double Yaw = 0.0);
	void AddLamp(const FVector& Location);

	int32 NumParts = 0;
};
