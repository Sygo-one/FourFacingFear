// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FourFacingFearHUD.generated.h"

/**
 *  Placeholder HUD: center dot, what the interact key does, messages, wallet of the den and
 *  keys of the burrow. Meant to be replaced by a UMG widget later.
 */
UCLASS()
class FOURFACINGFEAR_API AFourFacingFearHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void DrawHUD() override;

protected:

	/** Text with a shadow, centered on the screen. Y and OffsetX are fractions of the height */
	void DrawCenteredText(const FString& Text, const FLinearColor& Color, float Y, float Scale, float OffsetX = 0.0f);

	/** Countdown and result of the run */
	void DrawRun();

	/** What the player is looking at */
	void DrawPrompt();

	/** Arm wrestling: balance for everyone in the den, rules and moves for the player */
	void DrawMatch();

	/** Bar centered on the screen. Y and the size are fractions of the height */
	FBox2D DrawBar(float Y, float Width, float Height);

	/** Wallet or keys, depending on where the player is */
	void DrawPlace();

	/** Who talks in the walkie-talkies, and the levers of the cellar */
	void DrawRadio();
	void DrawCellar();
};
