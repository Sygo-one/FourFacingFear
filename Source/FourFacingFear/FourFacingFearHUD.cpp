// Four Facing Fear

#include "FourFacingFearHUD.h"
#include "Den/ArmWrestling.h"
#include "Den/Attic.h"
#include "Den/BoarTable.h"
#include "Den/RescueHatch.h"
#include "Den/DrinkingDuel.h"
#include "Den/SpyScreen.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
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
#include "Puzzles/Salon/SalonPuzzle.h"
#include "Puzzles/Studio/StudioPuzzle.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Settings/FourFacingFearSettings.h"
#include "UI/HandFonts.h"
#include "UObject/ConstructorHelpers.h"

namespace FourFacingFearHUDStyle
{
	const FLinearColor Cream(0.90f, 0.84f, 0.69f);
	const FLinearColor Gold(1.0f, 0.64f, 0.07f);
	const FLinearColor Green(0.26f, 0.75f, 0.11f);
	const FLinearColor Ink(0.007f, 0.004f, 0.003f);
	const FLinearColor Stroke(0.004f, 0.003f, 0.003f, 0.88f);

	/** From this size, the texts use the marker */
	constexpr float TitleScale = 2.0f;

	/** The handwritten letters are smaller than the ones of a normal font */
	constexpr float TextFactor = 1.3f;

	const TCHAR* const LeftMouse = TEXT("LMB");
	const TCHAR* const RightMouse = TEXT("RMB");
}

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
	BrushTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Brush.T_Brush"));
	MouseLeftTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_MouseLeft.T_MouseLeft"));
	MouseRightTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_MouseRight.T_MouseRight"));
	CoinTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Coin.T_Coin"));
	LeverTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_LeverIcon.T_LeverIcon"));
	RingTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Ring.T_Ring"));
	EdgeTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Edge.T_Edge"));
	EarTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_BoarEar.T_BoarEar"));
	HelpArmTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_HelpArm.T_HelpArm"));
	HelpBeerTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_HelpBeer.T_HelpBeer"));

	// Same order as the faces, then as the things to find
	for (const TCHAR* FaceName : { TEXT("T_MomoSleep"), TEXT("T_MomoHalf"), TEXT("T_MomoOpen"), TEXT("T_MomoSees") })
	{
		MomoTextures.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/UI/%s.%s"), FaceName, FaceName)));
	}
	for (const TCHAR* ThingName : { TEXT("T_FindSausage"), TEXT("T_FindMouse"), TEXT("T_FindClock"), TEXT("T_FindBox") })
	{
		FindTextures.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/UI/%s.%s"), ThingName, ThingName)));
	}
}

void AFourFacingFearHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || !GetWorld() || !TextFont || !FSlateApplication::IsInitialized())
	{
		return;
	}

	// Nothing of the house while the players get ready
	const AFourFacingFearPlayerController* Viewer = Cast<AFourFacingFearPlayerController>(GetOwningPlayerController());
	if (Viewer && Viewer->IsLobbyOpen())
	{
		return;
	}

	const AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(GetOwningPawn());
	if (!AStudioPuzzle::GetUsedBy(Character) && !ASpyScreen::GetUsedBy(Character))
	{
		// center dot
		const float DotSize = 4.0f;
		DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.7f), (Canvas->ClipX - DotSize) * 0.5f, (Canvas->ClipY - DotSize) * 0.5f, DotSize, DotSize);
	}

	DrawStudio();
	DrawSpyScreen();
	DrawRun();

	UpdateBoard();
	DrawPrompt();
	DrawPlace();
	DrawMatch();
	DrawDuel();
	DrawCellar();
	DrawSalon();
	DrawRadio();

	if (const AFourFacingFearPlayerController* PlayerController = Cast<AFourFacingFearPlayerController>(GetOwningPlayerController()))
	{
		DrawMessage();
		DrawCenteredText(PlayerController->GetSubtitle(), FourFacingFearHUDStyle::Cream, IsFacingBoar() ? 0.955f : 0.86f, 1.5f);
	}
}

FSlateFontInfo AFourFacingFearHUD::GetFont(float Scale) const
{
	using namespace FourFacingFearHUDStyle;

	// Same size on every screen. A whole number, because every size has its own letters in memory
	const bool bTitle = Scale >= TitleScale;
	const UFont* HandFont = bTitle ? FHandFonts::GetTitle() : FHandFonts::GetText();
	const float Factor = HandFont && !bTitle ? TextFactor : 1.0f;
	const float Size = FMath::Max(6.0f, FMath::RoundToFloat(13.0f * Factor * Scale * Canvas->ClipY / 1080.0f));
	return HandFont ? FSlateFontInfo(HandFont, Size, TEXT("Default")) : FSlateFontInfo(TextFont.Get(), Size, TEXT("Bold"));
}

FVector2D AFourFacingFearHUD::MeasurePlainText(const FString& Text, float Scale) const
{
	return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(FStringView(Text), GetFont(Scale));
}

TArray<TPair<FString, UTexture2D*>> AFourFacingFearHUD::CutAroundIcons(const FString& Text) const
{
	const TPair<FString, UTexture2D*> Icons[] = {
		TPair<FString, UTexture2D*>(TEXT("{coin}"), CoinTexture.Get()),
		TPair<FString, UTexture2D*>(TEXT("{lever}"), LeverTexture.Get())
	};

	TArray<TPair<FString, UTexture2D*>> Pieces;
	FString Rest = Text;
	while (!Rest.IsEmpty())
	{
		// The first one in what is left
		int32 First = INDEX_NONE;
		const TPair<FString, UTexture2D*>* Icon = nullptr;
		for (const TPair<FString, UTexture2D*>& Candidate : Icons)
		{
			const int32 Place = Rest.Find(Candidate.Key, ESearchCase::CaseSensitive);
			if (Place != INDEX_NONE && (First == INDEX_NONE || Place < First))
			{
				First = Place;
				Icon = &Candidate;
			}
		}

		if (!Icon)
		{
			Pieces.Emplace(Rest, static_cast<UTexture2D*>(nullptr));
			break;
		}
		if (First > 0)
		{
			Pieces.Emplace(Rest.Left(First), static_cast<UTexture2D*>(nullptr));
		}
		Pieces.Emplace(FString(), Icon->Value);
		Rest.RightChopInline(First + Icon->Key.Len());
	}
	return Pieces;
}

FVector2D AFourFacingFearHUD::MeasureText(const FString& Text, float Scale) const
{
	if (!Text.Contains(TEXT("{")))
	{
		return MeasurePlainText(Text, Scale);
	}

	FVector2D Size(0.0, MeasurePlainText(TEXT("A"), Scale).Y);
	for (const TPair<FString, UTexture2D*>& Piece : CutAroundIcons(Text))
	{
		Size.X += Piece.Key.IsEmpty() ? Size.Y : MeasurePlainText(Piece.Key, Scale).X;
	}
	return Size;
}

void AFourFacingFearHUD::DrawPlainWords(const FString& Text, const FLinearColor& Color, const FVector2D& Corner, float Scale, bool bShadow)
{
	FCanvasTextItem Item(FVector2D(FMath::RoundToDouble(Corner.X), FMath::RoundToDouble(Corner.Y)), FText::FromString(Text), GetFont(Scale), Color);
	if (bShadow)
	{
		const double Offset = FMath::Max(1.0, Canvas->ClipY / 720.0);
		Item.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f), FVector2D(Offset, Offset));
	}
	Canvas->DrawItem(Item);
}

void AFourFacingFearHUD::DrawWords(const FString& Text, const FLinearColor& Color, const FVector2D& Center, float Scale, bool bShadow)
{
	if (Text.IsEmpty())
	{
		return;
	}

	const FVector2D Size = MeasureText(Text, Scale);
	FVector2D Corner = Center - Size * 0.5;
	if (!Text.Contains(TEXT("{")))
	{
		DrawPlainWords(Text, Color, Corner, Scale, bShadow);
		return;
	}

	// A picture is as big as a line, and a bit more
	for (const TPair<FString, UTexture2D*>& Piece : CutAroundIcons(Text))
	{
		if (!Piece.Key.IsEmpty())
		{
			DrawPlainWords(Piece.Key, Color, Corner, Scale, bShadow);
			Corner.X += MeasurePlainText(Piece.Key, Scale).X;
			continue;
		}
		if (Piece.Value)
		{
			const double IconSize = Size.Y * 1.05;
			DrawTexture(Piece.Value, Corner.X + (Size.Y - IconSize) * 0.5, Center.Y - IconSize * 0.5, IconSize, IconSize, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor(1.0f, 1.0f, 1.0f, Color.A));
		}
		Corner.X += Size.Y;
	}
}

