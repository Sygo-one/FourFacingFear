// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "Attic.generated.h"

class ABoar;
class AFourFacingFearCharacter;
class AInteractiveSpot;
class UAudioComponent;
class UPointLightComponent;
struct FMinimalViewInfo;

UENUM()
enum class EAtticPhase : uint8
{
	/** Nobody is there */
	Closed,

	/** The rescuers push the piano */
	Push,

	/** The boar has heard them: he hits the ceiling with his broom, and the piano rolls back */
	Knock,

	/** The piano is above him, and the planks give up */
	Crack,

	/** Everything falls on him. Everybody can run away until he wakes up */
	Fallen
};

/**
 *  Attic above the den. The rescuers push a piano until it is above the boar, without too much noise.
 *  Then it goes through the ceiling, and everybody leaves with a rope.
 *  Same pivot as the den: its doorstep. The room is along the X axis.
 */
UCLASS()
class FOURFACINGFEAR_API AAttic : public ADenActor
{
	GENERATED_BODY()

public:

	/** How long the boar stays knocked out, in seconds */
	static constexpr float StunDuration = 30.0f;

	AAttic();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Puts the piano back at the other end (server only) */
	void Open();
	void Close();

	/** Where a rescuer comes in. Every index is a different place */
	FTransform GetArrival(int32 Index) const;

	EAtticPhase GetPhase() const { return Phase; }
	float GetPhaseAge() const { return PhaseAge; }

	/** What the boar hears, from 0 to 1 */
	float GetNoise() const { return ShownNoise; }

	/** True while someone plays below: the boar hears the attic less */
	bool IsCovered() const { return bCovered; }

	/** From the crash to the moment he wakes up */
	bool IsBoarStunned() const;
	float GetTimeLeft() const;

	/** Only thing that can be used while he is knocked out */
	bool IsRope(const AActor* Actor) const;
	FVector GetRopeLocation() const;

	/** Shakes the view of someone who is not too far from a crash or from the broom */
	void ShakeView(FMinimalViewInfo& View) const;

protected:

	static constexpr int32 NumPlanks = 12;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Everything below is for the server */
	void SetPhase(EAtticPhase NewPhase);
	void UpdatePush(float DeltaSeconds);
	int32 CountPushers() const;
	void KnockCeiling();

	/** The piano has landed: the games stop, and the timer starts */
	void HandleCrash();

	/** The rescuers fall in the den after the piano */
	void DropRescuers();
	void SpawnRope();
	void HandleRope(AInteractiveSpot* Spot, APawn* Player);

	/** Everything below is for every machine */
	UFUNCTION()
	void OnRep_Phase();

	void UpdatePiano(float DeltaSeconds);
	void UpdateBroom();
	void UpdatePlanks(float DeltaSeconds);
	void UpdateBoar();
	void UpdateRoll(float DeltaSeconds);
	void PlayAt(const TCHAR* SoundName, const FVector& Location, float Volume = 1.0f) const;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Piano;

	/** Closes the hole above the boar. There is a drawing on it */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> BrokenEdge;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Broom;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Rope;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Planks;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UPointLightComponent>> Lamps;

	UPROPERTY(ReplicatedUsing=OnRep_Phase)
	EAtticPhase Phase = EAtticPhase::Closed;

	/** Place of the piano along the room */
	UPROPERTY(Replicated)
	float PianoX = 0.0f;

	UPROPERTY(Replicated)
	float Noise = 0.0f;

	UPROPERTY(Replicated)
	bool bCovered = false;

	UPROPERTY(Replicated)
	TObjectPtr<AInteractiveSpot> RopeSpot;

private:

	float PhaseAge = 0.0f;
	float ShownNoise = 0.0f;
	float ShownPianoX = 0.0f;
	float Shake = 0.0f;
	float TimeToNextBirds = 0.0f;

	/** Real speed of the piano on this machine, for its sound */
	float LastPianoX = 0.0f;
	float RollSpeed = 0.0f;
	float RollVolume = 0.0f;
	int32 NumKnocks = 0;
	bool bLanded = false;

	TArray<FVector> PlankSpeeds;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> RollAudio;

	/** Server only */
	float KnockStartX = 0.0f;
	float QuietTime = 0.0f;
	float TimeToNextLine = 0.0f;
	bool bCrashed = false;
	bool bRescuersDropped = false;
};
