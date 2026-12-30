// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "SpyScreen.generated.h"

class AApparition;
class AFourFacingFearCharacter;
class AInteractiveSpot;
struct FMinimalViewInfo;

/**
 *  Old television of the den. It shows the teammates who are still outside, one at a time, from behind.
 *  The one on the screen can be played at double or nothing: the player leaves, or the teammate joins them
 *  and the monster jumps out of the screen.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API ASpyScreen : public ADenActor
{
	GENERATED_BODY()

public:

	ASpyScreen();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Screen that a character is watching right now, or null */
	static ASpyScreen* GetUsedBy(const AFourFacingFearCharacter* Player);

	bool IsWatchedBy(const AFourFacingFearCharacter* Player) const;

	/** Server only */
	void StopWatching(AFourFacingFearCharacter* Player);
	void Gamble(AFourFacingFearCharacter* Player, AFourFacingFearCharacter* Target);

	/** Teammate on the screen of this machine. Picks one if needed, null when there is nobody left */
	AFourFacingFearCharacter* GetLocalTarget() const;
	void ShowNextTarget();
	int32 GetNumTargets() const { return GetTeammates().Num(); }

	/** View of the player of this machine */
	void GetView(float DeltaSeconds, FMinimalViewInfo& OutView);

	/** Time since the start of the double or nothing seen on this machine, or negative. The result comes at the end */
	float GetGambleAge() const { return GambleAge; }
	bool IsGambleOver() const { return GambleAge >= GambleDuration; }
	bool IsGambleWon() const { return bGambleWon; }

	/** True while the result can still change, for the text that hesitates between the two */
	bool IsHesitatingOnWin() const;

	static constexpr float GambleDuration = 2.3f;

protected:

	/** Time to enjoy the result, or to see the monster, before someone moves */
	static constexpr float ResultDuration = 1.2f;

	virtual void BeginPlay() override;

	void HandleWatch(AInteractiveSpot* Spot, APawn* Player);
	void FinishGamble();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastGamble(AFourFacingFearCharacter* Player, AFourFacingFearCharacter* Target, bool bWin);

	/** The players who are not in the den, on any machine */
	TArray<AFourFacingFearCharacter*> GetTeammates() const;

	/** The monster jumps at the player of this machine */
	void ShowScreamer();

	UPROPERTY(Replicated)
	TArray<TObjectPtr<AFourFacingFearCharacter>> Viewers;

private:

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> WatchSpot;

	UPROPERTY(Transient)
	TObjectPtr<AApparition> Screamer;

	/** Server only */
	TWeakObjectPtr<AFourFacingFearCharacter> Gambler;
	TWeakObjectPtr<AFourFacingFearCharacter> GambleTarget;
	bool bGambling = false;
	bool bServerWin = false;
	FTimerHandle GambleTimerHandle;

	/** Player of this machine */
	mutable TWeakObjectPtr<AFourFacingFearCharacter> LocalTarget;
	TWeakObjectPtr<AFourFacingFearCharacter> ShownTarget;
	FVector ShownFocus = FVector::ZeroVector;
	FRotator ShownRotation = FRotator::ZeroRotator;
	double ShownDistance = 0.0;
	double LastViewTime = -1.0;
	float GambleAge = -1.0f;
	bool bGambleWon = false;
	bool bScreamerPending = false;
	float ScreamerAge = 0.0f;
};
