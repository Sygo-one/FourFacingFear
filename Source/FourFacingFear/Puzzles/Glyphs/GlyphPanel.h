// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GlyphPanel.generated.h"

class AGlyphTile;
class USceneComponent;
class UTextRenderComponent;

/**
 *  Wall panel of the glyph puzzle: a grid of keys, with a row of displays above it.
 *  The pivot is on the floor, against the wall. The local X axis points towards the player.
 */
UCLASS()
class FOURFACINGFEAR_API AGlyphPanel : public AActor
{
	GENERATED_BODY()

public:

	static constexpr int32 NumKeys = 9;
	static constexpr int32 NumDisplays = 5;

	AGlyphPanel();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Spawns the tiles (server only) */
	void SpawnTiles();

	/** Makes every tile blank (server only) */
	void Clear();

	/** Shows the glyphs to describe (server only) */
	void ShowDisplays(const TArray<int32>& Glyphs);

	/** Shows the glyphs to choose from (server only) */
	void ShowKeys(const TArray<int32>& Glyphs);

	/** Turns every glyph of the panel red (server only) */
	void SetWrong();

	/** Turns a display green, so that the player describing it knows it was found (server only) */
	void SetDisplayCorrect(int32 Index);

	/** Plays the sound of a completed round on every machine */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayRoundComplete();

	/** Text above the panel (server only) */
	void SetProgressText(const FString& NewText);

	const TArray<TObjectPtr<AGlyphTile>>& GetKeys() const { return Keys; }

protected:

	AGlyphTile* SpawnTile(float Y, float Z);

	UFUNCTION()
	void OnRep_ProgressText();

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> PanelRoot;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UTextRenderComponent> ProgressLabel;

	UPROPERTY(ReplicatedUsing=OnRep_ProgressText)
	FString ProgressText;

private:

	/** Only filled on the server */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AGlyphTile>> Keys;

	/** Only filled on the server */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AGlyphTile>> Displays;
};
