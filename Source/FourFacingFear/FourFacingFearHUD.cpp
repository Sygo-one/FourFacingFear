// Four Facing Fear

#include "FourFacingFearHUD.h"
#include "Den/ArmWrestling.h"
#include "Den/Burrow.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearGameState.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Interaction/Interactable.h"
#include "Interaction/InteractiveSpot.h"
#include "Puzzles/Cellar/CellarPuzzle.h"
#include "Settings/FourFacingFearSettings.h"

void AFourFacingFearHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || !GetWorld())
	{
		return;
	}

	DrawRun();

	// center dot
	const float DotSize = 4.0f;
	DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.7f), (Canvas->ClipX - DotSize) * 0.5f, (Canvas->ClipY - DotSize) * 0.5f, DotSize, DotSize);

	DrawPrompt();
	DrawPlace();
	DrawMatch();
	DrawCellar();
	DrawRadio();

	if (const AFourFacingFearPlayerController* PlayerController = Cast<AFourFacingFearPlayerController>(GetOwningPlayerController()))
	{
		DrawCenteredText(PlayerController->GetMessage(), PlayerController->GetMessageColor(), 0.3f, 1.8f);
		DrawCenteredText(PlayerController->GetSubtitle(), FLinearColor(1.0f, 0.9f, 0.7f), 0.86f, 1.3f);
	}
}

void AFourFacingFearHUD::DrawCenteredText(const FString& Text, const FLinearColor& Color, float Y, float Scale, float OffsetX)
{
	if (Text.IsEmpty())
	{
		return;
	}

	// Same size on every screen
	const float TextScale = Scale * Canvas->ClipY / 1080.0f;
	UFont* Font = GEngine->GetLargeFont();
	float TextWidth = 0.0f;
	float TextHeight = 0.0f;
	GetTextSize(Text, TextWidth, TextHeight, Font, TextScale);

	const float ScreenX = (Canvas->ClipX - TextWidth) * 0.5f + Canvas->ClipY * OffsetX;
	const float ScreenY = Canvas->ClipY * Y - TextHeight * 0.5f;
	DrawText(Text, FLinearColor(0.0f, 0.0f, 0.0f, 0.8f), ScreenX + 2.0f, ScreenY + 2.0f, Font, TextScale);
	DrawText(Text, Color, ScreenX, ScreenY, Font, TextScale);
}

void AFourFacingFearHUD::DrawPrompt()
{
	if (AArmWrestling::GetMatchOf(GetOwningPawn()))
	{
		return;
	}

	const AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(GetOwningPawn());
	const IInteractable* Interactable = Character ? Cast<IInteractable>(Character->FindInteractable()) : nullptr;
	const FString Prompt = Interactable ? Interactable->GetPrompt() : FString();
	const UFourFacingFearSettings* GameSettings = GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();

	if (!Prompt.IsEmpty() && GameSettings)
	{
		const FString KeyName = GameSettings->GetKey(EGameKey::Interact).GetDisplayName().ToString();
		const AInteractiveSpot* Spot = Cast<AInteractiveSpot>(Character->FindInteractable());
		if (Spot && Spot->IsBetting())
		{
			const FString FiftyName = GameSettings->GetKey(EGameKey::BetFifty).GetDisplayName().ToString();
			const FString TakeBackName = GameSettings->GetKey(EGameKey::TakeBack).GetDisplayName().ToString();
			DrawCenteredText(Prompt, FLinearColor::White, 0.57f, 1.2f);
			DrawCenteredText(FString::Printf(TEXT("[%s] +10     [%s] +50     [%s] Take back"), *KeyName, *FiftyName, *TakeBackName), FLinearColor(1.0f, 0.78f, 0.3f), 0.605f, 1.2f);
			return;
		}
		if (Spot && Spot->IsAlternating())
		{
			// The key to press now is the big one
			const FString SecondName = GameSettings->GetKey(EGameKey::BetFifty).GetDisplayName().ToString();
			const bool bSecond = Spot->IsSecondKeyNext();
			const FLinearColor Next(1.0f, 0.78f, 0.3f);
			const FLinearColor Other(0.45f, 0.45f, 0.45f);
			DrawCenteredText(Prompt, FLinearColor::White, 0.57f, 1.2f);
			DrawCenteredText(FString::Printf(TEXT("[%s]"), *KeyName), bSecond ? Other : Next, 0.62f, bSecond ? 1.3f : 2.2f, -0.04f);
			DrawCenteredText(FString::Printf(TEXT("[%s]"), *SecondName), bSecond ? Next : Other, 0.62f, bSecond ? 2.2f : 1.3f, 0.04f);
			return;
		}
		DrawCenteredText(FString::Printf(TEXT("[%s]  %s"), *KeyName, *Prompt), FLinearColor::White, 0.57f, 1.2f);
	}
}

