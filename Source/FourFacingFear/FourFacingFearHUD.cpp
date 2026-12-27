// Four Facing Fear

#include "FourFacingFearHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "FourFacingFearGameState.h"

void AFourFacingFearHUD::DrawHUD()
{
	Super::DrawHUD();

	const UWorld* World = GetWorld();
	const AFourFacingFearGameState* EscapeState = World ? World->GetGameState<AFourFacingFearGameState>() : nullptr;

	if (!Canvas || !EscapeState)
	{
		return;
	}

	// center dot
	const float DotSize = 4.0f;
	DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.7f), (Canvas->ClipX - DotSize) * 0.5f, (Canvas->ClipY - DotSize) * 0.5f, DotSize, DotSize);

	// countdown
	const int32 TotalSeconds = FMath::CeilToInt32(EscapeState->GetRemainingTime());
	const FString TimeText = FString::Printf(TEXT("%02d:%02d"), TotalSeconds / 60, TotalSeconds % 60);

	FString Text;
	FLinearColor Color = FLinearColor::White;

	switch (EscapeState->GetPhase())
	{
	case EEscapePhase::InProgress:
	{
		if (!EscapeState->HasTimeLimit())
		{
			return;
		}

		Text = TimeText;

		// last minute warning
		if (TotalSeconds <= 60)
		{
			Color = FLinearColor::Red;
		}
		break;
	}
	case EEscapePhase::TimeUp:
		Text = TEXT("TIME'S UP");
		Color = FLinearColor::Red;
		break;
	case EEscapePhase::Escaped:
		Text = EscapeState->HasTimeLimit() ? FString::Printf(TEXT("YOU ESCAPED! %s LEFT"), *TimeText) : FString(TEXT("YOU ESCAPED!"));
		Color = FLinearColor::Green;
		break;
	default:
		return;
	}

	UFont* Font = GEngine->GetLargeFont();
	const float TextScale = 2.0f;
	float TextWidth = 0.0f;
	float TextHeight = 0.0f;

	GetTextSize(Text, TextWidth, TextHeight, Font, TextScale);
	DrawText(Text, Color, (Canvas->ClipX - TextWidth) * 0.5f, 30.0f, Font, TextScale);
}
