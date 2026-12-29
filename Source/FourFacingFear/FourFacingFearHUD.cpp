// Four Facing Fear

#include "FourFacingFearHUD.h"
#include "Den/ArmWrestling.h"
#include "Den/Burrow.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearGameState.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Interaction/Interactable.h"
#include "Interaction/InteractiveSpot.h"
#include "Puzzles/Cellar/CellarPuzzle.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Settings/FourFacingFearSettings.h"
#include "UObject/ConstructorHelpers.h"

AFourFacingFearHUD::AFourFacingFearHUD()
{
	// The font of the menus, sharp at any size
	static ConstructorHelpers::FObjectFinder<UFont> Roboto(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	TextFont = Roboto.Object;
}

void AFourFacingFearHUD::BeginPlay()
{
	Super::BeginPlay();

	KeyTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Key.T_Key"));
	DotTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Dot.T_Dot"));
	ShadeTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Shade.T_Shade"));
}

void AFourFacingFearHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || !GetWorld() || !TextFont || !FSlateApplication::IsInitialized())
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

FSlateFontInfo AFourFacingFearHUD::GetFont(float Scale) const
{
	// Same size on every screen. A whole number, because every size has its own letters in memory
	const float Size = FMath::Max(6.0f, FMath::RoundToFloat(13.0f * Scale * Canvas->ClipY / 1080.0f));
	return FSlateFontInfo(TextFont.Get(), Size, TEXT("Bold"));
}

FVector2D AFourFacingFearHUD::MeasureText(const FString& Text, float Scale) const
{
	return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(FStringView(Text), GetFont(Scale));
}

void AFourFacingFearHUD::DrawWords(const FString& Text, const FLinearColor& Color, const FVector2D& Center, float Scale, bool bShadow)
{
	if (Text.IsEmpty())
	{
		return;
	}

	const FVector2D Corner = Center - MeasureText(Text, Scale) * 0.5;
	FCanvasTextItem Item(FVector2D(FMath::RoundToDouble(Corner.X), FMath::RoundToDouble(Corner.Y)), FText::FromString(Text), GetFont(Scale), Color);
	if (bShadow)
	{
		const double Offset = FMath::Max(1.0, Canvas->ClipY / 720.0);
		Item.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f), FVector2D(Offset, Offset));
	}
	Canvas->DrawItem(Item);
}

void AFourFacingFearHUD::DrawCenteredText(const FString& Text, const FLinearColor& Color, float Y, float Scale, float OffsetX)
{
	DrawWords(Text, Color, FVector2D(Canvas->ClipX * 0.5 + Canvas->ClipY * OffsetX, Canvas->ClipY * Y), Scale);
}

double AFourFacingFearHUD::GetKeyWidth(const FString& KeyName, double Height) const
{
	const float TextScale = static_cast<float>(Height / Canvas->ClipY * 1080.0 / 32.0);
	return FMath::Max(Height, MeasureText(KeyName, TextScale).X + Height * 0.6);
}

void AFourFacingFearHUD::DrawKey(const FString& KeyName, const FVector2D& Center, double Height, const FLinearColor& Tint)
{
	const double Width = GetKeyWidth(KeyName, Height);
	const FVector2D Corner = Center - FVector2D(Width, Height) * 0.5;
	if (KeyTexture)
	{
		// The sides keep their shape, and the middle is stretched for the long names
		constexpr double Side = 0.4;
		const double SideWidth = Height * Side;
		DrawTexture(KeyTexture, Corner.X, Corner.Y, SideWidth, Height, 0.0f, 0.0f, Side, 1.0f, Tint);
		DrawTexture(KeyTexture, Corner.X + SideWidth, Corner.Y, Width - SideWidth * 2.0, Height, Side, 0.0f, 1.0 - Side * 2.0, 1.0f, Tint);
		DrawTexture(KeyTexture, Corner.X + Width - SideWidth, Corner.Y, SideWidth, Height, 1.0 - Side, 0.0f, Side, 1.0f, Tint);
	}
	else
	{
		DrawRect(FLinearColor(0.85f, 0.8f, 0.7f) * Tint, Corner.X, Corner.Y, Width, Height);
	}

	// The face of the key is a bit higher than its middle
	const float TextScale = static_cast<float>(Height / Canvas->ClipY * 1080.0 / 32.0);
	DrawWords(KeyName, FLinearColor(0.03f, 0.022f, 0.015f, Tint.A), Center - FVector2D(0.0, Height * 0.05), TextScale, false);
}

