// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CaptivityComponent.generated.h"

class AFourFacingFearCharacter;
class AFourFacingFearPlayerState;
class AInteractiveSpot;
class ARescueHatch;
enum class EPlayerPlace : uint8;

/**
 *  Decides who is taken by the monster, who is released and who goes to save the others.
 *  Lives in the game mode, so it only exists on the server.
 */
UCLASS()
class FOURFACINGFEAR_API UCaptivityComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UCaptivityComponent();

	static UCaptivityComponent* Get(const UWorld* World);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Next player for the monster, or null if the house is empty. Avoids the previous one */
	AFourFacingFearCharacter* PickVictim();

	/** Sends a player to the den */
	void TakePlayer(AFourFacingFearCharacter* Character, const FString& Message);

	/** Sends a player of the den back to the house */
	void ReleasePlayer(AFourFacingFearCharacter* Character, const FString& Message);

	/** Sends every player of the house to the attic of the den */
	void StartRescue();

	/** The first part of the house is over: everybody goes down to the cellar together */
	void GoToCellar();

	/** Moves a player of the house to the map room of the cellar */
	void JoinCellar(AFourFacingFearCharacter* Character, const FString& Message);

	/** The cellar is over: everybody goes to the photo studio together, or joins the others there */
	void GoToStudio();
	void JoinStudio(AFourFacingFearCharacter* Character, const FString& Message);

	/** For someone who joins the game while it is running: goes to the puzzle where the others are */
	void JoinOthers(AFourFacingFearCharacter* Character);

	/** The pictures are done: everybody goes to the living room of Momo. False if there is none */
	bool GoToSalon();

	/** Solves the current puzzle and moves the players to the next part. Only for the tests */
	void SkipPuzzle();

	/** The rescuers have dropped a piano on the boar: everybody can leave until he wakes up */
	void HandleBoarStunned();

	/** Sends home someone who climbs the rope, after a delay in seconds */
	void LeaveWithRope(AFourFacingFearCharacter* Character, float Delay);

	bool IsAnyoneHeld() const;

	/** Characters of the players who are in a place */
	TArray<AFourFacingFearCharacter*> GetPlayers(EPlayerPlace Place) const;

protected:

	/** Fades to black, moves the player, then shows the message */
	void MovePlayer(AFourFacingFearCharacter* Character, const FTransform& Destination, EPlayerPlace NewPlace, const FString& Message, const FLinearColor& Color);

	/** Where a player will come back. Always the map room for those who were in the cellar */
	FTransform GetHome(const AFourFacingFearCharacter* Character) const;

	/** Everybody goes back to where they were in the house */
	void SendEveryoneHome();
	void SendHome(AFourFacingFearCharacter* Character, const FString& Message);

	/** True if the players who are left cannot go on without the others */
	bool IsHouseStuck(const TArray<AFourFacingFearCharacter*>& Players) const;

	/** Trapdoor of the puzzle where a player is. Always the same one, far from the dangers */
	FTransform GetHatchPlace(const AFourFacingFearCharacter* Character) const;

	void UpdateHatches(float DeltaTime);
	void HandleHatchUsed(AInteractiveSpot* Spot, APawn* Player);

	/** Time between the moment the players are stuck and the hatch */
	UPROPERTY(EditDefaultsOnly, Category="Captivity", meta=(Units="s"))
	float HatchDelay = 8.0f;

private:

	/** Where each player was in the house */
	TMap<TWeakObjectPtr<AFourFacingFearPlayerState>, FTransform> HomeTransforms;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ARescueHatch>> Hatches;

	TWeakObjectPtr<AFourFacingFearCharacter> LastVictim;
	float StuckDuration = 0.0f;

	/** True from the crash of the piano until everybody is home */
	bool bEscaping = false;
	FTimerHandle EscapeTimerHandle;
};
