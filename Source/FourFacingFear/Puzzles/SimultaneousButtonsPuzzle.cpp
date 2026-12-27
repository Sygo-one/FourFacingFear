// Four Facing Fear

#include "SimultaneousButtonsPuzzle.h"
#include "FourFacingFear.h"
#include "PuzzleButton.h"

void ASimultaneousButtonsPuzzle::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		return;
	}

	if (Buttons.IsEmpty())
	{
		UE_LOG(LogFourFacingFear, Warning, TEXT("'%s' has no button assigned."), *GetNameSafe(this));
	}

	for (APuzzleButton* Button : Buttons)
	{
		if (IsValid(Button))
		{
			Button->OnPressed.AddUObject(this, &ASimultaneousButtonsPuzzle::HandleButtonPressed);
			Button->OnReleased.AddUObject(this, &ASimultaneousButtonsPuzzle::HandleButtonReleased);
		}
	}
}

void ASimultaneousButtonsPuzzle::HandleButtonPressed()
{
	if (IsSolved())
	{
		return;
	}

	for (const APuzzleButton* Button : Buttons)
	{
		if (!IsValid(Button) || !Button->IsPressed())
		{
			return;
		}
	}

	for (APuzzleButton* Button : Buttons)
	{
		Button->LockPressed();
	}

	Solve();
}

void ASimultaneousButtonsPuzzle::HandleButtonReleased()
{
	Fail();
}
