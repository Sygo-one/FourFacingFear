// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "DenActor.h"
#include "Boar.generated.h"

UENUM()
enum class EBoarEmote : uint8
{
	None,
	Grunt,
	Laugh,
	Angry
};

/**
 *  Owner of the den. Stands behind his table, watches the players and comments on their luck.
 *  The pivot is at his feet and he faces the X axis.
 */
UCLASS()
class FOURFACINGFEAR_API ABoar : public ADenActor
{
	GENERATED_BODY()

public:

	ABoar();

	virtual void Tick(float DeltaSeconds) override;

	/** Plays an emote, and shows what he says to the players of the den (server only) */
	void React(EBoarEmote NewEmote, const FString& Line);

	/** Plays one of his sounds with his low voice */
	void PlayVoice(const TCHAR* SoundName, float Volume = 1.0f) const;

	/** Sits down and leans over the table, with the right elbow on it. Must be called at every frame, on every machine */
	void SetWrestling(bool bNewWrestling, const FVector& NewElbowLocation, const FRotator& NewHeadPose);

	/** Holds a mug in the right hand, up to his mouth when Raise is 1. Must be called at every frame, on every machine */
	void SetDrinking(bool bNewDrinking, float Raise);

	/** What he hears above him, his broom, and the piano on his head. Must be called at every frame, on every machine */
	void SetAttic(float NewListening, bool bNewBroom, const FVector& NewBroomLocation, bool bNewStunned);
	bool IsStunned() const { return bStunned; }

	/** Middle of the hand that holds the mug, in world space */
	FVector GetMugHand(float Raise) const;

	/** True once the mug can be shown in his hand */
	bool IsHoldingMug() const { return DrinkingWeight > 0.98f && !bStunned; }

	/** True once he is in place, and the hands can be shown */
	bool IsReadyToWrestle() const { return WrestlingWeight > 0.98f && !bStunned; }

protected:

	UFUNCTION(NetMulticast, Reliable)
	void MulticastReact(EBoarEmote NewEmote, const FString& Line);

	/** Turns the head towards the closest player */
	FRotator GetLookRotation() const;

	/** Side is -1 for the left arm, 1 for the right one */
	void AddArm(int32 Side);

	/** Moves an arm so that the hand goes to a place, in world space. The elbow goes in a direction relative to the boar */
	void PlaceHand(int32 Arm, const FVector& HandLocation, const FVector& ElbowDirection, float Weight);

	/** The upper body is attached to it. Pivots around the hips */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> Torso;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Same body without the legs, used with the bent ones when he sits */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> SeatedBody;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> SeatedLegs;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Chair;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Head;

	/** Left then right */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<USceneComponent>> Shoulders;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<USceneComponent>> Elbows;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> UpperArms;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Forearms;

	/** They turn around his head when he is knocked out */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Stars;

private:

	EBoarEmote Emote = EBoarEmote::None;
	float EmoteTime = 0.0f;

	/** Time since the last sound of an emote */
	float VoiceAge = 100.0f;
	FRotator LookRotation = FRotator::ZeroRotator;

	/** From 0, standing, to 1, sitting and leaning over the table */
	float WrestlingWeight = 0.0f;
	bool bWrestling = false;
	FVector ElbowLocation = FVector::ZeroVector;
	FRotator WrestlingHeadPose = FRotator::ZeroRotator;

	/** From 0, arms down, to 1, a mug in the hand */
	float DrinkingWeight = 0.0f;
	bool bDrinking = false;
	float MugRaise = 0.0f;

	/** From 0 to 1, for his eyes on the ceiling, his arm with the broom, then his long nap */
	float Listening = 0.0f;
	float BroomWeight = 0.0f;
	float StunWeight = 0.0f;
	bool bBroom = false;
	bool bStunned = false;
	FVector BroomLocation = FVector::ZeroVector;
};