void AFourFacingFearHUD::DrawBrush(const FVector2D& Center, const FVector2D& TextSize, const FLinearColor& Color)
{
	const double Height = TextSize.Y * 1.5;
	const double Width = TextSize.X + Height * 1.3;
	const FVector2D Corner = Center - FVector2D(Width, Height) * 0.5;
	if (!BrushTexture)
	{
		DrawRect(Color, Corner.X, Corner.Y, Width, Height);
		return;
	}

	// The ends of the stroke keep their shape
	constexpr double LeftPart = 0.09;
	constexpr double RightPart = 0.2;
	const double LeftWidth = Height * 0.36;
	const double RightWidth = Height * 0.8;
	DrawTexture(BrushTexture, Corner.X, Corner.Y, LeftWidth, Height, 0.0f, 0.0f, LeftPart, 1.0f, Color);
	DrawTexture(BrushTexture, Corner.X + LeftWidth, Corner.Y, Width - LeftWidth - RightWidth, Height, LeftPart, 0.0f, 1.0 - LeftPart - RightPart, 1.0f, Color);
	DrawTexture(BrushTexture, Corner.X + Width - RightWidth, Corner.Y, RightWidth, Height, 1.0 - RightPart, 0.0f, RightPart, 1.0f, Color);
}

void AFourFacingFearHUD::PushTilt(const FVector2D& Center, double Degrees, double Zoom)
{
	const FVector Pivot(Center.X, Center.Y, 0.0);
	Canvas->Canvas->PushRelativeTransform(FTranslationMatrix(-Pivot) * FScaleMatrix(FVector(Zoom, Zoom, 1.0)) * FRotationMatrix(FRotator(0.0, Degrees, 0.0)) * FTranslationMatrix(Pivot));
}

void AFourFacingFearHUD::PopTilt()
{
	Canvas->Canvas->PopTransform();
}

void AFourFacingFearHUD::DrawCenteredText(const FString& Text, const FLinearColor& Color, float Y, float Scale, float OffsetX)
{
	if (Text.IsEmpty())
	{
		return;
	}

	// The numbers of the countdowns need no background
	const FVector2D Center(Canvas->ClipX * 0.5 + Canvas->ClipY * OffsetX, Canvas->ClipY * Y);
	if (Text.IsNumeric())
	{
		DrawWords(Text, Color, Center, Scale);
		return;
	}

	const FVector2D Size = MeasureText(Text, Scale);
	const double Zoom = FMath::Min(1.0, Canvas->ClipX * 0.88 / FMath::Max(1.0, Size.X));
	PushTilt(Center, Scale >= FourFacingFearHUDStyle::TitleScale ? -1.5 : 0.0, Zoom);
	DrawBrush(Center, Size, FourFacingFearHUDStyle::Stroke);
	DrawWords(Text, Color, Center, Scale);
	PopTilt();
}

bool AFourFacingFearHUD::IsFacingBoar() const
{
	// Until the very end: the result must not hide him either
	const AArmWrestling* Match = ADenActor::Find<AArmWrestling>(GetWorld());
	const ADrinkingDuel* Duel = ADenActor::Find<ADrinkingDuel>(GetWorld());
	return (Match && Match->IsAtTable(GetOwningPawn())) || (Duel && Duel->IsAtTable(GetOwningPawn()));
}

void AFourFacingFearHUD::DrawMessage()
{
	const AFourFacingFearPlayerController* PlayerController = Cast<AFourFacingFearPlayerController>(GetOwningPlayerController());
	const FString Text = PlayerController ? PlayerController->GetMessage() : FString();
	if (Text.IsEmpty())
	{
		bLowMessage = false;
		return;
	}

	// Stays there until the end, even when the player has left the table
	bLowMessage |= IsFacingBoar();

	// Thrown on the screen, a little too big at first
	constexpr float Scale = 2.9f;
	const FVector2D Center(Canvas->ClipX * 0.5, Canvas->ClipY * (bLowMessage ? 0.62 : 0.3));
	const FVector2D Size = MeasureText(Text, Scale);
	const double Arrival = FMath::Clamp(1.0 - PlayerController->GetMessageAge() / 0.16, 0.0, 1.0);
	const double Zoom = FMath::Min(1.0, Canvas->ClipX * 0.84 / FMath::Max(1.0, Size.X)) * (1.0 + 0.35 * Arrival);

	const FLinearColor Color = PlayerController->GetMessageColor();
	const FLinearColor Paint(Color.R * 0.3f, Color.G * 0.22f, Color.B * 0.2f, 0.94f);
	PushTilt(Center, -2.5, Zoom);
	DrawBrush(Center, Size, Paint);
	DrawWords(Text, FLinearColor(1.0f, 0.78f, 0.28f), Center, Scale);
	PopTilt();
}

double AFourFacingFearHUD::GetKeyWidth(const FString& KeyName, double Height) const
{
	if (KeyName == FourFacingFearHUDStyle::LeftMouse || KeyName == FourFacingFearHUDStyle::RightMouse)
	{
		return Height * 0.8;
	}
	const float TextScale = static_cast<float>(Height / Canvas->ClipY * 1080.0 / 38.0);
	return FMath::Max(Height, MeasureText(KeyName, TextScale).X + Height * 0.6);
}

void AFourFacingFearHUD::DrawKey(const FString& KeyName, const FVector2D& Center, double Height, const FLinearColor& Tint)
{
	const bool bLeft = KeyName == FourFacingFearHUDStyle::LeftMouse;
	if (UTexture2D* Mouse = bLeft ? MouseLeftTexture.Get() : (KeyName == FourFacingFearHUDStyle::RightMouse ? MouseRightTexture.Get() : nullptr))
	{
		const double Size = Height * 1.22;
		DrawTexture(Mouse, Center.X - Size * 0.5, Center.Y - Size * 0.5, Size, Size, 0.0f, 0.0f, 1.0f, 1.0f, Tint);
		return;
	}

	const double Width = GetKeyWidth(KeyName, Height);
	const FVector2D Corner = Center - FVector2D(Width, Height) * 0.5;
	PushTilt(Center, -3.0);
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
		DrawRect(FourFacingFearHUDStyle::Cream * Tint, Corner.X, Corner.Y, Width, Height);
	}

	// The face of the key is a bit higher than its middle
	const float TextScale = static_cast<float>(Height / Canvas->ClipY * 1080.0 / 38.0);
	const FLinearColor Ink = FourFacingFearHUDStyle::Ink;
	DrawWords(KeyName, FLinearColor(Ink.R, Ink.G, Ink.B, Tint.A), Center - FVector2D(0.0, Height * 0.04), TextScale, false);
	PopTilt();
}

void AFourFacingFearHUD::DrawWithKeys(const FString& Text, const FLinearColor& Color, const FVector2D& Center, float Scale, double Zoom)
{
	TArray<FString> Pieces;
	Text.ParseIntoArray(Pieces, TEXT("|"));

	const double KeyHeight = 34.0 * Scale * Canvas->ClipY / 1080.0;
	const double Gap = KeyHeight * 0.3;
	TArray<double> Widths;
	double Total = -Gap;
	for (const FString& Piece : Pieces)
	{
		const bool bKey = Piece.StartsWith(TEXT("#"));
		Widths.Add(bKey ? GetKeyWidth(Piece.RightChop(1), KeyHeight) : MeasureText(Piece, Scale).X);
		Total += Widths.Last() + Gap;
	}

	PushTilt(Center, 0.0, Zoom);
	DrawBrush(Center, FVector2D(Total, KeyHeight), FourFacingFearHUDStyle::Stroke);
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
	PopTilt();
}

void AFourFacingFearHUD::DrawLabel(const FString& Text, const FVector2D& Center, float Scale)
{
	if (!Text.IsEmpty())
	{
		DrawBrush(Center, MeasureText(Text, Scale), FourFacingFearHUDStyle::Stroke);
		DrawWords(Text, FourFacingFearHUDStyle::Cream, Center, Scale);
	}
}

