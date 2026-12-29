// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "BoarTable.generated.h"

class AFourFacingFearPlayerState;
class AInteractiveSpot;

/**
 *  Table of the boar. On one side, the box to pay and leave. On the other one, the coin of
 *  the double or nothing: the player leaves, or a teammate picked before the flip joins them.
 *  The players stand on the -X side.
 */
UCLASS()
class FOURFACINGFEAR_API ABoarTable : public ADenActor
{
	GENERATED_BODY()

public:

	ABoarTable();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	static constexpr float FlipDuration = 2.2f;

	virtual void BeginPlay() override;

	/** Teammates who are not in the den yet (server only) */
	TArray<AFourFacingFearPlayerState*> GetTeammates() const;

	/** Keeps the name and the spots up to date (server only) */
	void Refresh();

	void HandlePay(AInteractiveSpot* Spot, APawn* Player);
	void HandlePickTeammate(AInteractiveSpot* Spot, APawn* Player);
	void HandleFlip(AInteractiveSpot* Spot, APawn* Player);
	void FinishFlip();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastFlip(bool bNewWin);

	UFUNCTION()
	void OnRep_TeammateName();

	void SetSign(const FString& Text, const FColor& Color);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Coin;

	/** Above the coin, facing the players */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UTextRenderComponent> Sign;

	UPROPERTY(ReplicatedUsing=OnRep_TeammateName)
	FString TeammateName;

private:

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> PaySpot;

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> PickSpot;

	UPROPERTY(Transient)
	TObjectPtr<AInteractiveSpot> FlipSpot;

	TWeakObjectPtr<AFourFacingFearPlayerState> Teammate;
	TWeakObjectPtr<APawn> Flipper;
	bool bFlipping = false;
	FTimerHandle RefreshTimerHandle;
	FTimerHandle FlipTimerHandle;

	/** Animation, on every machine */
	float FlipTime = 100.0f;
	bool bWin = false;
	bool bResultShown = true;
};
