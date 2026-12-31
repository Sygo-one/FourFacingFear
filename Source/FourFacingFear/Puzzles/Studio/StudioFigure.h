// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Players/PlayerLook.h"
#include "StudioFigure.generated.h"

class UStaticMeshComponent;

UENUM()
enum class EStudioKind : uint8
{
	None,
	Dummy,
	Player,
	Monster
};

/** Same order as the poses of RawMesh/Sculpt/studio.py */
UENUM()
enum class EStudioPose : uint8
{
	Stand,
	ArmsUp,
	Disco,
	Sit,
	UpsideDown,
	Flamingo,
	Count UMETA(Hidden)
};

UENUM()
enum class EStudioProp : uint8
{
	None,
	Hat,
	Veil,
	Moustache,
	Duck,
	Glasses,
	Buoy,
	Count UMETA(Hidden)
};

/**
 *  Wooden figure with joints, used for the dummies and for the players who pose.
 *  Only made of meshes without collision, on each machine. The pivot is between its feet and it faces the X axis.
 */
UCLASS()
class FOURFACINGFEAR_API UStudioFigure : public USceneComponent
{
	GENERATED_BODY()

public:

	static UStudioFigure* Create(USceneComponent* Parent, const FVector& Location, double Yaw);

	/** Mesh of an accessory */
	static FString GetPropMesh(EStudioProp WantedProp);

	/** The look is only for a player. Snaps to the pose, or moves to it */
	void Set(EStudioKind NewKind, EStudioPose NewPose, EStudioProp NewProp, const FPlayerLook& NewLook, bool bSnap);
	void Hide() { Set(EStudioKind::None, EStudioPose::Stand, EStudioProp::None, FPlayerLook(), true); }

	EStudioKind GetKind() const { return Kind; }

	/** Moves the joints towards the pose */
	void Animate(float DeltaSeconds);

	/** Used instead of the poses by the body of a player. The velocity is relative to the figure, and the pitch is where they look */
	void Walk(float DeltaSeconds, const FVector& Velocity, bool bOnGround, double AimPitch, bool bHoldsLamp);

	/** Moves the mouth. Must be called again at each frame */
	void Talk(float DeltaSeconds, bool bTalking);

	/** For the body of a player, who must not see it from the inside */
	void HideFromOwner();

private:

	UStaticMeshComponent* AddPart(USceneComponent* Parent, const FString& MeshName, const FVector& Location);

	void ShowFace(bool bShown);

	/** The hips, then the parts in the order of the poses */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Joints;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> PropMesh;

	/** Eyes, mouth and hair of a player */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Face;

	/** Around the white one of the body, with the skin of a player */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> PlayerNeck;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Lamp;

	EStudioKind Kind = EStudioKind::None;
	EStudioPose Pose = EStudioPose::Stand;
	EStudioProp Prop = EStudioProp::None;
	FPlayerLook Look;
	bool bMoving = false;

	/** Place in the two steps of the walk, then how much they walk and fly, from 0 to 1 */
	double WalkPhase = 0.0;
	double Stride = 0.0;
	double Flight = 0.0;
	double WalkTime = 0.0;
	double TalkTime = 0.0;
};

/**
 *  The monster of the house, standing in a picture. Same rules as the figure above.
 */
UCLASS()
class FOURFACINGFEAR_API UStudioMonster : public USceneComponent
{
	GENERATED_BODY()

public:

	static UStudioMonster* Create(USceneComponent* Parent);

	/** Behind someone: the arms come up with the threat, from 0 to 1 */
	void Threaten(float Threat);

	/** Smiles for the family picture, with an arm around each neighbor */
	void Smile();

	void Show(bool bShown);

private:

	UStaticMeshComponent* AddPart(USceneComponent* Parent, const TCHAR* Path, const FVector& Location);

	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Parts;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Neck;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LeftArm;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> RightArm;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hat;
};
