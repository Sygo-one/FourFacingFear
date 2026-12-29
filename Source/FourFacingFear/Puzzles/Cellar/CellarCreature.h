// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "CellarCreature.generated.h"

class ACellarPuzzle;
class AFourFacingFearCharacter;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 *  Wanders in the cellar and takes the explorers it catches to the boar. Slower than a running player.
 *  It is attracted by the levers, and chases the players who come too close.
 *  The server moves it from room to room, and every machine animates it.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API ACellarCreature : public AActor
{
	GENERATED_BODY()

public:

	ACellarCreature();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Must be called before it starts (server only) */
	void SetCellar(ACellarPuzzle* NewCellar);

	/** Goes and looks at what happened in a room (server only) */
	void HearNoise(const FIntPoint& Cell);

protected:

	virtual void BeginPlay() override;

	/** Everything below is for the server. The locations are in the space of the cellar */
	void UpdateBrain(float DeltaSeconds);

	/** Picks the player to chase, or none */
	void UpdateTarget(float DeltaSeconds, const FIntPoint& Cell, const TArray<int32>& Distances, const TArray<AFourFacingFearCharacter*>& Explorers);
	void PickGoal(const TArray<AFourFacingFearCharacter*>& Explorers);
	void MoveTowards(const FVector& Destination, float Speed, float DeltaSeconds);

	/** Next point on the way to a room */
	FVector GetWaypoint(const FIntPoint& Cell, const FIntPoint& Destination) const;
	bool TryCatch(const FIntPoint& Cell, const TArray<AFourFacingFearCharacter*>& Explorers);

	/** Hides for a while, then comes back far from the players */
	void Rest(float Duration);
	void ComeBack();

	FVector GetLocalLocation(const AActor* Actor) const;
	bool FindCellOf(const AActor* Actor, FIntPoint& OutCell) const;

	/** Everything below is for every machine */
	void UpdatePose(float DeltaSeconds);
	void UpdateSounds(float DeltaSeconds, double Movement);

	UFUNCTION()
	void OnRep_Chasing();

	UStaticMeshComponent* AddPart(FName PartName, USceneComponent* Parent, const FVector& Location);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> FigureRoot;

	/** Leans forward during a chase */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> Figure;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> Neck;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> LeftArm;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> RightArm;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPointLightComponent> FaceLight;

	/** In world space. The other machines follow it smoothly */
	UPROPERTY(Replicated)
	FVector_NetQuantize NetLocation;

	UPROPERTY(Replicated)
	float NetYaw = 0.0f;

	UPROPERTY(ReplicatedUsing=OnRep_Chasing)
	bool bChasing = false;

private:

	/** Server only */
	UPROPERTY(Transient)
	TObjectPtr<ACellarPuzzle> Cellar;

	TWeakObjectPtr<AFourFacingFearCharacter> Target;
	FVector LocalLocation = FVector::ZeroVector;
	FIntPoint Goal = FIntPoint::ZeroValue;
	float RestTime = 0.0f;
	float PauseTime = 0.0f;
	float LostTime = 0.0f;

	/** Every machine */
	float ChaseWeight = 0.0f;
	double WalkedDistance = 0.0;
	float TimeToNextGrowl = 6.0f;
	float TimeToNextJerk = 0.0f;
	FRotator HeadJerk = FRotator::ZeroRotator;
	float ArmJerk = 0.0f;
};
