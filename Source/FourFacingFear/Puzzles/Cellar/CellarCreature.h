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

/** What the creature does instead of its job */
UENUM()
enum class ECreatureAct : uint8
{
	None,

	/** Someone plays music */
	Dance,

	/** Fell on its face. Happens during the chases, nobody knows when */
	Trip,

	/** Knocks on a closed gate, politely at first, until it falls */
	Break
};

/**
 *  Wanders in the cellar and takes the explorers it catches to the boar. Slower than a running player.
 *  It is attracted by the noise, and chases the players who come too close. It also wears a party hat,
 *  squeaky shoes, trips over nothing and dances when it hears music.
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

	/** What the objects of the cellar do to it. False if it is not there (server only) */
	bool Dance(float Duration);
	bool Trip(float Duration);

	/** Forgets the players and goes to a room. Only sees the ones who are on its way */
	bool Distract(const FIntPoint& Cell);

	/** Stands still, whatever it was doing (server only) */
	void Freeze(float Duration) { FreezeTime = Duration; }

	/** Runs as far as it can */
	bool Flee(float Duration);

	/** True if it chases this player from close enough to see them hide (server only) */
	bool IsWatching(const AFourFacingFearCharacter* Player) const;

	/** Room where it is. False if it is not there (server only) */
	bool GetCell(FIntPoint& OutCell) const;

	/** Gate that it is breaking right now, or -1 */
	int32 GetGateToBreak() const { return Act == ECreatureAct::Break ? GateToBreak : INDEX_NONE; }

protected:

	virtual void BeginPlay() override;

	/** Everything below is for the server. The locations are in the space of the cellar */
	void UpdateBrain(float DeltaSeconds);

	/** Picks the player to chase, or none */
	void UpdateTarget(float DeltaSeconds, const FIntPoint& Cell, const TArray<int32>& Distances, const TArray<AFourFacingFearCharacter*>& Explorers);
	void PickGoal(const TArray<AFourFacingFearCharacter*>& Explorers);
	void MoveTowards(const FVector& Destination, float Speed, float DeltaSeconds);
	void SetAct(ECreatureAct NewAct, float Duration);
	void ForgetTarget();

	/** Goes to another room, and breaks the closed gates if the way around is too long */
	void TravelTo(const FIntPoint& Cell, const FIntPoint& Destination, float Speed, float DeltaSeconds);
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

	UFUNCTION()
	void OnRep_Act();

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

	/** Cone, then pompom */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> HatParts;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPointLightComponent> FaceLight;

	/** In world space. The other machines follow it smoothly */
	UPROPERTY(Replicated)
	FVector_NetQuantize NetLocation;

	UPROPERTY(Replicated)
	float NetYaw = 0.0f;

	UPROPERTY(ReplicatedUsing=OnRep_Chasing)
	bool bChasing = false;

	UPROPERTY(ReplicatedUsing=OnRep_Act)
	ECreatureAct Act = ECreatureAct::None;

	UPROPERTY(Replicated)
	int32 GateToBreak = INDEX_NONE;

private:

	/** Server only */
	UPROPERTY(Transient)
	TObjectPtr<ACellarPuzzle> Cellar;

	TWeakObjectPtr<AFourFacingFearCharacter> Target;
	FVector LocalLocation = FVector::ZeroVector;
	FIntPoint Goal = FIntPoint::ZeroValue;
	float RestTime = 0.0f;
	float FreezeTime = 0.0f;
	float PauseTime = 0.0f;
	float LostTime = 0.0f;
	float ActTime = 0.0f;
	float DistractTime = 0.0f;
	float FleeTime = 0.0f;
	FIntPoint BreakStep = FIntPoint::ZeroValue;
	float TimeToTrip = 0.0f;

	/** Every machine */
	float ChaseWeight = 0.0f;
	float DanceWeight = 0.0f;
	float TripWeight = 0.0f;
	float ActAge = 0.0f;
	int32 NumHits = 0;
	double WalkedDistance = 0.0;
	float TimeToNextGrowl = 6.0f;
	float TimeToNextJerk = 0.0f;
	FRotator HeadJerk = FRotator::ZeroRotator;
	float ArmJerk = 0.0f;
};
