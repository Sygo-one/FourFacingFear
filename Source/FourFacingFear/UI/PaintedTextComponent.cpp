// Four Facing Fear

#include "PaintedTextComponent.h"
#include "CanvasItem.h"
#include "Components/TextRenderComponent.h"
#include "Den/DenActor.h"
#include "Engine/Canvas.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Fonts/FontMeasure.h"
#include "FourFacingFear.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "HandFonts.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Rendering/SlateRenderer.h"

namespace FourFacingFearPaintedText
{
	/** Same colors as on the signs of the den */
	const FLinearColor Cream(0.90f, 0.76f, 0.46f);
	const FLinearColor Gold(0.81f, 0.41f, 0.042f);
	const FLinearColor DarkGold(0.31f, 0.13f, 0.018f);
	const FLinearColor Wood(0.076f, 0.008f, 0.006f);
	const FLinearColor Ink(0.008f, 0.005f, 0.004f);

	/** The material only keeps what is above -0.5: even the black ink is visible */
	const FLinearColor Nothing(-1.0f, -1.0f, -1.0f, 1.0f);

	/** In points: a letter is 64 pixels high */
	constexpr float FontSize = 48.0f;
	constexpr double LetterPixels = 64.0;

	/** Around the letters, for their shadow or for the edge of the board */
	constexpr double Margin = 8.0;
	constexpr double BoardMarginX = 50.0;
	constexpr double BoardMarginY = 22.0;
	constexpr double BoardMinWidth = 520.0;

	/** Size of the mesh in cm */
	constexpr double MeshWidth = 90.0;
	constexpr double MeshHeight = 60.0;

	const TCHAR* const KeyPrefix = TEXT("key:");

	struct FLine
	{
		/** Words, or the name of a picture */
		TArray<FString> Pieces;
		FSlateFontInfo Font;
		FLinearColor Color;
		FVector2D Size = FVector2D::ZeroVector;
	};

	UTexture2D* GetIcon(const FString& Piece)
	{
		if (Piece == TEXT("coin"))
		{
			return LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Coin.T_Coin"));
		}
		if (Piece == TEXT("lever"))
		{
			return LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_LeverIcon.T_LeverIcon"));
		}
		if (Piece == TEXT("left mouse"))
		{
			return LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_MouseLeft.T_MouseLeft"));
		}
		return Piece == TEXT("right mouse") ? LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_MouseRight.T_MouseRight")) : nullptr;
	}

	FVector2D Measure(const FString& Words, const FSlateFontInfo& Font)
	{
		return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(FStringView(Words), Font);
	}

	FSlateFontInfo GetKeyFont()
	{
		return FSlateFontInfo(FHandFonts::GetText(), FontSize, TEXT("Default"));
	}

	/** Width of a piece in a line */
	double GetWidth(const FString& Piece, const FLine& Line)
	{
		if (Piece.StartsWith(KeyPrefix))
		{
			return FMath::Max(Line.Size.Y, Measure(Piece.RightChop(FCString::Strlen(KeyPrefix)), GetKeyFont()).X + Line.Size.Y * 0.5);
		}
		return GetIcon(Piece) ? Line.Size.Y : Measure(Piece, Line.Font).X;
	}

	void DrawPicture(UCanvas& Canvas, const UTexture2D& Picture, const FVector2D& Corner, const FVector2D& Size, double Left = 0.0, double Right = 1.0)
	{
		FCanvasTileItem Tile(Corner, Picture.GetResource(), Size, FVector2D(Left, 0.0), FVector2D(Right, 1.0), FLinearColor::White);
		Tile.BlendMode = SE_BLEND_Translucent;
		Canvas.DrawItem(Tile);
	}

	void DrawWords(UCanvas& Canvas, const FString& Words, const FSlateFontInfo& Font, const FVector2D& Corner, const FLinearColor& Color)
	{
		FCanvasTextItem Item(Corner, FText::FromString(Words), Font, Color);
		Canvas.DrawItem(Item);
	}

