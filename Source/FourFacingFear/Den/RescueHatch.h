// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractiveSpot.h"
#include "RescueHatch.generated.h"

class UAudioComponent;
class UPaintedTextComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 *  Trapdoor to the attic of the den. Opens at a place chosen in advance for each puzzle, where nothing
 *  can hurt the players. The captives wave their arms through it, and their names are written above.
 *  The pivot is on the floor, and the players come from the X axis.
 */
UCLASS(NotPlaceable)
class FOURFACINGFEAR_API ARescueHatch : public AInteractiveSpot
{
	GENERATED_BODY()

public:

	ARescueHatch();

	virtual void Tick(float DeltaSeconds) override;

	/** Names of the players held by the boar */
	static FString GetCaptives(const UWorld* World);

	/** Closest trapdoor, or null */
	static ARescueHatch* FindClosest(const UWorld* World, const FVector& Location);

protected:

	static constexpr int32 NumArms = 3;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> HatchMesh;

	/** One for each captive, with their colors */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Arms;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(Transient)
	TObjectPtr<UPaintedTextComponent> Sign;

	/** What can be heard from the den */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Music;

private:

	void UpdateArms();

	/** Turned towards the player of this machine */
	void UpdateSign();

	float TimeToNextKnock = 1.0f;
};
