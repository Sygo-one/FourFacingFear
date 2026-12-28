// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "GlyphTile.generated.h"

class AGlyphTile;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnGlyphTilePressed, AGlyphTile*);

UENUM()
enum class EGlyphTileState : uint8
{
	Normal,
	Correct,
	Wrong
};

/**
 *  A tile showing a glyph, which is a 5 x 5 grid of cells stored as bits.
 *  Its local X axis points towards the player. Spawned by a glyph panel.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API AGlyphTile : public AActor, public IInteractable
{
	GENERATED_BODY()

public:

	static constexpr int32 GridSize = 5;

	/** Width and height of a tile, in cm */
	static constexpr float TileSize = 40.0f;

	AGlyphTile();

	virtual void Tick(float DeltaSeconds) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

	/** Shows a glyph, or a blank tile if it is 0 (server only) */
	void SetGlyph(int32 NewGlyph);
	int32 GetGlyph() const { return Glyph; }

	/** Changes the color of the tile (server only) */
	void SetState(EGlyphTileState NewState);
	EGlyphTileState GetState() const { return State; }

	/** Broadcast on the server when a player presses the tile */
	FOnGlyphTilePressed OnPressed;

protected:

	virtual void BeginPlay() override;

	/** Flash and sound when the tile becomes right or wrong */
	void PlayFeedback();

	/** Updates the cells and the color */
	UFUNCTION()
	void RefreshVisuals();

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Board;

	/** Flashes, then stays dimly lit while the tile is right or wrong */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPointLightComponent> Glow;

	/** Flat color material with a "Base Color" parameter */
	UPROPERTY(EditDefaultsOnly, Category="Glyph")
	TObjectPtr<UMaterialInterface> FlatColorMaterial;

	UPROPERTY(ReplicatedUsing=RefreshVisuals)
	int32 Glyph = 0;

	UPROPERTY(ReplicatedUsing=RefreshVisuals)
	EGlyphTileState State = EGlyphTileState::Normal;

private:

	/** Last state shown on this machine */
	EGlyphTileState ShownState = EGlyphTileState::Normal;
	float GlowIntensity = 0.0f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Cells;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BoardMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CellMaterial;
};