FString AFourFacingFearHUD::GetKeyName(EGameKey Key) const
{
	const UFourFacingFearSettings* GameSettings = GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();
	const FKey GameKey = GameSettings ? GameSettings->GetKey(Key) : FKey();
	if (GameKey == EKeys::LeftMouseButton)
	{
		return FourFacingFearHUDStyle::LeftMouse;
	}
	if (GameKey == EKeys::RightMouseButton)
	{
		return FourFacingFearHUDStyle::RightMouse;
	}
	return GameKey == EKeys::SpaceBar ? FString(TEXT("Space")) : GameKey.GetDisplayName().ToString();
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

void AFourFacingFearHUD::UpdateBoard()
{
	const AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(GetOwningPawn());
	const bool bFree = Character && !Character->IsBusy() && !Character->IsHiding();
	AInteractiveSpot* Spot = bFree ? Cast<AInteractiveSpot>(Character->FindInteractable()) : nullptr;
	if (Spot && !Spot->HasBoard())
	{
		Spot = nullptr;
	}

	if (ShownBoard.IsValid() && ShownBoard.Get() != Spot)
	{
		ShownBoard->ShowBoard(FString());
	}
	ShownBoard = Spot;
	if (Spot)
	{
		Spot->ShowBoard(GetBoardText(*Spot));
	}
}

FString AFourFacingFearHUD::GetBoardText(const AInteractiveSpot& Spot) const
{
	const auto GetKeyPicture = [this](EGameKey Key)
	{
		const FString KeyName = GetKeyName(Key);
		if (KeyName == FourFacingFearHUDStyle::LeftMouse)
		{
			return FString(TEXT("{left mouse}"));
		}
		return KeyName == FourFacingFearHUDStyle::RightMouse ? FString(TEXT("{right mouse}")) : FString::Printf(TEXT("{key:%s}"), *KeyName);
	};

	TArray<FString> Rows;
	if (!Spot.GetTitle().IsEmpty())
	{
		Rows.Add(Spot.GetTitle());
	}
	if (Spot.IsAlternating())
	{
		// Only the button to press now
		Rows.Add(GetKeyPicture(Spot.IsSecondKeyNext() ? EGameKey::Secondary : EGameKey::Primary) + TEXT(" Scrub"));
		return FString::Join(Rows, TEXT("<br>"));
	}

	const auto AddRow = [&](const FString& First, const FString& Second)
	{
		if (!First.IsEmpty() || !Second.IsEmpty())
		{
			Rows.Add(First + (First.IsEmpty() || Second.IsEmpty() ? TEXT("") : TEXT("    ")) + Second);
		}
	};
	const auto GetPart = [&](EGameKey Key, const FString& Text)
	{
		return Text.IsEmpty() ? FString() : GetKeyPicture(Key) + TEXT(" ") + Text;
	};
	const FString Prompt = Spot.CanInteract() ? GetPart(EGameKey::Interact, Spot.GetPrompt()) : Spot.GetPrompt();
	AddRow(GetPart(EGameKey::Primary, Spot.GetActionPrompt(EActionKey::Primary)), GetPart(EGameKey::Secondary, Spot.GetActionPrompt(EActionKey::Secondary)));
	AddRow(Prompt, GetPart(EGameKey::Again, Spot.GetActionPrompt(EActionKey::Again)));
	return FString::Join(Rows, TEXT("<br>"));
}

void AFourFacingFearHUD::DrawHelp(UTexture2D* Help, const TArray<FVector2D>& KeyPlaces)
{
	if (!Help)
	{
		return;
	}

	// At the bottom: the boar must stay visible
	const FVector2D Size(Canvas->ClipY * 1.17, Canvas->ClipY * 0.39);
	const FVector2D Corner((Canvas->ClipX - Size.X) * 0.5, Canvas->ClipY * 0.93 - Size.Y);
	DrawTexture(Help, Corner.X, Corner.Y, Size.X, Size.Y, 0.0f, 0.0f, 1.0f, 1.0f);
	const double Beat = 1.0 + 0.12 * FMath::Sin(GetWorld()->GetTimeSeconds() * 7.0);
	for (const FVector2D& Place : KeyPlaces)
	{
		DrawKey(GetKeyName(EGameKey::Primary), Corner + Size * Place, 50.0 * Canvas->ClipY / 1080.0 * Beat);
	}
}

void AFourFacingFearHUD::DrawPrompt()
{
	const AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(GetOwningPawn());
	if (!Character || AArmWrestling::GetMatchOf(Character) || ADrinkingDuel::GetDuelOf(Character) || ASpyScreen::GetUsedBy(Character))
	{
		return;
	}
	if (AStudioPuzzle::GetUsedBy(Character))
	{
		return;
	}
	if (Character->IsHiding())
	{
		DrawWithKeys(TEXT("#") + GetKeyName(EGameKey::Interact) + TEXT("|Come out"), FLinearColor::White, FVector2D(Canvas->ClipX * 0.5, Canvas->ClipY * 0.72), 1.4f);
		return;
	}

	if (ASalonItem::GetHeldBy(Character))
	{
		return;
	}

	const AActor* Target = Character->FindInteractable();
	const IInteractable* Interactable = Cast<IInteractable>(Target);
	DrawMarkers(Target);

	const FString Prompt = Interactable ? Interactable->GetPrompt() : FString();
	const bool bUsable = Interactable && Interactable->CanInteract();

	const auto GetPart = [&](EGameKey Key, EActionKey Action)
	{
		const FString Text = Interactable ? Interactable->GetActionPrompt(Action) : FString();
		return Text.IsEmpty() ? FString() : FString::Printf(TEXT("#%s|%s"), *GetKeyName(Key), *Text);
	};
	const FString Title = Interactable ? Interactable->GetTitle() : FString();
	const FString PrimaryPart = GetPart(EGameKey::Primary, EActionKey::Primary);
	const FString SecondaryPart = GetPart(EGameKey::Secondary, EActionKey::Secondary);
	const FString AgainPart = GetPart(EGameKey::Again, EActionKey::Again);
	const FString InteractPart = bUsable ? FString::Printf(TEXT("#%s|%s"), *GetKeyName(EGameKey::Interact), *Prompt) : FString();
	const bool bHasAction = !PrimaryPart.IsEmpty() || !SecondaryPart.IsEmpty() || !AgainPart.IsEmpty();
	if (Prompt.IsEmpty() && !bHasAction)
	{
		FocusedActor = nullptr;
		return;
	}

	// The map draws the key of its gates by itself, and the den has its keys in the world
	const AInteractiveSpot* Spot = Cast<AInteractiveSpot>(Target);
	if (Spot && (Spot->HasBoard() || (Spot->IsQuiet() && bUsable)))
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
	const FLinearColor Cream = FourFacingFearHUDStyle::Cream;

	if (Spot && Spot->IsAlternating())
	{
		// The button to press now is the big one
		const bool bSecond = Spot->IsSecondKeyNext();
		const FLinearColor Other(0.4f, 0.4f, 0.4f, 0.9f);
		const FVector2D Offset(44.0 * Unit, 0.0);
		DrawKey(GetKeyName(EGameKey::Primary), Screen - Offset, (bSecond ? 50.0 : 84.0) * Unit, bSecond ? Other : FLinearColor::White);
		DrawKey(GetKeyName(EGameKey::Secondary), Screen + Offset, (bSecond ? 84.0 : 50.0) * Unit, bSecond ? FLinearColor::White : Other);
		DrawLabel(Title, Screen + FVector2D(0.0, 82.0 * Unit), 1.5f);
		return;
	}

	if (!bHasAction)
	{
		// Only one thing to do, or the reason why it is not possible
		if (bUsable && !Interactable->HasMarker())
		{
			// Small, so that the drawing can still be seen: the key on it, and the text below
			const FVector2D Below(Screen.X, Screen.Y + 46.0 * Unit);
			const FLinearColor LightStroke(0.004f, 0.003f, 0.003f, 0.55f);
			DrawKey(GetKeyName(EGameKey::Interact), Screen, 48.0 * Unit * Pop);
			DrawBrush(Below, MeasureText(Prompt, 1.2f) * FVector2D(1.0, 0.8), LightStroke);
			DrawWords(Prompt, Cream, Below, 1.2f);
		}
		else if (bUsable)
		{
			DrawWithKeys(InteractPart, Cream, Screen, 1.5f, Pop);
		}
		else
		{
			DrawLabel(Prompt, Screen, 1.5f);
		}
		return;
	}

	// Name, mouse, then keyboard
	double Y = Screen.Y;
	if (!Title.IsEmpty())
	{
		const FVector2D TitleCenter(Screen.X, Y - 72.0 * Unit);
		PushTilt(TitleCenter, -1.5);
		DrawBrush(TitleCenter, MeasureText(Title, 2.0f), FourFacingFearHUDStyle::Stroke);
		DrawWords(Title, FourFacingFearHUDStyle::Gold, TitleCenter, 2.0f);
		PopTilt();
	}
	const auto DrawLine = [&](const FString& First, const FString& Second, const FLinearColor& Color, float Scale)
	{
		if (!First.IsEmpty() || !Second.IsEmpty())
		{
			DrawWithKeys(First + (First.IsEmpty() || Second.IsEmpty() ? TEXT("") : TEXT("    |")) + Second, Color, FVector2D(Screen.X, Y), Scale);
			Y += (28.0 + 26.0 * Scale) * Unit;
		}
	};
	DrawLine(PrimaryPart, SecondaryPart, Cream, 1.45f);
	if (Spot && Spot->IsBetting())
	{
		// What starts the game stands out
		DrawLine(InteractPart, FString(), FourFacingFearHUDStyle::Green, 1.9f);
		DrawLine(AgainPart, FString(), FourFacingFearHUDStyle::Gold, 1.45f);
	}
	else
	{
		DrawLine(InteractPart, AgainPart, Cream, 1.45f);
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
	const FString KeyName = GetKeyName(EGameKey::Primary);
	const double CenterX = Canvas->ClipX * 0.5;

	if (Match->GetState() == EWrestlingState::Countdown)
	{
		if (bPlaying)
		{
			DrawHelp(HelpArmTexture, { FVector2D(1.0 / 6.0, 0.80), FVector2D(5.0 / 6.0, 0.86) });
		}

		const int32 SecondsLeft = FMath::CeilToInt32(Match->GetCountdown());
		if (SecondsLeft <= 3)
		{
			DrawCenteredText(FString::FromInt(SecondsLeft), FLinearColor::White, 0.47f, 4.0f);
		}
		return;
	}

	// The player's side is green, on the side of their hand, and grows when they are winning.
	// Everything is under the arms, or it would hide the head of the boar
	const FBox2D Bar = DrawBar(0.89f, 0.6f, 0.022f);
	const float Width = Bar.GetSize().X;
	const float Height = Bar.GetSize().Y;
	const float Share = FMath::Clamp(0.5f + 0.5f * Match->GetShownBalance(), 0.0f, 1.0f);
	DrawRect(Bad, Bar.Min.X, Bar.Min.Y, Width * (1.0f - Share), Height);
	DrawRect(Good, Bar.Min.X + Width * (1.0f - Share), Bar.Min.Y, Width * Share, Height);
	DrawRect(FLinearColor::White, Bar.Min.X + Width * (1.0f - Share) - 2.0f, Bar.Min.Y - 5.0f, 4.0f, Height + 10.0f);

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
		const FBox2D Timing = DrawBar(0.75f, 0.45f, 0.03f);
		DrawRect(Good, Timing.Min.X, Timing.Min.Y, Timing.GetSize().X, Timing.GetSize().Y);
		DrawRect(FLinearColor::White, Timing.GetCenter().X - 3.0f, Timing.Min.Y - 8.0f, 6.0f, Timing.GetSize().Y + 16.0f);
		DrawWithKeys(FString::Printf(TEXT("#%s|SPAM!"), *KeyName), Good, FVector2D(CenterX, Canvas->ClipY * 0.82), 1.8f);
	}
	else
	{
		const FBox2D Timing = DrawBar(0.75f, 0.45f, 0.03f);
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

void AFourFacingFearHUD::DrawDuel()
{
	if (AFourFacingFearPlayerState::GetLocalPlace(GetWorld()) != EPlayerPlace::Den)
	{
		return;
	}

	const ADrinkingDuel* Duel = ADenActor::Find<ADrinkingDuel>(GetWorld());
	if (!Duel || !Duel->IsPlaying())
	{
		return;
	}

	const APawn* Pawn = GetOwningPawn();
	const bool bPlaying = Duel->IsAtTable(Pawn);
	const FString KeyName = GetKeyName(EGameKey::Primary);
	const double CenterX = Canvas->ClipX * 0.5;
	const double Unit = Canvas->ClipY / 1080.0;
	const FLinearColor Good(0.25f, 0.9f, 0.3f);
	const FLinearColor Bad(0.9f, 0.18f, 0.12f);
	const FLinearColor Gold(1.0f, 0.62f, 0.12f);

	if (Duel->GetState() == EDrinkingState::Countdown)
	{
		if (bPlaying)
		{
			DrawHelp(HelpBeerTexture, { FVector2D(1.0 / 6.0, 0.80) });
		}

		const int32 SecondsLeft = FMath::CeilToInt32(Duel->GetCountdown());
		if (SecondsLeft <= 3)
		{
			DrawCenteredText(FString::FromInt(SecondsLeft), FLinearColor::White, 0.47f, 4.0f);
		}
		return;
	}

	// Three mugs each, in the corner next to the boar
	const double MugWidth = 92.0 * Unit;
	const double MugHeight = 24.0 * Unit;
	const double MugGap = 9.0 * Unit;
	const double NamesWidth = 110.0 * Unit;
	const FVector2D CornerOfMugs(56.0 * Unit, 60.0 * Unit);
	const double LineHeight = 46.0 * Unit;
	const FVector2D MugsSize(NamesWidth + (MugWidth + MugGap) * ADrinkingDuel::NumMugs - MugGap, LineHeight * 2.0);
	DrawBrush(CornerOfMugs + MugsSize * 0.5, MugsSize, FourFacingFearHUDStyle::Stroke);
	const auto DrawMugs = [&](const FString& Name, float Progress, int32 Line)
	{
		const double Y = CornerOfMugs.Y + LineHeight * (Line + 0.5);
		for (int32 Mug = 0; Mug < ADrinkingDuel::NumMugs; ++Mug)
		{
			const double X = CornerOfMugs.X + NamesWidth + (MugWidth + MugGap) * Mug;
			DrawRect(FLinearColor(0.12f, 0.1f, 0.08f), X, Y - MugHeight * 0.5, MugWidth, MugHeight);
			DrawRect(Gold, X, Y - MugHeight * 0.5, MugWidth * FMath::Clamp(Progress - Mug, 0.0f, 1.0f), MugHeight);
		}
		DrawWords(Name, FourFacingFearHUDStyle::Cream, FVector2D(CornerOfMugs.X + (NamesWidth - 14.0 * Unit) * 0.5, Y), 1.4f);
	};
	DrawMugs(bPlaying ? TEXT("YOU") : TEXT("FRIEND"), Duel->GetPlayerProgress(), 0);
	DrawMugs(TEXT("BOAR"), Duel->GetBoarProgress(), 1);

	if (!bPlaying || Duel->GetState() != EDrinkingState::Drink)
	{
		return;
	}

	if (Duel->IsStunned())
	{
		const float Shake = 0.006f * FMath::Sin(GetWorld()->GetTimeSeconds() * 60.0f);
		DrawCenteredText(TEXT("CAUGHT!"), Bad, 0.62f + Shake, 5.0f, Shake);
		DrawCenteredText(TEXT("HE FILLS YOUR MUG AGAIN"), FLinearColor::White, 0.74f, 1.6f);
		return;
	}

	DrawWithKeys(FString::Printf(TEXT("#%s|Hold to pour"), *KeyName), FLinearColor::White, FVector2D(CenterX, Canvas->ClipY * 0.88), 1.4f);
	if (Duel->GetPlayerProgress() >= 1.0f)
	{
		// The player knows the rules by now
		const bool bLast = Duel->GetPlayerProgress() >= ADrinkingDuel::NumMugs - 1;
		DrawCenteredText(bLast ? TEXT("LAST MUG: HE IS SILENT NOW") : TEXT("NO MORE HELP: WATCH HIS MUG"), Gold, 0.8f, 1.6f);
		return;
	}

	// For the first mug, what the boar does is also written, with the colors of a traffic light
	const EBoarGaze Gaze = Duel->GetGaze();
	const FLinearColor Color = Gaze == EBoarGaze::Drinking ? Good : (Gaze == EBoarGaze::Suspicious ? Gold : Bad);
	const TCHAR* const GazeText = Gaze == EBoarGaze::Drinking ? TEXT("HE IS DRINKING: POUR!") : (Gaze == EBoarGaze::Suspicious ? TEXT("CAREFUL...") : TEXT("HE IS LOOKING!"));
	const FVector2D Size(Canvas->ClipY * 0.5, Canvas->ClipY * 0.06);
	const FVector2D Corner(CenterX - Size.X * 0.5, Canvas->ClipY * 0.77);
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f), Corner.X - 4.0, Corner.Y - 4.0, Size.X + 8.0, Size.Y + 8.0);
	DrawRect(Color * FLinearColor(0.55f, 0.55f, 0.55f, 1.0f), Corner.X, Corner.Y, Size.X, Size.Y);
	DrawWords(GazeText, FLinearColor::White, Corner + Size * 0.5, 2.0f);
}

void AFourFacingFearHUD::DrawSpyScreen()
{
	const ASpyScreen* Screen = ASpyScreen::GetUsedBy(Cast<AFourFacingFearCharacter>(GetOwningPawn()));
	const AFourFacingFearCharacter* Target = Screen ? Screen->GetLocalTarget() : nullptr;
	if (!Target)
	{
		return;
	}

	const double Width = Canvas->ClipX;
	const double Height = Canvas->ClipY;
	const double Unit = Height / 1080.0;
	const double Time = GetWorld()->GetRealTimeSeconds();

	// Lines of an old television, with a brighter band that goes down
	const double Step = FMath::Max(3.0, 5.0 * Unit);
	for (double Y = 0.0; Y < Height; Y += Step)
	{
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.22f), 0.0f, Y, Width, FMath::Max(1.0, Step * 0.4));
	}
	const double Band = FMath::Frac(Time * 0.17) * Height * 1.3 - Height * 0.15;
	DrawRect(FLinearColor(0.6f, 0.9f, 1.0f, 0.035f), 0.0f, Band, Width, Height * 0.12);

	const APlayerState* TargetState = Target->GetPlayerState();
	const FString TargetName = TargetState ? TargetState->GetPlayerName() : FString(TEXT("?"));
	const FLinearColor Good(0.25f, 0.9f, 0.3f);
	const FLinearColor Bad(1.0f, 0.18f, 0.12f);

	const float GambleAge = Screen->GetGambleAge();
	if (GambleAge >= 0.0f)
	{
		if (!Screen->IsGambleOver())
		{
			const bool bWin = Screen->IsHesitatingOnWin();
			DrawCenteredText(TEXT("DOUBLE OR NOTHING"), FourFacingFearHUDStyle::Gold, 0.3f, 2.2f);
			DrawCenteredText(bWin ? FString(TEXT("YOU LEAVE")) : FString::Printf(TEXT("%s JOINS YOU"), *TargetName), bWin ? Good : Bad, 0.42f, 4.0f);
		}
		else if (Screen->IsGambleWon())
		{
			DrawCenteredText(TEXT("YOU LEAVE!"), Good, 0.42f, 6.0f);
		}
		return;
	}

	// Recording light and name
	if (FMath::Frac(Time) < 0.6)
	{
		const double Size = 22.0 * Unit;
		if (DotTexture)
		{
			DrawTexture(DotTexture, 60.0 * Unit, 56.0 * Unit, Size, Size, 0.0f, 0.0f, 1.0f, 1.0f, Bad);
		}
	}
	const FString Title = FString::Printf(TEXT("LIVE   %s"), *TargetName);
	DrawLabel(Title, FVector2D(130.0 * Unit + MeasureText(Title, 1.8f).X * 0.5, 67.0 * Unit), 1.8f);

	const FString Next = Screen->GetNumTargets() > 1 ? FString::Printf(TEXT("#%s|Next teammate     |"), *GetKeyName(EGameKey::Primary)) : FString();
	const FString Keys = Next + FString::Printf(TEXT("#%s|Double or nothing     |#%s|Leave"), *GetKeyName(EGameKey::Interact), *GetKeyName(EGameKey::Secondary));
	DrawCenteredText(FString::Printf(TEXT("DOUBLE OR NOTHING: YOU LEAVE, OR %s JOINS YOU"), *TargetName), FourFacingFearHUDStyle::Gold, 0.87f, 1.4f);
	DrawWithKeys(Keys, FourFacingFearHUDStyle::Cream, FVector2D(Width * 0.5, Height * 0.93), 1.5f);
}

