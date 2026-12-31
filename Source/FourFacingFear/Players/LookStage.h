// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Players/PlayerLook.h"
#include "LookStage.generated.h"

class APlayerController;
class APlayerState;
class UCameraComponent;
class UPaintedTextComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class UStudioFigure;

/** Somebody on the stage */
USTRUCT()
struct FLookActor
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UStudioFigure> Figure;

	/** Name above the head */
	UPROPERTY(Transient)
	TObjectPtr<UPaintedTextComponent> Name;

	/** Null in the main menu */
	TWeakObjectPtr<const APlayerState> Player;

	FPlayerLook Look;
	FString ShownName;
	double Side = 0.0;

	/** They fall from above when they arrive */
	double Height = 0.0;
	double FallSpeed = 0.0;

	/** They strike a pose each time they change */
	float PoseTime = 0.0f;
	int32 Pose = 0;
};

/**
 *  Small theater of the main menu and of the lobby, where the players see what they look like.
 *  Each machine has its own, far under the house.
 */
UCLASS()
class FOURFACINGFEAR_API ALookStage : public AActor
{
	GENERATED_BODY()

public:

	ALookStage();

	/** Builds the stage, and makes the player look at it */
	static ALookStage* Open(APlayerController& NewViewer);

	/** Gives their eyes back to the player */
	void Close();

	virtual void Tick(float DeltaSeconds) override;

protected:

	virtual void BeginPlay() override;

private:

	USpotLightComponent* AddLight(FName LightName, const FVector& Location, const FVector& Target, const FLinearColor& Color, float Intensity);

	/** The players of the game, or only the one of this machine in the main menu */
	void UpdatePerformers(float DeltaSeconds);
	void UpdateActor(FLookActor& Actor, int32 Index, const FPlayerLook& Look, const FString& PlayerName, float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Theater;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(Transient)
	TArray<FLookActor> Performers;

	UPROPERTY(Transient)
	TObjectPtr<APlayerController> Viewer;
};
