// Four Facing Fear

#pragma once

#include "CoreMinimal.h"

class UFont;

/**
 *  Fonts of the game, read from Content/Fonts the first time they are used, then kept for good.
 *  Their extension is .font so that the editor does not try to import them.
 */
struct FHandFonts
{
	/** Easy to read, even when it is small. Null if the file is missing */
	static UFont* GetText();

	/** Thick marker for the big words */
	static UFont* GetTitle();

	/** Same letters as on the signs of the den */
	static UFont* GetSign();
};
