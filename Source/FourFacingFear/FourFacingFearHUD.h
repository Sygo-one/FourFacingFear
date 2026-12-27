// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FourFacingFearHUD.generated.h"

/**
 *  Placeholder HUD: countdown at the top of the screen and a center dot to aim at interactables.
 *  Meant to be replaced by a UMG widget later.
 */
UCLASS()
class FOURFACINGFEAR_API AFourFacingFearHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void DrawHUD() override;
};
