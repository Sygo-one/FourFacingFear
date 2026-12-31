// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Puzzles/PuzzleBase.h"
#include "SalonItem.h"
#include "SalonPuzzle.generated.h"

class AFourFacingFearCharacter;
class UAudioComponent;
class UMomoFigure;
struct FMomoMood;
class UPointLightComponent;
class UStaticMeshComponent;
class UStudioFigure;

UENUM()
enum class ESalonPhase : uint8
{
	/** Nobody is here yet */
	Closed,

	/** The chainsaw runs: everybody can move */
	Engine,

	/** It is about to stop. Or not */
	Cough,

	/** Momo watches. Nobody moves */
	Silence,

	/** Everything has been brought: the flap is open */
	Escape
};

/**
 *  Living room of Momo, who is as tall as a house: the players have the size of a mouse. They bring four things to
 *  the cat flap, and stop moving each time his chainsaw stops. He only sees what moves, and not behind the furniture.
 *  Each thing has its own way to make the players move at the wrong time.
 *
 *  The pivot is on the floor, in the middle of the room. The cat flap is on the -X side.
 */
UCLASS()
class FOURFACINGFEAR_API ASalonPuzzle : public APuzzleBase
{
	GENERATED_BODY()

public:

	ASalonPuzzle();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static constexpr int32 NumItems = static_cast<int32>(ESalonItem::Count);

	/** Brings one of the things that are missing */
	virtual void Skip() override;

	/** The players are on their way (server only) */
	void Open();
	bool IsOpen() const { return Phase != ESalonPhase::Closed; }

	FTransform GetArrival(int32 Index) const;
	bool Contains(const FVector& Location) const;

	/** Where the trapdoor to the captives opens: next to the doormat. Momo does not look there */
	FTransform GetHatchPlace() const;

	/** Dims the lamps, from 0 (off) to 1. Local to this machine */
	void SetLampMultiplier(float Multiplier) { LampMultiplier = Multiplier; }

	ESalonPhase GetPhase() const { return Phase; }
	bool IsPlaying() const { return Phase == ESalonPhase::Engine || Phase == ESalonPhase::Cough || Phase == ESalonPhase::Silence; }
	bool IsSilent() const { return Phase == ESalonPhase::Silence; }

	/** Seconds since the phase has changed, on this machine */
	float GetPhaseAge() const { return PhaseAge; }

	int32 GetNumDelivered() const;
	bool IsDelivered(ESalonItem Kind) const { return (Delivered & (1 << static_cast<int32>(Kind))) != 0; }

	/** The only thing that the doormat accepts now */
	ESalonItem GetWanted() const { return Wanted; }

	/** Who Momo is looking at, and how sure he is, from 0 to 1 */
	const AFourFacingFearCharacter* GetSuspect() const { return Suspect; }
	float GetSuspicion() const { return Suspicion; }

	/** Who Momo is catching right now, or null */
	const AFourFacingFearCharacter* GetVictim() const { return Victim; }

	/** Everything below is for the server, and for the things to bring */
	TArray<AFourFacingFearCharacter*> GetActivePlayers() const;

	/** True if nothing hides this place from Momo */
	bool IsSeen(const FVector& WorldLocation) const;

	/** Momo comes for whoever is the closest */
	void HearNoise(const FVector& WorldLocation);

	/** Keeps the thing if it is on the doormat, and if it is the right one */
	void TryDeliver(ASalonItem* Item);

	void TellEveryone(const FString& Text, const FLinearColor& Color) const;
	void Tell(const AFourFacingFearCharacter* Player, const FString& Text) const;

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSound(const FString& SoundName, FVector_NetQuantize Location);

protected:

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnRep_Phase();

	/** Server only */
	void SetPhase(ESalonPhase NewPhase, float Duration);
	void UpdatePhase(float DeltaSeconds);
	void UpdateWatch(float DeltaSeconds);
	void Grab(AFourFacingFearCharacter* Player);

	/** Finds where Momo can bend over a player, face to face, without any furniture in between */
	void PlanGrab(const AFourFacingFearCharacter& Player);
	void UpdateGrab(float DeltaSeconds);
	void MoveMomo(int32 NewPost);

	/** Often towards a player */
	int32 PickPost() const;

	/** Whoever is under his feet while he walks */
	void UpdateFeet();
	float GetEngineTime() const;
	void UpdateVacuum(float DeltaSeconds);
	void UpdateEnd(float DeltaSeconds);
	void AcceptItem(ASalonItem* Item);
	void PickWanted();

	/** Heard everywhere in the room */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastMomoSound(const FString& SoundName);