void AFourFacingFearHUD::DrawWayOut()
{
	const ABoarTable* Table = ADenActor::Find<ABoarTable>(GetWorld());
	const APlayerController* PlayerController = GetOwningPlayerController();
	const AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(GetOwningPawn());
	if (!Table || !PlayerController || AArmWrestling::GetMatchOf(Character) || ADrinkingDuel::GetDuelOf(Character) || ASpyScreen::GetUsedBy(Character))
	{
		return;
	}

	FVector View;
	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(View, ViewRotation);
	const FVector Local = ViewRotation.UnrotateVector(Table->GetWayOut() - View);

	// On the door, or on the side of the screen where the player must turn
	const FVector Projected = Project(Table->GetWayOut());
	const double Margin = Canvas->ClipX * 0.12;
	if (Local.X > 0.0 && Projected.X > Margin && Projected.X < Canvas->ClipX - Margin)
	{
		const double Bounce = Canvas->ClipY * 0.01 * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.0);
		DrawLabel(TEXT("YOU CAN LEAVE!"), FVector2D(Projected.X, FMath::Clamp(Projected.Y - Canvas->ClipY * 0.1, Canvas->ClipY * 0.18, Canvas->ClipY * 0.7) + Bounce), 1.8f);
	}
	else
	{
		const bool bRight = Local.Y > 0.0;
		const FString Direction = bRight ? TEXT("WAY OUT  >>>") : TEXT("<<<  WAY OUT");
		const FVector2D Center(bRight ? Canvas->ClipX - Margin : Margin, Canvas->ClipY * 0.5);
		DrawBrush(Center, MeasureText(Direction, 1.8f), FourFacingFearHUDStyle::Stroke);
		DrawWords(Direction, FourFacingFearHUDStyle::Green, Center, 1.8f);
	}
}

