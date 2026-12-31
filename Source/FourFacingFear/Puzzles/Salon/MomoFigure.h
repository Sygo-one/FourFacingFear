// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "MomoFigure.generated.h"

class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/** What Momo does right now, on this machine */
struct FMomoMood
{
	/** The chainsaw shakes everything */
	bool bEngine = true;

	/** His eyes shine, and follow a place in the world */
	bool bWatching = false;
	FVector LookAt = FVector::ZeroVector;

	/** From 0 to 1: he has seen something */
	float Alert = 0.0f;

	/** Distance walked, in cm */
	double Walked = 0.0;
	bool bWalking = false;

	/** From 0 to 1: he bends over someone, down to this angle */
	float Attack = 0.0f;
	float Lean = 0.0f;
};

/**
 *  Fat cat with a chainsaw, as tall as a house next to the players. Only made of meshes, on each machine.
 *  The pivot is between his feet and he faces the X axis.
 */
UCLASS()
class FOURFACINGFEAR_API UMomoFigure : public USceneComponent
{
	GENERATED_BODY()

public:

	static constexpr double Size = 8.0;

	/** Height of his eyes, and how far in front of his feet they are */
	static constexpr double EyeHeight = 159.0 * Size;
	static constexpr double EyeForward = 24.0 * Size;

	/** Middle of his head when he stands, from his feet */
	static constexpr double HeadForward = 8.0 * Size;
	static constexpr double HeadHeight = 157.0 * Size;

	/** Distance between two steps */
	static constexpr double StepLength = 420.0;

	static UMomoFigure* Create(USceneComponent* Parent);

	void Animate(float DeltaSeconds, const FMomoMood& Mood);

	/** In the world, wherever he bends */
	FVector GetHeadLocation() const;

private:

	UStaticMeshComponent* AddPart(USceneComponent* Parent, const TCHAR* Path, const FVector& Location);

	/** Everything else is on it, so that the head and the arms follow when he waddles */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Hips;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Body;

	/** Left then right. They turn around the hips */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Legs;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Neck;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Arms;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Chainsaw;

	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> EyeLight;

	/** From below, when his face is in front of someone */
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> FaceLight;

	float ShownAlert = 0.0f;
	float ShownWatch = 0.0f;

	/** From 0, standing, to 1, walking */
	float ShownWalk = 0.0f;
};