	/** At the bottom of the screen of the players who are here */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastHint(const FString& Text);

	/** Same time on every machine */
	double GetSharedTime() const;

	/** Where Momo is. Returns true while he walks */
	bool GetMomoPlace(FVector& OutLocation, FVector& OutDirection, double& OutWalked) const;

	/** Where the vacuum cleaner is, in the space of the room */
	void GetVacuumPlace(FVector& OutLocation, FVector& OutDirection) const;

	/** Every machine */
	void Build();
	UStaticMeshComponent* AddMesh(const FString& MeshName, const FVector& Location, double Yaw, double Scale, bool bSolid);
	UPointLightComponent* AddLight(const FVector& Location, const FLinearColor& Color, float Radius);
	UAudioComponent* AddLoop(const TCHAR* SoundName, USceneComponent* Parent, float FullDistance, float Falloff);
	bool IsLocalPlayerHere() const;
	void UpdateMomo(float DeltaSeconds);

	/** Momo leaves his path to jump on someone, then walks back to it */
	void UpdateRush(float DeltaSeconds, FVector& InOutLocation, FVector& InOutDirection, FMomoMood& InOutMood);
	void UpdateSounds(float DeltaSeconds);
	void UpdateLights(float DeltaSeconds);
	void UpdateStatues(float DeltaSeconds);
	void HideStatues();

	UPROPERTY(ReplicatedUsing=OnRep_Phase)
	ESalonPhase Phase = ESalonPhase::Closed;

	/** One bit for each thing */
	UPROPERTY(Replicated)
	int32 Delivered = 0;

	UPROPERTY(Replicated)
	ESalonItem Wanted = ESalonItem::Count;

	UPROPERTY(Replicated)
	TObjectPtr<AFourFacingFearCharacter> Suspect;

	UPROPERTY(Replicated)
	float Suspicion = 0.0f;

	UPROPERTY(Replicated)
	TObjectPtr<AFourFacingFearCharacter> Victim;

	/** Where he puts his feet to catch them, in the room, and how much he bends */
	UPROPERTY(Replicated)
	FVector GrabPlace = FVector::ZeroVector;

	UPROPERTY(Replicated)
	float GrabLean = 0.0f;

	/** Momo walks from the first one to the second one */
	UPROPERTY(Replicated)
	int32 OldPost = 0;

	UPROPERTY(Replicated)
	int32 Post = 0;

	UPROPERTY(Replicated)
	double WalkStart = -1000.0;

	/** Negative while it is not there */
	UPROPERTY(Replicated)
	double VacuumStart = -1.0;

private:

	/** Server only */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ASalonItem>> Items;

	TMap<TWeakObjectPtr<AFourFacingFearCharacter>, float> Suspicions;

	/** Just out of the vacuum cleaner: Momo does not count it */
	TMap<TWeakObjectPtr<AFourFacingFearCharacter>, float> Excuses;

	TWeakObjectPtr<AFourFacingFearCharacter> Swallowed;
	float SwallowTime = 0.0f;
	float VacuumRest = 0.0f;
	float PhaseTime = 0.0f;
	float EndTime = 0.0f;
	int32 NumSilences = 0;
	int32 LastPost = -1;
	float RefusalTime = 0.0f;
	bool bFakeCough = false;

	/** Since the beginning of the catch, then before the next one */
	float GrabTime = 0.0f;
	float GrabRest = 0.0f;
	bool bGrabs = false;
	bool bTaken = false;
	bool bAlertGiven = false;

	/** Every machine */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Parts;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Flap;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Vacuum;

	UPROPERTY(Transient)
	TObjectPtr<UMomoFigure> Momo;

	/** Chandelier, fireplace, way out, then the long climb */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> Lights;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> EngineLoop;

	/** Last noise of the engine: cut as soon as the next one starts */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Cue;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> VacuumLoop;

	/** Funny pose of each player who stays still, for the others */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStudioFigure>> Statues;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AFourFacingFearCharacter>> Models;

	float PhaseAge = 0.0f;
	float LampMultiplier = 1.0f;
	float FlapAngle = 0.0f;

	/** How dangerous it is to move, from 0 to 1: the room gets red */
	float Alarm = 0.0f;

	/** The catch, as shown on this machine */
	bool bRushing = false;
	float RushAge = 0.0f;
	float ReturnDuration = 0.0f;
	FVector RushFrom = FVector::ZeroVector;

	/** The engine is never regular */
	float Throttle = 1.0f;
	float ThrottleGoal = 1.0f;
	float ThrottleTime = 0.0f;
	int32 NumSteps = 0;
	int32 PoseSeed = 0;
};