void AFourFacingFearHUD::DrawWallet(const AFourFacingFearPlayerState& PlayerInfo)
{
	const double Unit = Canvas->ClipY / 1080.0;
	const FVector2D CoinCenter(100.0 * Unit, Canvas->ClipY - 95.0 * Unit);
	const FString Money = FString::FromInt(PlayerInfo.GetMoney());
	const FString Goal = FString::Printf(TEXT("/ %d"), AFourFacingFearPlayerState::ReleasePrice);
	const bool bRich = PlayerInfo.GetMoney() >= AFourFacingFearPlayerState::ReleasePrice;
	constexpr float MoneyScale = 3.2f;
	constexpr float GoalScale = 1.6f;
	const double MoneyWidth = MeasureText(Money, MoneyScale).X;
	const double GoalWidth = MeasureText(Goal, GoalScale).X;
	const double TextLeft = CoinCenter.X + 72.0 * Unit;

	const double Right = TextLeft + MoneyWidth + 14.0 * Unit + GoalWidth;
	const double Left = CoinCenter.X - 34.0 * Unit;
	DrawBrush(FVector2D((Left + Right) * 0.5, CoinCenter.Y), FVector2D(Right - Left, 72.0 * Unit), FourFacingFearHUDStyle::Stroke);

	// The coin jumps when the money changes
	const float ChangeAge = GetWorld()->GetTimeSeconds() - PlayerInfo.GetLastChangeTime();
	const double Pop = 1.0 + 0.3 * FMath::Max(0.0f, 1.0f - ChangeAge / 0.35f);
	if (CoinTexture)
	{
		const double Size = 96.0 * Unit * Pop;
		DrawTexture(CoinTexture, CoinCenter.X - Size * 0.5, CoinCenter.Y - Size * 0.5, Size, Size, 0.0f, 0.0f, 1.0f, 1.0f);
	}

	DrawWords(Money, bRich ? FLinearColor(0.35f, 1.0f, 0.4f) : FLinearColor(1.0f, 0.66f, 0.16f), FVector2D(TextLeft + MoneyWidth * 0.5, CoinCenter.Y), MoneyScale);
	DrawWords(Goal, FLinearColor(0.75f, 0.68f, 0.55f), FVector2D(TextLeft + MoneyWidth + 14.0 * Unit + GoalWidth * 0.5, CoinCenter.Y + 11.0 * Unit), GoalScale);

	// The last change goes up and fades away
	if (ChangeAge < 1.8f && PlayerInfo.GetLastChange() != 0)
	{
		FLinearColor Color = PlayerInfo.GetLastChange() > 0 ? FLinearColor(0.3f, 1.0f, 0.35f) : FLinearColor(1.0f, 0.3f, 0.25f);
		Color.A = 1.0f - ChangeAge / 1.8f;
		DrawWords(FString::Printf(TEXT("%+d"), PlayerInfo.GetLastChange()), Color, FVector2D(TextLeft + MoneyWidth * 0.5, CoinCenter.Y - (62.0 + 30.0 * ChangeAge) * Unit), 2.2f);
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

	const AAttic* Attic = ADenActor::Find<AAttic>(GetWorld());
	const bool bRescue = Attic && Attic->GetPhase() != EAtticPhase::Closed;
	switch (State->GetPlace())
	{
	case EPlayerPlace::Den:
		if (bRescue)
		{
			DrawAttic(*Attic, false);
		}
		if (!bRescue || !Attic->IsBoarStunned())
		{
			DrawWallet(*State);
			if (State->GetMoney() >= AFourFacingFearPlayerState::ReleasePrice)
			{
				DrawWayOut();
			}
		}
		break;
	case EPlayerPlace::Attic:
		if (bRescue)
		{
			DrawAttic(*Attic, true);
		}
		break;
	default:
		DrawRescue();
		break;
	}
}

void AFourFacingFearHUD::DrawAttic(const AAttic& Attic, bool bInAttic)
{
	const double Unit = Canvas->ClipY / 1080.0;
	const FLinearColor Danger(1.0f, 0.2f, 0.1f);

	if (Attic.IsBoarStunned())
	{
		const int32 Seconds = FMath::CeilToInt32(Attic.GetTimeLeft());
		DrawCenteredText(FString::Printf(TEXT("RUN AWAY! THE BOAR WAKES UP IN %d"), Seconds), Seconds <= 8 ? Danger : FourFacingFearHUDStyle::Green, 0.05f, 1.8f);
		const AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(GetOwningPawn());
		if (Character && !Character->IsInStunt())
		{
			const double Bounce = 10.0 * Unit * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.0);
			DrawLabel(TEXT("CLIMB THE ROPE!"), PlacePointer(Attic.GetRopeLocation()) + FVector2D(0.0, Bounce), 1.7f);
		}
		return;
	}
	if (Attic.GetPhase() == EAtticPhase::Crack || Attic.GetPhase() == EAtticPhase::Fallen)
	{
		return;
	}

	// The ear of the boar, and what goes in it
	const bool bAngry = Attic.GetPhase() == EAtticPhase::Knock;
	const float Noise = Attic.GetNoise();
	const FLinearColor Color = Noise > 0.7f || bAngry ? Danger : (Noise > 0.4f ? FourFacingFearHUDStyle::Gold : FourFacingFearHUDStyle::Green);
	const FBox2D Bar = DrawBar(0.075f, 0.4f, 0.026f);
	DrawRect(Color, Bar.Min.X, Bar.Min.Y, (Bar.Max.X - Bar.Min.X) * FMath::Clamp(Noise, 0.0f, 1.0f), Bar.Max.Y - Bar.Min.Y);
	const double Shiver = 7.0 * Unit * FMath::Square(Noise);
	const FVector2D Ear(Bar.Min.X - 62.0 * Unit + FMath::FRandRange(-Shiver, Shiver), (Bar.Min.Y + Bar.Max.Y) * 0.5 + FMath::FRandRange(-Shiver, Shiver));
	DrawPicture(EarTexture, Ear, (92.0 + 34.0 * Noise) * Unit);
	if (bInAttic || bAngry)
	{
		DrawEdge(Danger, bAngry ? 0.9f : FMath::Max(0.0f, (Noise - 0.55f) * 1.6f));
	}

	FString Help;
	FLinearColor HelpColor = FourFacingFearHUDStyle::Cream;
	if (bAngry)
	{
		Help = bInAttic ? TEXT("HE HEARD YOU!") : TEXT("HE HEARD THEM!");
		HelpColor = Danger;
	}
	else if (Attic.IsCovered())
	{
		Help = bInAttic ? TEXT("SOMEONE PLAYS BELOW: HE HEARS LESS. PUSH!") : TEXT("YOUR GAME COVERS THEIR NOISE!");
		HelpColor = FourFacingFearHUDStyle::Green;
	}
	else
	{
		Help = bInAttic ? TEXT("WALK AGAINST THE PIANO TO PUSH IT. STOP BEFORE HE HEARS YOU") : TEXT("START A GAME TO COVER THEIR NOISE");
	}
	DrawCenteredText(Help, HelpColor, 0.125f, 1.2f);
}