	void DrawKey(UCanvas& Canvas, const FString& Name, const FVector2D& Corner, double Width, double Height)
	{
		if (const UTexture2D* Key = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Key.T_Key")))
		{
			// The sides keep their shape, and the middle is stretched for the long names
			constexpr double Side = 0.4;
			const double SideWidth = Height * Side;
			DrawPicture(Canvas, *Key, Corner, FVector2D(SideWidth, Height), 0.0, Side);
			DrawPicture(Canvas, *Key, Corner + FVector2D(SideWidth, 0.0), FVector2D(Width - SideWidth * 2.0, Height), Side, 1.0 - Side);
			DrawPicture(Canvas, *Key, Corner + FVector2D(Width - SideWidth, 0.0), FVector2D(SideWidth, Height), 1.0 - Side, 1.0);
		}
		const FVector2D NameSize = Measure(Name, GetKeyFont());
		DrawWords(Canvas, Name, GetKeyFont(), Corner + FVector2D(Width - NameSize.X, Height * 0.94 - NameSize.Y) * 0.5, Ink);
	}

	/** Same edges as on the signs of the den */
	void DrawBoard(UCanvas& Canvas, const FVector2D& Size)
	{
		const TPair<double, FLinearColor> Layers[] = {
			TPair<double, FLinearColor>(0.0, Ink),
			TPair<double, FLinearColor>(4.0, Gold),
			TPair<double, FLinearColor>(10.0, Wood),
			TPair<double, FLinearColor>(15.0, DarkGold),
			TPair<double, FLinearColor>(17.0, Wood)
		};
		for (const TPair<double, FLinearColor>& Layer : Layers)
		{
			FCanvasTileItem Tile(FVector2D(Layer.Key), Size - FVector2D(Layer.Key * 2.0), Layer.Value);
			Canvas.DrawItem(Tile);
		}
	}
}

UPaintedTextComponent::UPaintedTextComponent()
{
	SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	SetGenerateOverlapEvents(false);
	CastShadow = false;
}

void UPaintedTextComponent::RemoveOldTexts(const AActor& Actor)
{
	TArray<UTextRenderComponent*> OldTexts;
	Actor.GetComponents(OldTexts);
	for (UTextRenderComponent* OldText : OldTexts)
	{
		OldText->DestroyComponent();
	}
}

void UPaintedTextComponent::SetStyle(float NewLetterSize, EPaintedTextStyle NewStyle)
{
	LetterSize = NewLetterSize;
	Style = NewStyle;
}

void UPaintedTextComponent::SetText(const FString& NewText)
{
	if (NewText == Text)
	{
		return;
	}
	Text = NewText;
	if (HasBegunPlay())
	{
		Paint();
	}
}

double UPaintedTextComponent::GetPaintedHeight() const
{
	return GetRelativeScale3D().Z * FourFacingFearPaintedText::MeshHeight;
}

void UPaintedTextComponent::BeginPlay()
{
	Super::BeginPlay();
	Paint();
}

void UPaintedTextComponent::Paint()
{
	using namespace FourFacingFearPaintedText;

	SetVisibility(false);
	if (Text.IsEmpty() || !FSlateApplication::IsInitialized() || !FApp::CanEverRender())
	{
		return;
	}

	const bool bWall = Style == EPaintedTextStyle::Wall;
	const bool bBoard = Style == EPaintedTextStyle::Board;
	UMaterialInterface* Writing = ADenActor::LoadMaterial(TEXT("Writing"));
	const UFont* FirstFont = bWall ? FHandFonts::GetTitle() : FHandFonts::GetSign();
	const UFont* NextFont = bWall ? FHandFonts::GetText() : FirstFont;
	if (!Writing || !FirstFont || !NextFont)
	{
		UE_LOG(LogFourFacingFear, Warning, TEXT("The text %s cannot be painted. Run Tools/SetupProject.bat"), *Text);
		return;
	}

	// How big is it?
	TArray<FString> Rows;
	Text.ParseIntoArray(Rows, TEXT("<br>"));
	TArray<FLine> Lines;
	FVector2D PictureSize(0.0, 0.0);
	for (const FString& Row : Rows)
	{
		const bool bFirst = Lines.IsEmpty();
		FLine& Line = Lines.AddDefaulted_GetRef();
		Line.Font = FSlateFontInfo(bFirst ? FirstFont : NextFont, FontSize, TEXT("Default"));
		Line.Color = bFirst ? Cream : Gold;
		Row.Replace(TEXT("{"), TEXT("|")).Replace(TEXT("}"), TEXT("|")).ParseIntoArray(Line.Pieces, TEXT("|"));
		Line.Size.Y = Measure(TEXT("A"), Line.Font).Y;
		for (const FString& Piece : Line.Pieces)
		{
			Line.Size.X += GetWidth(Piece, Line);
		}
		PictureSize.X = FMath::Max(PictureSize.X, Line.Size.X);
		PictureSize.Y += Line.Size.Y;
	}
	const FVector2D Margins = bBoard ? FVector2D(BoardMarginX, BoardMarginY) : FVector2D(Margin);
	PictureSize += Margins * 2.0;
	if (bBoard)
	{
		PictureSize.X = FMath::Max(PictureSize.X, BoardMinWidth);
	}
	const int32 Width = FMath::Clamp(FMath::CeilToInt32(PictureSize.X), 8, 4096);
	const int32 Height = FMath::Clamp(FMath::CeilToInt32(PictureSize.Y), 8, 1024);

	if (PaintedPicture && PaintedPicture->SizeX == Width && PaintedPicture->SizeY == Height)
	{
		UKismetRenderingLibrary::ClearRenderTarget2D(this, PaintedPicture, Nothing);
	}
	else
	{
		PaintedPicture = UKismetRenderingLibrary::CreateRenderTarget2D(this, Width, Height, RTF_RGBA16f, Nothing);
	}
	UTextureRenderTarget2D* Picture = PaintedPicture;
	if (!Picture)
	{
		return;
	}
	Picture->AddressX = TA_Clamp;
	Picture->AddressY = TA_Clamp;

	UCanvas* Canvas = nullptr;
	FVector2D CanvasSize;
	FDrawToRenderTargetContext Context;
	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, Picture, Canvas, CanvasSize, Context);
	if (!Canvas)
	{
		return;
	}