void AFourFacingFearHUD::DrawWithKeys(const FString& Text, const FLinearColor& Color, const FVector2D& Center, float Scale)
{
	TArray<FString> Pieces;
	Text.ParseIntoArray(Pieces, TEXT("|"));

	const double KeyHeight = 30.0 * Scale * Canvas->ClipY / 1080.0;
	const double Gap = KeyHeight * 0.3;
	TArray<double> Widths;
	double Total = -Gap;
	for (const FString& Piece : Pieces)
	{
		const bool bKey = Piece.StartsWith(TEXT("#"));
		Widths.Add(bKey ? GetKeyWidth(Piece.RightChop(1), KeyHeight) : MeasureText(Piece, Scale).X);
		Total += Widths.Last() + Gap;
	}

	double X = Center.X - Total * 0.5;
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		const FVector2D PieceCenter(X + Widths[Index] * 0.5, Center.Y);
		if (Pieces[Index].StartsWith(TEXT("#")))
		{
			DrawKey(Pieces[Index].RightChop(1), PieceCenter, KeyHeight);
		}
		else
		{
			DrawWords(Pieces[Index], Color, PieceCenter, Scale);
		}
		X += Widths[Index] + Gap;
	}
}

void AFourFacingFearHUD::DrawLabel(const FString& Text, const FVector2D& Center, float Scale)
{
	if (Text.IsEmpty())
	{
		return;
	}
	if (ShadeTexture)
	{
		// The sides of the shade are transparent
		const FVector2D Size = MeasureText(Text, Scale) * FVector2D(1.0, 1.7) + FVector2D(Canvas->ClipY * 0.07, 0.0);
		DrawTexture(ShadeTexture, Center.X - Size.X * 0.5, Center.Y - Size.Y * 0.5, Size.X, Size.Y, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor(1.0f, 1.0f, 1.0f, 0.8f));
	}
	DrawWords(Text, FLinearColor(1.0f, 0.94f, 0.82f), Center, Scale);
}

FString AFourFacingFearHUD::GetKeyName(EGameKey Key) const
{
	const UFourFacingFearSettings* GameSettings = GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();
	return GameSettings ? GameSettings->GetKey(Key).GetDisplayName().ToString() : FString();
}

bool AFourFacingFearHUD::FindMarker(const AActor* Actor, FVector& OutWorld, FVector2D& OutScreen) const
{
	const IInteractable* Interactable = Cast<IInteractable>(Actor);
	if (!Interactable)
	{
		return false;
	}

	OutWorld = Actor->GetComponentsBoundingBox().GetCenter() + Interactable->GetMarkerOffset();
	const FVector Projected = Project(OutWorld);
	OutScreen = FVector2D(Projected.X, Projected.Y);
	return Projected.Z > 0.0;
}

void AFourFacingFearHUD::DrawMarkers(const AActor* Target)
{
	const APlayerController* PlayerController = GetOwningPlayerController();
	const APawn* Pawn = GetOwningPawn();
	if (!DotTexture || !PlayerController || !Pawn)
	{
		return;
	}

	constexpr double FadeStart = 300.0;
	constexpr double MaxDistance = 480.0;

	FVector View;
	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(View, ViewRotation);

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		const AActor* Actor = *It;
		if (Actor == Target || FVector::DistSquared(View, Actor->GetActorLocation()) > FMath::Square(MaxDistance + 150.0))
		{
			continue;
		}

		const IInteractable* Interactable = Cast<IInteractable>(Actor);
		FVector World;
		FVector2D Screen;
		if (!Interactable || !Interactable->HasMarker() || !Interactable->IsUsable() || !FindMarker(Actor, World, Screen))
		{
			continue;
		}

		const double Distance = FVector::Dist(View, World);
		if (Distance > MaxDistance)
		{
			continue;
		}

		// Never through a wall
		FHitResult Hit;
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MarkerTrace), false, Pawn);
		if (GetWorld()->LineTraceSingleByChannel(Hit, View, World, ECC_Visibility, QueryParams) && Hit.GetActor() != Actor && FVector::Dist(Hit.ImpactPoint, World) > 40.0)
		{
			continue;
		}

		const float Alpha = static_cast<float>(FMath::GetMappedRangeValueClamped(FVector2D(FadeStart, MaxDistance), FVector2D(0.85, 0.0), Distance));
		const double Size = Canvas->ClipY * 0.022 * (1.0 + 0.1 * FMath::Sin(GetWorld()->GetTimeSeconds() * 3.0));
		DrawTexture(DotTexture, Screen.X - Size * 0.5, Screen.Y - Size * 0.5, Size, Size, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor(1.0f, 1.0f, 1.0f, Alpha));
	}
}