FBox2D AFourFacingFearHUD::DrawBar(float Y, float Width, float Height)
{
	const FVector2D Size(Canvas->ClipY * Width, Canvas->ClipY * Height);
	const FVector2D Corner((Canvas->ClipX - Size.X) * 0.5, Canvas->ClipY * Y - Size.Y * 0.5);
	const float Border = 3.0f;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f), Corner.X - Border, Corner.Y - Border, Size.X + Border * 2.0f, Size.Y + Border * 2.0f);
	return FBox2D(Corner, Corner + Size);
}

void AFourFacingFearHUD::DrawMatch()
{
	if (AFourFacingFearPlayerState::GetLocalPlace(GetWorld()) != EPlayerPlace::Den)
	{
		return;
	}

	const AArmWrestling* Match = ADenActor::Find<AArmWrestling>(GetWorld());
	if (!Match || Match->GetState() == EWrestlingState::Idle)
	{
		return;
	}

	const bool bPlaying = AArmWrestling::GetMatchOf(GetOwningPawn()) != nullptr;
	const FLinearColor Good(0.25f, 0.9f, 0.3f);
	const FLinearColor Bad(0.9f, 0.18f, 0.12f);
	const UFourFacingFearSettings* GameSettings = GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();
	const FString KeyName = GameSettings ? GameSettings->GetKey(EGameKey::Jump).GetDisplayName().ToString() : FString();

	if (Match->GetState() == EWrestlingState::Countdown)
	{
		if (bPlaying)
		{
			DrawCenteredText(FString::Printf(TEXT("HE PUSHES: PRESS [%s] WHEN THE WHITE LINE IS IN THE GREEN"), *KeyName), FLinearColor::White, 0.18f, 1.4f);
			DrawCenteredText(FString::Printf(TEXT("HE IS TIRED: PRESS [%s] AS FAST AS YOU CAN"), *KeyName), FLinearColor::White, 0.22f, 1.4f);
		}

		const int32 SecondsLeft = FMath::CeilToInt32(Match->GetCountdown());
		if (SecondsLeft <= 3)
		{
			DrawCenteredText(FString::FromInt(SecondsLeft), FLinearColor::White, 0.4f, 4.0f);
		}
		return;
	}

	// The player's side is green, and grows when they are winning
	const FBox2D Bar = DrawBar(0.13f, 0.6f, 0.022f);
	const float Width = Bar.GetSize().X;
	const float Height = Bar.GetSize().Y;
	const float Share = FMath::Clamp(0.5f + 0.5f * Match->GetShownBalance(), 0.0f, 1.0f);
	DrawRect(Good, Bar.Min.X, Bar.Min.Y, Width * Share, Height);
	DrawRect(Bad, Bar.Min.X + Width * Share, Bar.Min.Y, Width * (1.0f - Share), Height);
	DrawRect(FLinearColor::White, Bar.Min.X + Width * Share - 2.0f, Bar.Min.Y - 5.0f, 4.0f, Height + 10.0f);

	if (!bPlaying || Match->GetState() != EWrestlingState::Fight)
	{
		return;
	}

	DrawCenteredText(Match->GetOutcomeText(), Match->IsOutcomeGood() ? Good : Bad, 0.66f, 2.2f);

	if (Match->IsAnswered())
	{
		return;
	}

	if (Match->GetMove() == EBoarMove::Tired)
	{
		DrawCenteredText(FString::Printf(TEXT("[%s]  FASTER!"), *KeyName), Good, 0.72f, 2.4f);
	}
	else
	{
		const FBox2D Timing = DrawBar(0.72f, 0.45f, 0.03f);
		const float TimingWidth = Timing.GetSize().X;
		const float TimingHeight = Timing.GetSize().Y;
		const FVector2D Window = Match->GetWindow();
		DrawRect(FLinearColor(0.25f, 0.22f, 0.2f), Timing.Min.X, Timing.Min.Y, TimingWidth, TimingHeight);
		DrawRect(Good, Timing.Min.X + TimingWidth * Window.X, Timing.Min.Y, TimingWidth * (Window.Y - Window.X), TimingHeight);

		// The trail fills the gaps between two frames
		constexpr int32 NumSlices = 8;
		constexpr float SliceDuration = 0.006f;
		for (int32 Index = NumSlices; Index > 0; --Index)
		{
			const float From = Match->GetMoveProgress(Index * SliceDuration);
			const float To = Match->GetMoveProgress((Index - 1) * SliceDuration);
			const float Alpha = 0.5f * (1.0f - static_cast<float>(Index - 1) / NumSlices);
			DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, Alpha), Timing.Min.X + TimingWidth * FMath::Min(From, To), Timing.Min.Y, TimingWidth * FMath::Abs(To - From), TimingHeight);
		}
		DrawRect(FLinearColor::White, Timing.Min.X + TimingWidth * Match->GetMoveProgress() - 3.0f, Timing.Min.Y - 8.0f, 6.0f, TimingHeight + 16.0f);
	}
}