	if (bBoard)
	{
		DrawBoard(*Canvas, FVector2D(Width, Height));
	}
	double Top = Margins.Y;
	for (const FLine& Line : Lines)
	{
		FVector2D Corner(FMath::RoundToDouble((Width - Line.Size.X) * 0.5), FMath::RoundToDouble(Top));
		for (const FString& Piece : Line.Pieces)
		{
			const double PieceWidth = GetWidth(Piece, Line);
			if (Piece.StartsWith(KeyPrefix))
			{
				DrawKey(*Canvas, Piece.RightChop(FCString::Strlen(KeyPrefix)), Corner, PieceWidth, Line.Size.Y);
			}
			else if (const UTexture2D* Icon = GetIcon(Piece))
			{
				DrawPicture(*Canvas, *Icon, Corner, FVector2D(Line.Size.Y, Line.Size.Y));
			}
			else
			{
				if (bWall)
				{
					DrawWords(*Canvas, Piece, Line.Font, Corner + FVector2D(3.0, 4.0), Ink);
				}
				else if (!bBoard)
				{
					for (int32 Side = 0; Side < 9; ++Side)
					{
						DrawWords(*Canvas, Piece, Line.Font, Corner + FVector2D(Side % 3 - 1, Side / 3 - 1) * 4.0, Ink);
					}
				}
				DrawWords(*Canvas, Piece, Line.Font, Corner, Line.Color);
			}
			Corner.X += PieceWidth;
		}
		Top += Line.Size.Y;
	}
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Context);

	if (!GetStaticMesh())
	{
		SetStaticMesh(ADenActor::LoadMesh(TEXT("StudioPhoto")));
	}
	if (UMaterialInstanceDynamic* Paper = CreateDynamicMaterialInstance(0, Writing))
	{
		Paper->SetTextureParameterValue(TEXT("Writing"), Picture);
	}
	const double PixelSize = LetterSize / LetterPixels;
	SetRelativeScale3D(FVector(1.0, Width * PixelSize / MeshWidth, Height * PixelSize / MeshHeight));
	SetVisibility(true);
}
