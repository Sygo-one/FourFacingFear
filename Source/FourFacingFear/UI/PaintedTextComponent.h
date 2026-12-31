// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "PaintedTextComponent.generated.h"

class UTextureRenderTarget2D;

enum class EPaintedTextStyle : uint8
{
	/** By hand, straight on a wall */
	Wall,

	/** Same letters as on the signs of the den, with a dark edge */
	Letters,

	/** Same letters, on a board like the signs of the den */
	Board
};

/**
 *  Text painted on the things of the world. Faces +X. The first line is cream, and the next ones are golden.
 *  Some words are pictures: {coin}, {lever}, {left mouse}, {right mouse}, and {key:E} for a key of the keyboard.
 */
UCLASS()
class FOURFACINGFEAR_API UPaintedTextComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:

	UPaintedTextComponent();

	/** The size of the letters is in cm */
	void SetStyle(float NewLetterSize, EPaintedTextStyle NewStyle = EPaintedTextStyle::Wall);

	/** The lines are separated by <br> */
	void SetText(const FString& NewText);

	/** In cm, once it has been painted */
	double GetPaintedHeight() const;

	/** Actors saved in a level may still have their texts of before */
	static void RemoveOldTexts(const AActor& Actor);

protected:

	virtual void BeginPlay() override;

private:

	void Paint();

	/** Used again when the next text has the same size */
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> PaintedPicture;

	FString Text;
	float LetterSize = 15.0f;
	EPaintedTextStyle Style = EPaintedTextStyle::Wall;
};
