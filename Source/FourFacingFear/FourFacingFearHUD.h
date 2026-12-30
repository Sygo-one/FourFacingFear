// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/HUD.h"
#include "FourFacingFearHUD.generated.h"

class UFont;
class AStudioPuzzle;
class UTexture;
class UTexture2D;
struct FStudioPhoto;
enum class EGameKey : uint8;

/**
 *  Everything drawn on the screen during a run: center dot, key on the object the player looks at, dots on
 *  the other ones, messages, wallet of the den and keys of the burrow.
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

	/** Text around a point, in pixels */
	void DrawWords(const FString& Text, const FLinearColor& Color, const FVector2D& Center, float Scale, bool bShadow = true);

	/** Same thing, on a soft shade that makes it easy to read */
	void DrawLabel(const FString& Text, const FVector2D& Center, float Scale);

	/** Key of a keyboard with its name. The sizes are in pixels */
	void DrawKey(const FString& KeyName, const FVector2D& Center, double Height, const FLinearColor& Tint = FLinearColor::White);
	double GetKeyWidth(const FString& KeyName, double Height) const;

	/** Texts and keys on the same line, separated by |. The keys start with # */
	void DrawWithKeys(const FString& Text, const FLinearColor& Color, const FVector2D& Center, float Scale);

	/** Name of the key chosen in the settings */
	FString GetKeyName(EGameKey Key) const;

	/** Where to draw something on an object. False if it is behind the player */
	bool FindMarker(const AActor* Actor, FVector& OutWorld, FVector2D& OutScreen) const;

	/** Dots on what can be used around the player */
	void DrawMarkers(const AActor* Target);

	/** Text with a shadow, centered on the screen. Y and OffsetX are fractions of the height */
	void DrawCenteredText(const FString& Text, const FLinearColor& Color, float Y, float Scale, float OffsetX = 0.0f);

	/** Countdown and result of the run */
	void DrawRun();

	/** Key on what the player is looking at */
	void DrawPrompt();

	/** Arm wrestling: balance for everyone in the den, rules and moves for the player */
	void DrawMatch();

	/** Beer duel: mugs of both sides for everyone in the den, belly for the player */
	void DrawDuel();

	/** Television of the den: name of the teammate, keys, then the double or nothing */
	void DrawSpyScreen();

	/** Bar centered on the screen. Y and the size are fractions of the height */
	FBox2D DrawBar(float Y, float Width, float Height);

	/** Wallet or keys, depending on where the player is */
	void DrawPlace();

	/** Who talks in the walkie-talkies, and the levers of the cellar */
	void DrawRadio();
	void DrawCellar();

	/** Photo studio: who takes the picture, viewfinder, poses, then the pictures themselves */
	void DrawStudio();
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
	TObjectPtr<UTexture2D> ShadeTexture;

	/** Red circle drawn by hand */
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> RingTexture;

	/** What the player looks at, and since when */
	TWeakObjectPtr<const AActor> FocusedActor;
	double FocusTime = 0.0;
};
