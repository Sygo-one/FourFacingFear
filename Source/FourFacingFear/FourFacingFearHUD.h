// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/HUD.h"
#include "FourFacingFearHUD.generated.h"

class UFont;
class AAttic;
class AFourFacingFearPlayerState;
class AInteractiveSpot;
class ASalonPuzzle;
class AStudioPuzzle;
class UTexture;
class UTexture2D;
struct FStudioPhoto;
enum class EGameKey : uint8;

/**
 *  Everything drawn on the screen during a run: center dot, key on the object the player looks at, dots on
 *  the other ones, messages, wallet of the den and noise of the attic.
 */
UCLASS()
class FOURFACINGFEAR_API AFourFacingFearHUD : public AHUD
{
	GENERATED_BODY()

public:

	AFourFacingFearHUD();

	virtual void DrawHUD() override;

protected:

	virtual void BeginPlay() override;

	/** 1 is a small text. Same size on every screen */
	FSlateFontInfo GetFont(float Scale) const;
	FVector2D MeasureText(const FString& Text, float Scale) const;

	/** Cuts a text around {coin} and {lever}, which are replaced by a picture. The pieces are null for a text */
	TArray<TPair<FString, UTexture2D*>> CutAroundIcons(const FString& Text) const;

	/** Without any picture inside */
	FVector2D MeasurePlainText(const FString& Text, float Scale) const;
	void DrawPlainWords(const FString& Text, const FLinearColor& Color, const FVector2D& Corner, float Scale, bool bShadow);

	/** Text around a point, in pixels */
	void DrawWords(const FString& Text, const FLinearColor& Color, const FVector2D& Center, float Scale, bool bShadow = true);

	/** Dark brush stroke, or another color, behind a text. The size is the one of the text */
	void DrawBrush(const FVector2D& Center, const FVector2D& TextSize, const FLinearColor& Color);

	/** Everything drawn until PopTilt turns and grows around a point */
	void PushTilt(const FVector2D& Center, double Degrees, double Zoom = 1.0);
	void PopTilt();

	/** True while the player faces the boar: nothing must hide his head */
	bool IsFacingBoar() const;

	/** Big message in the middle of the screen, on a brush stroke of its color */
	void DrawMessage();

	/** Text on a brush stroke */
	void DrawLabel(const FString& Text, const FVector2D& Center, float Scale);

	/** Key of a keyboard with its name. The sizes are in pixels */
	void DrawKey(const FString& KeyName, const FVector2D& Center, double Height, const FLinearColor& Tint = FLinearColor::White);
	double GetKeyWidth(const FString& KeyName, double Height) const;

	/** Texts and keys on the same line, separated by |. The keys start with # */
	void DrawWithKeys(const FString& Text, const FLinearColor& Color, const FVector2D& Center, float Scale, double Zoom = 1.0);

	/** Name of the key chosen in the settings. LMB and RMB are drawn as a mouse */
	FString GetKeyName(EGameKey Key) const;

	/** Where to draw something on an object. False if it is behind the player */
	bool FindMarker(const AActor* Actor, FVector& OutWorld, FVector2D& OutScreen) const;

	/** Dots on what can be used around the player */
	void DrawMarkers(const AActor* Target);

	/** Text on a brush stroke, centered on the screen. Smaller if it does not fit. Y and OffsetX are fractions of the height */
	void DrawCenteredText(const FString& Text, const FLinearColor& Color, float Y, float Scale, float OffsetX = 0.0f);

	/** Countdown and result of the run */
	void DrawRun();

	/** In the den, the keys are painted next to what the player is looking at */
	void UpdateBoard();
	FString GetBoardText(const AInteractiveSpot& Spot) const;

	/** Three pictures that explain a duel. The places of the keys are fractions of the picture */
	void DrawHelp(UTexture2D* Help, const TArray<FVector2D>& KeyPlaces);

	/** Shows where the thing to find is, even through the furniture, to those who have looked for it long enough */
	void DrawSearch(const ASalonPuzzle& Salon);

	/** Key on what the player is looking at */
	void DrawPrompt();

	/** Arm wrestling: balance for everyone in the den, rules and moves for the player */
	void DrawMatch();

	/** Coin and money of the player, in the bottom left corner */
	void DrawWallet(const AFourFacingFearPlayerState& PlayerInfo);

	/** Shows the door to a player who has enough money to leave the den */
	void DrawWayOut();

	/** Beer duel: mugs of both sides for everyone in the den, what the boar does for the player */
	void DrawDuel();

	/** Television of the den: name of the teammate, keys, then the double or nothing */
	void DrawSpyScreen();

	/** Bar centered on the screen. Y and the size are fractions of the height */
	FBox2D DrawBar(float Y, float Width, float Height);

	/** Wallet, noise of the attic or way to the captives, depending on where the player is */
	void DrawPlace();

	/** What the boar hears, for the rescuers and for the captives who cover them. Then the way out */
	void DrawAttic(const AAttic& Attic, bool bInAttic);

	/** Shows the trapdoor from anywhere in the house */
	void DrawRescue();

	/** Place on the screen of something that can be behind a wall, or behind the player */
	FVector2D PlacePointer(const FVector& Goal) const;

	/** Who talks in the walkie-talkies, and the levers of the cellar */
	void DrawRadio();
	void DrawCellar();

	/** Photo studio: who takes the picture, viewfinder, poses, then the pictures themselves */
	void DrawStudio();

	/** Living room of Momo: his face tells if it is safe to move, next to the thing to find. Then what the player holds */
	void DrawSalon();

	/** Whole picture around a point. The size is in pixels */
	void DrawPicture(UTexture2D* Picture, const FVector2D& Center, double Size, const FLinearColor& Tint = FLinearColor::White);

	/** Colored border of the screen, seen without looking at it */
	void DrawEdge(const FLinearColor& Color, float Strength);
	void DrawViewfinder(const AStudioPuzzle& Studio);

	/** Paper picture around a point. The width is in pixels, and the picture is black at 0 */
	void DrawPaper(UTexture* Picture, const FVector2D& Center, double Width, float Brightness);

	/** Picture that comes out of the camera, with the mistakes */
	void DrawNewPhoto(const AStudioPuzzle& Studio);

	/** Every good picture, once the run is over */
	void DrawAlbum(const AStudioPuzzle& Studio);

private:

	UPROPERTY(Transient)
	TObjectPtr<UFont> TextFont;

	/** Made by RawMesh/Sculpt/quads_out.py */
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> KeyTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> DotTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> BrushTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> MouseLeftTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> MouseRightTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> CoinTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> LeverTexture;

	/** Red circle drawn by hand */
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> RingTexture;

	/** Face of Momo: sleeps, wakes up, watches, has seen the player. Made by RawMesh/Sculpt/momo_icons.py */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTexture2D>> MomoTextures;

	/** The things to find in his living room. Made by RawMesh/Sculpt/item_icons.py */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTexture2D>> FindTextures;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> EdgeTexture;

	/** Ear of the boar. Made by RawMesh/Sculpt/ear.py */
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> EarTexture;

	/** Rules of the duels. Made by RawMesh/Sculpt/help_ui.py */
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> HelpArmTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> HelpBeerTexture;

	TWeakObjectPtr<AInteractiveSpot> ShownBoard;

	/** Last thing to find, and since when */
	int32 ShownWanted = -1;
	double WantedTime = 0.0;

	/** The current message is shown lower, under the head of the boar */
	bool bLowMessage = false;

	/** What the player looks at, and since when */
	TWeakObjectPtr<const AActor> FocusedActor;
	double FocusTime = 0.0;
};
