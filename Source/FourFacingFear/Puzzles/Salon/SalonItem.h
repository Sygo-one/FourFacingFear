// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "SalonItem.generated.h"

class AFourFacingFearCharacter;
class ASalonPuzzle;
class UAudioComponent;
class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;

UENUM()
enum class ESalonItem : uint8
{
	/** Burns the hands: must be thrown to someone else */
	Sausage,

	/** Escapes from the hands each time the chainsaw stops */
	Mouse,

	/** Rings when it stands still */
	Clock,

	/** Leaks: must be filled again in the puddles */
	Fish,
	Count UMETA(Hidden)
};

/**
 *  Thing to bring to the cat flap. Each one has its own reason to make the players move at the wrong time.
 *  The server moves it, and every machine follows.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API ASalonItem : public AActor, public IInteractable
{
	GENERATED_BODY()

public:

	ASalonItem();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FString GetPrompt() const override;
	virtual FVector GetMarkerOffset() const override { return FVector(0.0, 0.0, 25.0); }

	/** The location is in the space of the living room (server only) */
	static ASalonItem* SpawnIn(ASalonPuzzle* Salon, ESalonItem NewKind, const FVector& LocalHome);

	/** What a player has in their hands, or null */
	static ASalonItem* GetHeldBy(const AFourFacingFearCharacter* Player);

	/** Throws it where the player looks, or puts it down in front of them (server only) */
	void Release(bool bThrow);

	/** Back to where it was at the start (server only) */
	void ReturnHome(const TCHAR* Reason);

	/** At its place on the doormat, for good (server only) */
	void Deliver(const FVector& WorldLocation);

	ESalonItem GetKind() const { return Kind; }
	bool IsDelivered() const { return bDelivered; }
	const AFourFacingFearCharacter* GetHolder() const { return Holder; }

	/** Heat, time before it rings, or water, from 0 to 1 */
	float GetMeter() const { return Meter; }
	bool IsRinging() const { return bRinging; }

	/** For the screen */
	static const TCHAR* GetKindName(ESalonItem OfKind);
	const TCHAR* GetHint() const;

protected:

	virtual void BeginPlay() override;

	/** Everything below, up to the next comment, is for the server */
	bool Take(AFourFacingFearCharacter* Player);
	void UpdateHeld(float DeltaSeconds);
	void Fly(float DeltaSeconds);
	void Run(float DeltaSeconds);
	void UpdateSausage(float DeltaSeconds);
	void UpdateMouse(float DeltaSeconds);
	void UpdateClock(float DeltaSeconds);
	void UpdateFish(float DeltaSeconds);

	/** Moves without going through the furniture. True if something was in the way */
	bool Slide(const FVector& Move, FHitResult& OutHit);
	bool FindFloor(const FVector& Location, FVector& OutFloor) const;

	/** In front of a player, a bit lower than their eyes */
	static FTransform GetHandTransform(const AFourFacingFearCharacter& Player);

	/** Everything below is for every machine */
	UFUNCTION()
	void OnRep_Kind();

	void UpdateLook(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> Look;

	/** The thing itself, then its moving parts */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Meshes;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UAudioComponent> Voice;

	UPROPERTY(ReplicatedUsing=OnRep_Kind)
	ESalonItem Kind = ESalonItem::Count;

	UPROPERTY(Replicated)
	TObjectPtr<AFourFacingFearCharacter> Holder;

	UPROPERTY(Replicated)
	FVector_NetQuantize10 NetLocation;

	UPROPERTY(Replicated)
	float NetYaw = 0.0f;

	UPROPERTY(Replicated)
	float Meter = 0.0f;

	UPROPERTY(Replicated)
	bool bRinging = false;

	/** The toy mouse is on its own wheels */
	UPROPERTY(Replicated)
	bool bRunning = false;

	UPROPERTY(Replicated)
	bool bDelivered = false;

private:

	/** Server only */
	UPROPERTY(Transient)
	TObjectPtr<ASalonPuzzle> Room;

	TWeakObjectPtr<AFourFacingFearCharacter> LastHolder;
	FVector Home = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	FVector LastHandLocation = FVector::ZeroVector;
	float LastHandYaw = 0.0f;
	bool bAwake = false;
	bool bFlying = false;
	float TimeSinceRelease = 100.0f;
	float FloorTime = 0.0f;
	float RingTime = 0.0f;
	float SeenTime = 0.0f;
	float Heading = 0.0f;
	float OrbitAngle = 0.0f;
	float OrbitSide = 1.0f;
	float TimeToTurn = 0.0f;

	/** On each machine */
	float ShownMeter = 0.0f;
	float SpinAngle = 0.0f;
};