FVector2D AFourFacingFearHUD::PlacePointer(const FVector& Goal) const
{
	FVector View;
	FRotator ViewRotation;
	GetOwningPlayerController()->GetPlayerViewPoint(View, ViewRotation);
	const FVector Local = ViewRotation.UnrotateVector(Goal - View);
	const FVector Projected = Project(Goal);
	FVector2D Place(Projected.X, Projected.Y);
	if (Local.X < 1.0)
	{
		// Behind: on the side where the player has to turn
		Place = FVector2D(Local.Y > 0.0 ? Canvas->ClipX : 0.0, Canvas->ClipY * 0.5);
	}
	Place.X = FMath::Clamp(Place.X, Canvas->ClipX * 0.06, Canvas->ClipX * 0.94);
	Place.Y = FMath::Clamp(Place.Y, Canvas->ClipY * 0.28, Canvas->ClipY * 0.74);
	return Place;
}

void AFourFacingFearHUD::DrawRescue()
{
	const APawn* Pawn = GetOwningPawn();
	const ARescueHatch* Hatch = Pawn ? ARescueHatch::FindClosest(GetWorld(), Pawn->GetActorLocation()) : nullptr;
	const FString Names = Hatch ? ARescueHatch::GetCaptives(GetWorld()) : FString();
	if (Names.IsEmpty())
	{
		return;
	}

	// The words above the trapdoor are enough when it is close
	const double Distance = FVector::Dist(Pawn->GetActorLocation(), Hatch->GetActorLocation());
	if (Distance < 420.0 || Distance > 12000.0)
	{
		return;
	}
	const FString Text = FString::Printf(TEXT("SAVE %s   %d m"), *Names, FMath::RoundToInt32(Distance / 100.0));
	FVector2D Place = PlacePointer(Hatch->GetActorLocation() + FVector(0.0, 0.0, 150.0));
	const double HalfWidth = MeasureText(Text, 1.3f).X * 0.5 + Canvas->ClipX * 0.02;
	Place.X = FMath::Clamp(Place.X, HalfWidth, Canvas->ClipX - HalfWidth);
	DrawLabel(Text, Place, 1.3f);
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
		Objective = FString::Printf(TEXT("{lever}  %d / %d"), Cellar->GetNumPulled(), ACellarPuzzle::NumLevers);
	}
	else
	{
		Objective = TEXT("FIND THE KEY");
	}
	DrawCenteredText(Objective, FourFacingFearHUDStyle::Gold, 0.05f, 1.6f);

	DrawWithKeys(TEXT("#") + GetKeyName(EGameKey::Radio) + TEXT("|Hold to talk in the walkie-talkie"), FLinearColor(0.7f, 0.7f, 0.7f), FVector2D(Canvas->ClipX * 0.5, Canvas->ClipY * 0.97), 1.0f);
}

void AFourFacingFearHUD::DrawPicture(UTexture2D* Picture, const FVector2D& Center, double Size, const FLinearColor& Tint)
{
	if (Picture)
	{
		DrawTexture(Picture, Center.X - Size * 0.5, Center.Y - Size * 0.5, Size, Size, 0.0f, 0.0f, 1.0f, 1.0f, Tint);
	}
}

void AFourFacingFearHUD::DrawEdge(const FLinearColor& Color, float Strength)
{
	if (EdgeTexture && Strength > 0.01f)
	{
		DrawTexture(EdgeTexture, 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor(Color.R, Color.G, Color.B, FMath::Min(Strength, 1.0f)));
	}
}

void AFourFacingFearHUD::DrawSearch(const ASalonPuzzle& Salon)
{
	constexpr double Patience = 15.0;
	const int32 Wanted = static_cast<int32>(Salon.GetWanted());
	const double Time = GetWorld()->GetTimeSeconds();
	const double Alpha = FMath::Clamp((Time - WantedTime - Patience) / 1.5, 0.0, 0.95);
	if (Alpha <= 0.0 || !FindTextures.IsValidIndex(Wanted))
	{
		return;
	}

	for (TActorIterator<ASalonItem> It(GetWorld()); It; ++It)
	{
		if (It->GetKind() != Salon.GetWanted() || It->GetHolder() || It->IsDelivered())
		{
			continue;
		}

		const FVector2D Place = PlacePointer(It->GetActorLocation() + FVector(0.0, 0.0, 130.0));
		const double Unit = Canvas->ClipY / 1080.0;
		const FLinearColor Tint(1.0f, 1.0f, 1.0f, static_cast<float>(Alpha));
		DrawBrush(Place, FVector2D(26.0, 44.0) * Unit, FLinearColor(0.004f, 0.003f, 0.003f, 0.7f * static_cast<float>(Alpha)));
		DrawPicture(FindTextures[Wanted], Place, (62.0 + 5.0 * FMath::Sin(Time * 4.0)) * Unit, Tint);
	}
}