void AFourFacingFearHUD::DrawPrompt()
{
	const AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(GetOwningPawn());
	if (!Character || AArmWrestling::GetMatchOf(Character))
	{
		return;
	}
	if (Character->IsHiding())
	{
		DrawWithKeys(TEXT("#") + GetKeyName(EGameKey::Interact) + TEXT("|Come out"), FLinearColor::White, FVector2D(Canvas->ClipX * 0.5, Canvas->ClipY * 0.72), 1.4f);
		return;
	}

	const AActor* Target = Character->FindInteractable();
	const IInteractable* Interactable = Cast<IInteractable>(Target);
	DrawMarkers(Target);

	const FString Prompt = Interactable ? Interactable->GetPrompt() : FString();
	const bool bUsable = Interactable && Interactable->IsUsable();
	if (!bUsable && Prompt.IsEmpty())
	{
		FocusedActor = nullptr;
		return;
	}

	const double Time = GetWorld()->GetRealTimeSeconds();
	if (FocusedActor != Target)
	{
		FocusedActor = Target;
		FocusTime = Time;
	}

	// On the object, but always on the screen
	FVector World;
	FVector2D Screen;
	if (!FindMarker(Target, World, Screen))
	{
		Screen = FVector2D(Canvas->ClipX, Canvas->ClipY) * 0.5;
	}
	Screen.X = FMath::Clamp(Screen.X, Canvas->ClipX * 0.2, Canvas->ClipX * 0.8);
	Screen.Y = FMath::Clamp(Screen.Y, Canvas->ClipY * 0.2, Canvas->ClipY * 0.78);

	// Pops, a little too big at first
	const double Age = FMath::Clamp((Time - FocusTime) / 0.18, 0.0, 1.0);
	const double Pop = 0.5 + 0.5 * Age + 0.25 * FMath::Sin(Age * UE_DOUBLE_PI);
	const double Unit = Canvas->ClipY / 1080.0;
	const FVector2D Below(Screen.X, Screen.Y + 48.0 * Unit);

	if (!bUsable)
	{
		DrawLabel(Prompt, Screen, 1.3f);
		return;
	}

	const FString KeyName = GetKeyName(EGameKey::Interact);
	const AInteractiveSpot* Spot = Cast<AInteractiveSpot>(Target);
	if (Spot && Spot->IsBetting())
	{
		const FString Line = FString::Printf(TEXT("#%s|+10   |#%s|All in   |#%s|Take back"), *KeyName, *GetKeyName(EGameKey::AllIn), *GetKeyName(EGameKey::TakeBack));
		DrawWithKeys(Line, FLinearColor(1.0f, 0.78f, 0.3f), Screen, 1.3f);
		DrawLabel(Prompt, Below, 1.3f);
	}
	else if (Spot && Spot->IsAlternating())
	{
		// The key to press now is the big one
		const bool bSecond = Spot->IsSecondKeyNext();
		const FLinearColor Other(0.35f, 0.35f, 0.35f, 0.9f);
		const FVector2D Offset(42.0 * Unit, 0.0);
		DrawKey(KeyName, Screen - Offset, (bSecond ? 42.0 : 66.0) * Unit, bSecond ? Other : FLinearColor::White);
		DrawKey(GetKeyName(EGameKey::AllIn), Screen + Offset, (bSecond ? 66.0 : 42.0) * Unit, bSecond ? FLinearColor::White : Other);
		DrawLabel(Prompt, Below + FVector2D(0.0, 14.0 * Unit), 1.3f);
	}
	else
	{
		DrawKey(KeyName, Screen, 52.0 * Unit * Pop);
		DrawLabel(Prompt, Below, 1.3f);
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
	const FString KeyName = GetKeyName(EGameKey::Jump);
	const double CenterX = Canvas->ClipX * 0.5;

	if (Match->GetState() == EWrestlingState::Countdown)
	{
		if (bPlaying)
		{
			DrawWithKeys(FString::Printf(TEXT("#%s|ON GREEN"), *KeyName), FLinearColor::White, FVector2D(CenterX, Canvas->ClipY * 0.2), 2.0f);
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
		// Always on green: every press counts
		const FBox2D Timing = DrawBar(0.72f, 0.45f, 0.03f);
		DrawRect(Good, Timing.Min.X, Timing.Min.Y, Timing.GetSize().X, Timing.GetSize().Y);
		DrawRect(FLinearColor::White, Timing.GetCenter().X - 3.0f, Timing.Min.Y - 8.0f, 6.0f, Timing.GetSize().Y + 16.0f);
		DrawWithKeys(FString::Printf(TEXT("#%s|SPAM!"), *KeyName), Good, FVector2D(CenterX, Canvas->ClipY * 0.79), 1.8f);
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

	DrawWithKeys(TEXT("#") + GetKeyName(EGameKey::Radio) + TEXT("|Hold to talk in the walkie-talkie"), FLinearColor(0.7f, 0.7f, 0.7f), FVector2D(Canvas->ClipX * 0.5, Canvas->ClipY * 0.97), 1.0f);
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