void AFourFacingFearHUD::DrawPlace()
{
	const APlayerController* PlayerController = GetOwningPlayerController();
	const AFourFacingFearPlayerState* State = PlayerController ? PlayerController->GetPlayerState<AFourFacingFearPlayerState>() : nullptr;
	if (!State)
	{
		return;
	}

	if (State->GetPlace() == EPlayerPlace::Den)
	{
		const FString Wallet = FString::Printf(TEXT("COINS  %d / %d"), State->GetMoney(), AFourFacingFearPlayerState::ReleasePrice);
		DrawCenteredText(Wallet, FLinearColor(1.0f, 0.78f, 0.3f), 0.05f, 1.6f);

		// The last change goes up and fades away
		const float Age = GetWorld()->GetTimeSeconds() - State->GetLastChangeTime();
		if (Age < 1.5f && State->GetLastChange() != 0)
		{
			FLinearColor Color = State->GetLastChange() > 0 ? FLinearColor(0.3f, 1.0f, 0.35f) : FLinearColor(1.0f, 0.3f, 0.25f);
			Color.A = 1.0f - Age / 1.5f;
			DrawCenteredText(FString::Printf(TEXT("%+d"), State->GetLastChange()), Color, 0.11f - 0.02f * Age, 1.6f);
		}
	}
	else if (State->GetPlace() == EPlayerPlace::Burrow)
	{
		if (const ABurrow* Burrow = ADenActor::Find<ABurrow>(GetWorld()))
		{
			const FString Keys = Burrow->IsDoorOpen() ? FString(TEXT("THE DOOR IS OPEN!")) : FString::Printf(TEXT("KEYS  %d / %d"), Burrow->GetNumKeys(), ABurrow::GetNumLocks());
			DrawCenteredText(Keys, FLinearColor(1.0f, 0.78f, 0.3f), 0.05f, 1.6f);
		}
	}
}

void AFourFacingFearHUD::DrawRadio()
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return;
	}

	FString Talkers;
	for (const APlayerState* PlayerState : GameState->PlayerArray)
	{
		const AFourFacingFearPlayerState* State = Cast<AFourFacingFearPlayerState>(PlayerState);
		if (State && State->IsOnRadio())
		{
			Talkers += (Talkers.IsEmpty() ? TEXT("") : TEXT(", ")) + State->GetPlayerName();
		}
	}
	if (!Talkers.IsEmpty())
	{
		DrawCenteredText(FString::Printf(TEXT("ON THE RADIO: %s"), *Talkers), FLinearColor(0.45f, 1.0f, 0.55f), 0.95f, 1.2f);
	}
}

void AFourFacingFearHUD::DrawCellar()
{
	const APawn* Pawn = GetOwningPawn();
	const ACellarPuzzle* Cellar = ADenActor::Find<ACellarPuzzle>(GetWorld());
	if (!Pawn || !Cellar || !Cellar->Contains(Pawn->GetActorLocation()))
	{
		return;
	}

	FString Objective;
	const AFourFacingFearCharacter* KeyHolder = Cellar->GetKeyHolder();
	if (Cellar->IsSolved())
	{
		Objective = TEXT("THE WAY OUT IS OPEN!");
	}
	else if (KeyHolder == Pawn)
	{
		Objective = TEXT("YOU HAVE THE KEY! OPEN THE GATE OF THE MAP ROOM");
	}
	else if (KeyHolder)
	{
		const APlayerState* HolderState = KeyHolder->GetPlayerState();
		Objective = FString::Printf(TEXT("%s HAS THE KEY"), HolderState ? *HolderState->GetPlayerName() : TEXT("SOMEONE"));
	}
	else if (Cellar->GetNumPulled() < ACellarPuzzle::NumLevers)
	{
		Objective = FString::Printf(TEXT("LEVERS  %d / %d"), Cellar->GetNumPulled(), ACellarPuzzle::NumLevers);
	}
	else
	{
		Objective = TEXT("FIND THE KEY");
	}
	DrawCenteredText(Objective, FLinearColor(1.0f, 0.78f, 0.3f), 0.05f, 1.6f);

	if (const UFourFacingFearSettings* GameSettings = GetGameInstance()->GetSubsystem<UFourFacingFearSettings>())
	{
		const FString KeyName = GameSettings->GetKey(EGameKey::Radio).GetDisplayName().ToString();
		DrawCenteredText(FString::Printf(TEXT("[%s]  WALKIE-TALKIE (HOLD)"), *KeyName), FLinearColor(0.6f, 0.6f, 0.6f), 0.98f, 1.0f);
	}
}

void AFourFacingFearHUD::DrawRun()
{
	const AFourFacingFearGameState* EscapeState = GetWorld()->GetGameState<AFourFacingFearGameState>();
	if (!EscapeState)
	{
		return;
	}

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

	DrawCenteredText(Text, Color, 0.05f, 2.0f);
}