void AFourFacingFearHUD::DrawSalon()
{
	const AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(GetOwningPawn());
	const ASalonPuzzle* Salon = ADenActor::Find<ASalonPuzzle>(GetWorld());
	const AFourFacingFearGameState* EscapeState = GetWorld()->GetGameState<AFourFacingFearGameState>();
	if (!Character || !Salon || !Salon->IsOpen() || !Salon->Contains(Character->GetActorLocation()) || (EscapeState && !EscapeState->IsRunInProgress()))
	{
		return;
	}

	// Nothing must hide the face of Momo
	if (Salon->GetVictim() == Character)
	{
		return;
	}

	const FLinearColor Danger(1.0f, 0.2f, 0.1f);
	if (Salon->GetPhase() == ESalonPhase::Escape)
	{
		DrawCenteredText(TEXT("RUN TO THE CAT FLAP!"), FourFacingFearHUDStyle::Green, 0.05f, 1.8f);
		return;
	}

	const double Unit = Canvas->ClipY / 1080.0;
	const double CenterX = Canvas->ClipX * 0.5;
	const double Time = GetWorld()->GetTimeSeconds();
	const float Age = Salon->GetPhaseAge();
	const float Suspicion = Salon->GetSuspect() == Character ? Salon->GetSuspicion() : 0.0f;

	// Eyes closed and green: move. Half open and orange: get ready. Wide open and red: do not move
	int32 Face = 0;
	double Zoom = 1.0 + 0.25 * FMath::Max(0.0, 1.0 - Age / 0.25);
	double Shake = 0.0;
	switch (Salon->GetPhase())
	{
	case ESalonPhase::Cough:
		Face = 1;
		Zoom += 0.07 * FMath::Sin(Time * 16.0);
		DrawEdge(FourFacingFearHUDStyle::Gold, 0.45f + 0.25f * static_cast<float>(FMath::Sin(Time * 16.0)));
		break;
	case ESalonPhase::Silence:
		Face = Suspicion > 0.05f ? 3 : 2;
		Zoom *= 1.2 + 0.5 * Suspicion;
		Shake = 9.0 * Suspicion * Unit;
		DrawEdge(Danger, 0.6f + 0.4f * Suspicion);
		break;
	default:
		// A short green light when it is safe again
		DrawEdge(FourFacingFearHUDStyle::Green, 0.7f * FMath::Clamp(1.0f - Age / 1.1f, 0.0f, 1.0f));
		break;
	}
	const FVector2D FaceCenter(CenterX - 100.0 * Unit + FMath::FRandRange(-Shake, Shake), 100.0 * Unit + FMath::FRandRange(-Shake, Shake));
	DrawPicture(MomoTextures.IsValidIndex(Face) ? MomoTextures[Face].Get() : nullptr, FaceCenter, 140.0 * Unit * Zoom);

	// What to bring now, thrown on the screen when it changes
	const FVector2D CardCenter(CenterX + 100.0 * Unit, 88.0 * Unit);
	const int32 Wanted = static_cast<int32>(Salon->GetWanted());
	if (Wanted != ShownWanted)
	{
		ShownWanted = Wanted;
		WantedTime = Time;
	}
	if (FindTextures.IsValidIndex(Wanted))
	{
		const double Throw = 1.0 + 1.2 * FMath::Square(FMath::Max(0.0, 1.0 - (Time - WantedTime) / 0.45));
		DrawBrush(CardCenter, FVector2D(50.0, 92.0) * Unit, FourFacingFearHUDStyle::Stroke);
		DrawPicture(FindTextures[Wanted], CardCenter, 122.0 * Unit * Throw);
	}

	// What is already on the doormat
	for (int32 Index = 0; Index < ASalonPuzzle::NumItems; ++Index)
	{
		const FVector2D Place(CardCenter.X + (Index - (ASalonPuzzle::NumItems - 1) * 0.5) * 44.0 * Unit, 186.0 * Unit);
		if (Salon->IsDelivered(static_cast<ESalonItem>(Index)) && FindTextures.IsValidIndex(Index))
		{
			DrawPicture(FindTextures[Index], Place, 42.0 * Unit);
		}
		else
		{
			DrawPicture(DotTexture, Place, 14.0 * Unit, FLinearColor(1.0f, 1.0f, 1.0f, 0.5f));
		}
	}

	DrawSearch(*Salon);

	if (Suspicion > 0.05f)
	{
		const FBox2D Alert = DrawBar(0.235f, 0.36f, 0.018f);
		DrawRect(Danger, Alert.Min.X, Alert.Min.Y, (Alert.Max.X - Alert.Min.X) * Suspicion, Alert.Max.Y - Alert.Min.Y);
	}

	const ASalonItem* Item = ASalonItem::GetHeldBy(Character);
	if (!Item)
	{
		return;
	}

	// What it does, how long it will wait, then the keys
	const float Level = Item->GetMeter();
	const bool bUrgent = Level > 0.6f;
	DrawCenteredText(Item->GetHint(), bUrgent ? Danger : FourFacingFearHUDStyle::Cream, 0.77f, 1.4f);
	const FBox2D Bar = DrawBar(0.825f, 0.34f, 0.016f);
	DrawRect(bUrgent ? Danger : FourFacingFearHUDStyle::Gold, Bar.Min.X, Bar.Min.Y, (Bar.Max.X - Bar.Min.X) * Level, Bar.Max.Y - Bar.Min.Y);
	DrawWithKeys(TEXT("#") + GetKeyName(EGameKey::Primary) + TEXT("|Throw     |#") + GetKeyName(EGameKey::Interact) + TEXT("|Put down"), FourFacingFearHUDStyle::Cream, FVector2D(Canvas->ClipX * 0.5, Canvas->ClipY * 0.9), 1.4f);
}

void AFourFacingFearHUD::DrawPaper(UTexture* Picture, const FVector2D& Center, double Width, float Brightness)
{
	const double Height = Width / AStudioPuzzle::PhotoRatio;
	const double Border = Width * 0.035;
	const FVector2D Corner = Center - FVector2D(Width, Height) * 0.5;

	// Wider at the bottom, like the instant ones
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), Corner.X - Border + 6.0, Corner.Y - Border + 8.0, Width + Border * 2.0, Height + Border * 4.5);
	DrawRect(FLinearColor(0.72f, 0.68f, 0.58f), Corner.X - Border, Corner.Y - Border, Width + Border * 2.0, Height + Border * 4.5);
	DrawRect(FLinearColor(0.01f, 0.01f, 0.012f), Corner.X, Corner.Y, Width, Height);
	if (Picture && Brightness > 0.0f)
	{
		DrawTexture(Picture, Corner.X, Corner.Y, Width, Height, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor(Brightness, Brightness, Brightness), BLEND_Opaque);
	}
}

void AFourFacingFearHUD::DrawViewfinder(const AStudioPuzzle& Studio)
{
	const double Width = Canvas->ClipX;
	const double Height = Canvas->ClipY;
	const double Unit = Height / 1080.0;

	FBox2D Scene;
	FBox2D ModelBox;
	AStudioPuzzle::GetViewfinder(FVector2D(Width, Height), Scene, ModelBox);
	const FVector2D Corner = Scene.Min;
	const double PictureWidth = Scene.GetSize().X;
	const double PictureHeight = Scene.GetSize().Y;

	// Black around the scene
	const FLinearColor Dark(0.0f, 0.0f, 0.0f, 0.98f);
	DrawRect(Dark, 0.0f, 0.0f, Corner.X, Height);
	DrawRect(Dark, Scene.Max.X, 0.0f, Width - Scene.Max.X, Height);
	DrawRect(Dark, Corner.X, 0.0f, PictureWidth, Corner.Y);
	DrawRect(Dark, Corner.X, Scene.Max.Y, PictureWidth, Height - Scene.Max.Y);

	// Marks in the corners
	const FLinearColor Mark(0.9f, 0.86f, 0.75f, 0.8f);
	const double Length = 70.0 * Unit;
	const double Thickness = FMath::Max(2.0, 4.0 * Unit);
	const double Margin = 40.0 * Unit;
	for (const double SideX : { 0.0, 1.0 })
	{
		for (const double SideY : { 0.0, 1.0 })
		{
			const double X = Corner.X + Margin + SideX * (PictureWidth - Margin * 2.0);
			const double Y = Corner.Y + Margin + SideY * (PictureHeight - Margin * 2.0);
			DrawRect(Mark, X - SideX * Length, Y - SideY * Thickness, Length, Thickness);
			DrawRect(Mark, X - SideX * Thickness, Y - SideY * Length, Thickness, Length);
		}
	}

	// The model, next to it
	const double ModelWidth = ModelBox.GetSize().X;
	DrawPaper(Studio.GetModelPicture(), ModelBox.GetCenter(), ModelWidth, 1.0f);
	DrawWords(TEXT("MAKE THIS PICTURE"), FLinearColor(0.03f, 0.022f, 0.015f), FVector2D(ModelBox.GetCenter().X, ModelBox.Max.Y + ModelWidth * 0.06), 1.3f, false);
}

