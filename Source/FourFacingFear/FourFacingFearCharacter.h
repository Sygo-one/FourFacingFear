// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "Interaction/Interactable.h"
#include "FourFacingFearCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UFootstepComponent;
class UInputAction;
class AInteractiveSpot;
class USpotLightComponent;
class UStudioFigure;
class UProximityVoiceComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/** Movement that the player does not control: a fall through a ceiling, or a rope. Nothing stops it */
USTRUCT()
struct FStunt
{
	GENERATED_BODY()

	UPROPERTY()
	FVector Start = FVector::ZeroVector;

	/** The curve goes towards these two points without reaching them */
	UPROPERTY()
	FVector StartPull = FVector::ZeroVector;

	UPROPERTY()
	FVector EndPull = FVector::ZeroVector;

	UPROPERTY()
	FVector End = FVector::ZeroVector;

	/** In seconds. 0 when there is no stunt */
	UPROPERTY()
	float Duration = 0.0f;

	/** Faster and faster, with a hard landing */
	UPROPERTY()
	bool bFalling = false;

	FVector GetLocation(float Age) const;
};

/**
 *  A basic first person character
 */
UCLASS(abstract)
class AFourFacingFearCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Pawn mesh: first person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

	/** Makes the player's voice come out of the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UProximityVoiceComponent> ProximityVoice;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UFootstepComponent> Footsteps;

	/** Follows the player's view */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpotLightComponent> Flashlight;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* MouseLookAction;

	/** Interact Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	TObjectPtr<UInputAction> InteractAction;

	/** Maximum distance at which the player can interact, in cm */
	UPROPERTY(EditAnywhere, Category ="Interaction", meta = (ClampMin = "0"))
	float InteractDistance = 250.0f;

	/** Brightness of the flashlight, in candelas */
	UPROPERTY(EditAnywhere, Category ="Flashlight", meta = (ClampMin = "0"))
	float FlashlightIntensity = 20.0f;

	UPROPERTY(ReplicatedUsing=OnRep_FlashlightOn)
	bool bFlashlightOn = true;

	UPROPERTY(ReplicatedUsing=OnRep_Hiding)
	bool bHiding = false;

	/** Where the player is while they hide, then where they come out. Zero if they stay where they are */
	UPROPERTY(Replicated)
	FVector HidingPlace = FVector::ZeroVector;

	UPROPERTY(Replicated)
	FVector HidingExit = FVector::ZeroVector;

	UPROPERTY(ReplicatedUsing=OnRep_Stunt)
	FStunt Stunt;
	
public:
	AFourFacingFearCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Hides the body on this machine, when something else is shown instead */
	void SetBodyShown(bool bShown) { bBodyShown = bShown; }

	/** Dims the flashlight, from 0 (off) to 1. Local to this machine */
	void SetFlashlightMultiplier(float Multiplier);

	/** Puts the player inside an object, where nobody sees them. They come out at the exit (server only) */
	void StartHiding(const FVector& Place, const FVector& Exit);

	/** Without moving if the player is sent somewhere else (server only) */
	void StopHiding(bool bGoToExit = true);
	bool IsHiding() const { return bHiding; }

	/** True while the player cannot do anything else than play or watch */
	bool IsBusy() const;

	/** Moves the player along a curve on every machine (server only) */
	void StartStunt(const FStunt& NewStunt);
	void StopStunt();
	bool IsInStunt() const { return Stunt.Duration > 0.0f; }

	/** What the player can use right now, or null */
	AActor* FindInteractable() const;

	/** Leaves the screen, the camera, the pose or the hiding place. False if the player uses nothing like that */
	bool LeaveCurrentThing();

protected:

	/** Called from Input Actions for movement input */
	void MoveInput(const FInputActionValue& Value);

	/** Called from Input Actions for looking input */
	void LookInput(const FInputActionValue& Value);

	/** Handles aim inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoAim(float Yaw, float Pitch);

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles jump start inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump end inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

	/** Turns the flashlight on or off */
	void ToggleFlashlight();

	UFUNCTION(Server, Reliable)
	void ServerSetFlashlightOn(bool bNewOn);

	UFUNCTION()
	void OnRep_FlashlightOn();

	UFUNCTION()
	void OnRep_Hiding();

	UFUNCTION()
	void OnRep_Stunt();
	void UpdateStunt(float DeltaSeconds);

	/** While the boar is knocked out, only the rope matters */
	bool IsForbidden(const AActor* Target) const;

	float StuntAge = 0.0f;

	UFUNCTION(Server, Reliable)
	void ServerStopHiding();

	/** Looks for an interactable in front of the player and asks the server to use it */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoInteract();

	/** Validates the request, then triggers the interaction on the server */
	UFUNCTION(Server, Reliable)
	void ServerInteract(AActor* Target);

	/** Left click: acts. Held on a bet, keeps adding chips */
	void DoPrimaryStart();
	void DoPrimaryEnd() { bHoldingPrimary = false; EndHold(); }

	/** Right click: leaves, or does the opposite */
	void DoSecondary();
	void DoAgain();

	/** Fights in the games that only need one key. False if there is none */
	bool StartHold();
	void EndHold();

	/** Uses a key on what the player looks at. False if it does nothing there */
	bool DoAction(EActionKey Key);

	/** Gives the body its look, and makes it walk */
	void UpdateBody(float DeltaSeconds);

	/** What the others see of the player: a wooden figure, moved on each machine */
	UPROPERTY(Transient)
	TObjectPtr<UStudioFigure> Body;

	bool bBodyShown = true;

	/** Color of the arms in first person. None yet if negative */
	int32 ArmsColor = -1;

	/** Adds chips while the button is held */
	void UpdateHeldBet(float DeltaSeconds);

	/** True while the menu is open */
	bool IsInMenu() const;

	/** True until the host starts the run */
	bool IsInLobby() const;

	UFUNCTION(Server, Reliable)
	void ServerUseAction(AActor* Target, EActionKey Key);

	/** Interact key, or the one to leave, while the player poses or takes a picture */
	UFUNCTION(Server, Reliable)
	void ServerPressStudioKey(bool bLeave);

	/** Throws what the player holds in the living room, or puts it down */
	UFUNCTION(Server, Reliable)
	void ServerReleaseItem(bool bThrow);

	UFUNCTION(Server, Reliable)
	void ServerLeaveScreen();

	/** Double or nothing against the teammate on the screen */
	UFUNCTION(Server, Reliable)
	void ServerGambleTeammate(AFourFacingFearCharacter* Teammate);

	bool bHoldingPrimary = false;
	float TimeToNextChip = 0.0f;

	/** Checks again on the server that a player can use something */
	bool CanUse(const AActor* Target) const;

protected:

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	

public:

	/** Returns the first person mesh **/
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	/** Returns first person camera component **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

};

