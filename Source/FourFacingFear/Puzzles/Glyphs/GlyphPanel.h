// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GlyphPanel.generated.h"

class AGlyphTile;
class UAudioComponent;
class UStaticMeshComponent;
class USceneComponent;
class USoundAttenuation;
class UPaintedTextComponent;
enum class EGlyphTwist : uint8;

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

	virtual void BeginPlay() override;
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

	/** Changes how the tiles behave (server only) */
	void SetTwists(EGlyphTwist DisplayTwist, EGlyphTwist KeyTwist);

	/** Every key goes to the place of another one (server only) */
	void ShuffleKeys();

	/** Heard by the players around the panel */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlaySound(const FString& SoundName, float Volume);

	/** Music of the musical chairs */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastSetMusic(bool bPlaying);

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
	TObjectPtr<UPaintedTextComponent> ProgressPaint;

	/** Wood behind the tiles */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Frame;

	UPROPERTY(ReplicatedUsing=OnRep_ProgressText)
	FString ProgressText;

private:

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Music;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> MusicAttenuation;

	/** Only filled on the server */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AGlyphTile>> Keys;

	/** Only filled on the server */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AGlyphTile>> Displays;
};
