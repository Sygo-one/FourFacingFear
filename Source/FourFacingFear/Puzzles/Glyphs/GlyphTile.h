// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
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

/** Silly behavior of the tiles during a round */
UENUM()
enum class EGlyphTwist : uint8
{
	None,

	/** The keys swap places each time the music stops */
	Chairs,

	/** The tiles sway */
	Drunk,
	UpsideDown,

	/** The tiles turn away and only peek from time to time */
	Shy,
	Count UMETA(Hidden)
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
	virtual bool IsUsable() const override { return bIsKey && Glyph != 0 && State == EGlyphTileState::Normal; }
	virtual bool HasMarker() const override { return false; }
	virtual FVector GetMarkerOffset() const override { return FVector(0.0, 0.0, -TileSize * 0.5); }

	/** The other tiles are only there to be read (server only) */
	void SetIsKey() { bIsKey = true; }

	/** Shows a glyph, or a blank tile if it is 0 (server only) */
	void SetGlyph(int32 NewGlyph);
	int32 GetGlyph() const { return Glyph; }

	/** Changes the color of the tile (server only) */
	void SetState(EGlyphTileState NewState);
	EGlyphTileState GetState() const { return State; }

	/** Changes how the tile behaves (server only) */
	void SetTwist(EGlyphTwist NewTwist);

	/** Where the tile lives. It slides there when it changes (server only) */
	void SetHome(const FVector& NewHome);
	FVector GetHome() const { return Home; }

	/** Broadcast on the server when a player presses the tile */
	FOnGlyphTilePressed OnPressed;

protected:

	virtual void BeginPlay() override;

	void UpdateGlow(float DeltaSeconds);

	/** Moves the tile, on every machine. Always on the wall, or close to it */
	void UpdateMotion(float DeltaSeconds);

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

	UPROPERTY(Replicated)
	bool bIsKey = false;

	UPROPERTY(Replicated)
	EGlyphTwist Twist = EGlyphTwist::None;

	/** In world space */
	UPROPERTY(Replicated)
	FVector_NetQuantize10 Home;

	UPROPERTY(Replicated)
	float HomeYaw = 0.0f;

private:

	/** Motion, on this machine */
	FQuat BaseRotation = FQuat::Identity;
	FVector ShownHome = FVector::ZeroVector;
	float ShownRoll = 0.0f;
	float ShownYaw = 0.0f;
	float MotionTime = 0.0f;
	bool bPeeking = true;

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