void AFourFacingFearHUD::DrawNewPhoto(const AStudioPuzzle& Studio)
{
	// Comes out of the camera, gets clear little by little, then the mistakes are circled one by one
	constexpr float StartTime = 0.45f;
	constexpr float ClearTime = 2.6f;
	constexpr float MistakeTime = 3.0f;
	constexpr float EndTime = 6.8f;

	const float Age = Studio.GetPhotoAge();
	if (Studio.GetPhotos().IsEmpty() || Age < StartTime || Age > EndTime)
	{
		return;
	}
	const FStudioPhoto& Photo = Studio.GetPhotos().Last();

	const double Height = Canvas->ClipY;
	const double Width = Height * 0.88;
	const double Slide = FMath::InterpEaseOut(1.0, 0.0, FMath::Clamp((Age - StartTime) / 0.5, 0.0, 1.0), 3.0) + FMath::InterpEaseIn(0.0, 1.0, FMath::Clamp((Age - EndTime + 0.3) / 0.3, 0.0, 1.0), 3.0);
	const FVector2D Center(Canvas->ClipX * 0.5, Height * (0.47 + 0.95 * Slide));
	const float Brightness = FMath::Square(FMath::Clamp((Age - StartTime - 0.2f) / (ClearTime - StartTime), 0.0f, 1.0f));
	DrawPaper(Photo.Texture, Center, Width, Brightness);

	const FVector2D Size(Width, Width / AStudioPuzzle::PhotoRatio);
	const auto DrawRing = [&](int32 Place, bool bMonster, int32 Order)
	{
		const float RingAge = Age - MistakeTime - 0.25f * Order;
		if (RingAge < 0.0f || !RingTexture)
		{
			return;
		}
		const double Pop = 1.0 + 0.5 * FMath::Square(1.0 - FMath::Min(1.0, RingAge / 0.15));
		const FVector2D Middle = Center + (Studio.GetPlaceOnPhoto(Place, bMonster) - FVector2D(0.5, 0.5)) * Size;
		const FVector2D RingSize = FVector2D(Width * 0.2, Width * (bMonster ? 0.2 : 0.36)) * Pop;
		DrawTexture(RingTexture, Middle.X - RingSize.X * 0.5, Middle.Y - RingSize.Y * 0.5, RingSize.X, RingSize.Y, 0.0f, 0.0f, 1.0f, 1.0f);
	};

	int32 NumRings = 0;
	for (int32 Place = 0; Place < AStudioPuzzle::NumPlaces; ++Place)
	{
		if ((Photo.Errors & (1 << Place)) != 0)
		{
			DrawRing(Place, false, NumRings++);
		}
	}
	if (Photo.BombPlace != INDEX_NONE)
	{
		DrawRing(Photo.BombPlace, true, NumRings);
	}

	if (Age >= MistakeTime)
	{
		const FString Result = Photo.bGood ? TEXT("PERFECT!") : (Photo.BombPlace != INDEX_NONE ? TEXT("WHO IS THAT?!") : TEXT("AGAIN!"));
		const FLinearColor Color = Photo.bGood ? FLinearColor(0.02f, 0.3f, 0.05f) : FLinearColor(0.5f, 0.01f, 0.01f);
		DrawWords(Result, Color, Center + FVector2D(0.0, Size.Y * 0.5 + Width * 0.062), 3.0f, false);
	}
}

void AFourFacingFearHUD::DrawAlbum(const AStudioPuzzle& Studio)
{
	TArray<const FStudioPhoto*> Album;
	for (const FStudioPhoto& Photo : Studio.GetPhotos())
	{
		if (Photo.bGood)
		{
			Album.Add(&Photo);
		}
	}
	if (Album.IsEmpty())
	{
		return;
	}

	// The family picture in the middle, the other ones below
	const double Height = Canvas->ClipY;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f), 0.0f, 0.0f, Canvas->ClipX, Height);
	DrawPaper(Album.Last()->Texture, FVector2D(Canvas->ClipX * 0.5, Height * 0.4), Height * 0.78, 1.0f);
	const int32 NumOthers = FMath::Min(4, Album.Num() - 1);
	for (int32 Index = 0; Index < NumOthers; ++Index)
	{
		const double X = Canvas->ClipX * 0.5 + (Index - (NumOthers - 1) * 0.5) * Height * 0.36;
		DrawPaper(Album[Index]->Texture, FVector2D(X, Height * 0.85), Height * 0.3, 1.0f);
	}
}

void AFourFacingFearHUD::DrawStudio()
{
	const APawn* Pawn = GetOwningPawn();
	const AStudioPuzzle* Studio = ADenActor::Find<AStudioPuzzle>(GetWorld());
	if (!Pawn || !Studio || !Studio->IsOpen())
	{
		return;
	}

	// Wherever the run ends
	const AFourFacingFearGameState* EscapeState = GetWorld()->GetGameState<AFourFacingFearGameState>();
	if (EscapeState && EscapeState->GetPhase() == EEscapePhase::Escaped)
	{
		DrawAlbum(*Studio);
		return;
	}
	if (!Studio->Contains(Pawn->GetActorLocation()) || (EscapeState && !EscapeState->IsRunInProgress()))
	{
		return;
	}

	const AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(Pawn);
	const bool bUsed = AStudioPuzzle::GetUsedBy(Character) != nullptr;
	const bool bShooting = bUsed && Studio->IsShooting(Character);
	const bool bActive = Studio->GetPhase() == EStudioPhase::Posing || Studio->GetPhase() == EStudioPhase::Countdown;
	const double CenterX = Canvas->ClipX * 0.5;

	if (bShooting)
	{
		DrawViewfinder(*Studio);
	}

	if (bActive)
	{
		const FString Title = FString::Printf(TEXT("PHOTO %d / %d"), Studio->GetRound() + 1, AStudioPuzzle::NumRounds);
		DrawCenteredText(Title, FourFacingFearHUDStyle::Gold, 0.05f, 1.6f);
		if (!bShooting)
		{
			const APlayerState* PhotographerState = Studio->GetPhotographer() ? Studio->GetPhotographer()->GetPlayerState() : nullptr;
			const FString PhotographerText = Studio->GetPhotographer() == Character ? FString(TEXT("YOU ARE THE PHOTOGRAPHER"))
				: FString::Printf(TEXT("PHOTOGRAPHER: %s"), PhotographerState ? *PhotographerState->GetPlayerName() : TEXT("?"));
			DrawCenteredText(PhotographerText, FourFacingFearHUDStyle::Cream, 0.115f, 1.2f);
		}
	}

	if (bUsed && bActive)
	{
		const FString Main = FString(bShooting ? TEXT("|Take the picture     |#") : TEXT("|Change pose     |#"));
		DrawWithKeys(TEXT("#") + GetKeyName(EGameKey::Primary) + Main + GetKeyName(EGameKey::Secondary) + TEXT("|Leave"), FourFacingFearHUDStyle::Cream, FVector2D(CenterX, Canvas->ClipY * 0.93), 1.5f);
	}
	if (Studio->GetPhase() == EStudioPhase::Countdown && Studio->GetSecondsLeft() > 0)
	{
		const bool bLast = Studio->GetSecondsLeft() <= 3;
		DrawCenteredText(FString::FromInt(Studio->GetSecondsLeft()), bLast ? FLinearColor(1.0f, 0.3f, 0.2f) : FLinearColor::White, 0.2f, bLast ? 6.0f : 4.0f);
	}

	DrawNewPhoto(*Studio);

	// Blinds for a moment
	const float Flash = 1.0f - Studio->GetPhotoAge() / 0.35f;
	if (Flash > 0.0f)
	{
		DrawRect(FLinearColor(1.0f, 1.0f, 0.97f, FMath::Min(1.0f, Flash * 1.4f)), 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);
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
