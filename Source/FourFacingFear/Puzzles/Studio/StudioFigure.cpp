// Four Facing Fear

#include "StudioFigure.h"
#include "Components/StaticMeshComponent.h"
#include "Den/DenActor.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

namespace FourFacingFearFigure
{
	constexpr int32 NumJoints = 11;

	struct FJoint
	{
		int32 Parent;
		const TCHAR* Mesh;
		FVector Location;
	};

	/** Hips, torso, head, then left and right arms and legs */
	const FJoint Joints[NumJoints] = {
		{ INDEX_NONE, nullptr, FVector(0.0, 0.0, 92.0) },
		{ 0, TEXT("FigureTorso"), FVector::ZeroVector },
		{ 1, nullptr, FVector(0.0, 0.0, 55.0) },
		{ 1, TEXT("FigureUpperArm"), FVector(0.0, -20.0, 43.0) },
		{ 3, TEXT("FigureForearm"), FVector(0.0, 0.0, -28.0) },
		{ 1, TEXT("FigureUpperArm"), FVector(0.0, 20.0, 43.0) },
		{ 5, TEXT("FigureForearm"), FVector(0.0, 0.0, -28.0) },
		{ 0, TEXT("FigureThigh"), FVector(0.0, -9.0, -2.0) },
		{ 7, TEXT("FigureShin"), FVector(0.0, 0.0, -44.0) },
		{ 0, TEXT("FigureThigh"), FVector(0.0, 9.0, -2.0) },
		{ 9, TEXT("FigureShin"), FVector(0.0, 0.0, -44.0) },
	};
	constexpr int32 TorsoJoint = 1;
	constexpr int32 HeadJoint = 2;

	struct FPose
	{
		double Height;
		FRotator Rotations[NumJoints];
	};

	/** Made with RawMesh/Sculpt/studio.py */
	const FPose Poses[] = {
		{ 92.0, { FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 7.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, -7.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 0.0) } },
		{ 92.0, { FRotator(0.0, 0.0, 0.0), FRotator(-4.0, 0.0, 0.0), FRotator(10.0, 0.0, 0.0), FRotator(0.0, 0.0, 158.0), FRotator(0.0, 0.0, 6.0), FRotator(0.0, 0.0, -158.0), FRotator(0.0, 0.0, -6.0), FRotator(0.0, 0.0, 6.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, -6.0), FRotator(0.0, 0.0, 0.0) } },
		{ 91.0, { FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 8.0), FRotator(0.0, 0.0, -6.0), FRotator(0.0, 0.0, 52.0), FRotator(0.0, 0.0, -128.0), FRotator(0.0, 0.0, -140.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 14.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, -10.0), FRotator(0.0, 0.0, 4.0) } },
		{ 12.0, { FRotator(0.0, 0.0, 0.0), FRotator(-6.0, 0.0, 0.0), FRotator(8.0, 0.0, 0.0), FRotator(-28.0, 0.0, 10.0), FRotator(0.0, 0.0, 0.0), FRotator(-28.0, 0.0, -10.0), FRotator(0.0, 0.0, 0.0), FRotator(88.0, 0.0, 10.0), FRotator(2.0, 0.0, 0.0), FRotator(88.0, 0.0, -10.0), FRotator(2.0, 0.0, 0.0) } },
		{ 102.0, { FRotator(0.0, 0.0, 180.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 150.0), FRotator(0.0, 0.0, 20.0), FRotator(0.0, 0.0, -150.0), FRotator(0.0, 0.0, -20.0), FRotator(0.0, 0.0, 24.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, -24.0), FRotator(0.0, 0.0, 0.0) } },
		{ 92.0, { FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 92.0), FRotator(0.0, 0.0, 60.0), FRotator(0.0, 0.0, -92.0), FRotator(0.0, 0.0, -60.0), FRotator(0.0, 0.0, 0.0), FRotator(0.0, 0.0, 0.0), FRotator(62.0, 0.0, -4.0), FRotator(-112.0, 0.0, 0.0) } },
	};
	static_assert(UE_ARRAY_COUNT(Poses) == static_cast<int32>(EStudioPose::Count), "One line for each pose");

	struct FProp
	{
		const TCHAR* Mesh;
		int32 Joint;
		FVector Location;
	};
	const FProp Props[] = {
		{ TEXT(""), HeadJoint, FVector::ZeroVector },
		{ TEXT("PropHat"), HeadJoint, FVector(0.0, 0.0, 27.0) },
		{ TEXT("PropVeil"), HeadJoint, FVector(0.0, 0.0, 27.0) },
		{ TEXT("PropMoustache"), HeadJoint, FVector(13.5, 0.0, 13.0) },
		{ TEXT("PropDuck"), HeadJoint, FVector(0.0, 0.0, 33.0) },
		{ TEXT("PropGlasses"), HeadJoint, FVector(14.0, 0.0, 23.0) },
		{ TEXT("PropBuoy"), TorsoJoint, FVector(0.0, 0.0, 4.0) },
	};
	static_assert(UE_ARRAY_COUNT(Props) == static_cast<int32>(EStudioProp::Count), "One line for each accessory");

	/** Order of the parts of the face */
	constexpr int32 MouthFace = 1;
	constexpr int32 HairFace = 2;
	const TCHAR* const FaceMeshes[] = { TEXT("LookEyes"), TEXT("LookMouth"), TEXT("LookHair") };
	const ELookPart FaceParts[] = { ELookPart::Eyes, ELookPart::Mouth, ELookPart::Hair };

	/** Height of the mouth from the neck */
	constexpr double MouthHeight = 9.0;

	/** Their only white parts are the skin */
	const int32 SkinJoints[] = { HeadJoint, 4, 6 };

	/** The hand that holds the lamp */
	constexpr int32 LampJoint = 6;

	/** Distance walked with each foot, in cm */
	constexpr double StepLength = 150.0;
	constexpr double FullSpeed = 600.0;

	bool CoversHair(EStudioProp Prop)
	{
		return Prop == EStudioProp::Hat || Prop == EStudioProp::Veil || Prop == EStudioProp::Duck;
	}
}

FString UStudioFigure::GetPropMesh(EStudioProp WantedProp)
{
	return FourFacingFearFigure::Props[static_cast<int32>(WantedProp)].Mesh;
}

UStaticMeshComponent* UStudioFigure::AddPart(USceneComponent* Parent, const FString& MeshName, const FVector& Location)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(GetOwner());
	Part->SetupAttachment(Parent);
	Part->SetRelativeLocation(Location);
	Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Part->SetVisibility(false);
	if (!MeshName.IsEmpty())
	{
		Part->SetStaticMesh(ADenActor::LoadMesh(MeshName));
	}
	Part->RegisterComponent();
	return Part;
}

UStudioFigure* UStudioFigure::Create(USceneComponent* Parent, const FVector& Location, double Yaw)
{
	using namespace FourFacingFearFigure;

	UStudioFigure* Figure = NewObject<UStudioFigure>(Parent->GetOwner());
	Figure->SetupAttachment(Parent);
	Figure->SetRelativeLocationAndRotation(Location, FRotator(0.0, Yaw, 0.0));
	Figure->RegisterComponent();

	for (const FJoint& Joint : FourFacingFearFigure::Joints)
	{
		USceneComponent* JointParent = Joint.Parent == INDEX_NONE ? Figure : Figure->Joints[Joint.Parent].Get();
		Figure->Joints.Add(Figure->AddPart(JointParent, Joint.Mesh ? FString(Joint.Mesh) : FString(), Joint.Location));
	}
	Figure->PropMesh = Figure->AddPart(Figure->Joints[HeadJoint], FString(), FVector::ZeroVector);
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(FaceMeshes); ++Index)
	{
		Figure->Face.Add(Figure->AddPart(Figure->Joints[HeadJoint], FString(), FVector::ZeroVector));
	}
	Figure->PlayerNeck = Figure->AddPart(Figure->Joints[TorsoJoint], TEXT("LookNeck"), FourFacingFearFigure::Joints[HeadJoint].Location);
	Figure->Lamp = Figure->AddPart(Figure->Joints[LampJoint], TEXT("FigureLamp"), FVector(0.0, 0.0, -27.0));
	return Figure;
}

void UStudioFigure::Set(EStudioKind NewKind, EStudioPose NewPose, EStudioProp NewProp, const FPlayerLook& NewLook, bool bSnap)
{
	using namespace FourFacingFearFigure;

	const bool bShown = NewKind == EStudioKind::Dummy || NewKind == EStudioKind::Player;
	const bool bNewFace = Kind != NewKind || Look != NewLook;
	if (bNewFace)
	{
		// Somebody else: they do not come from the pose of the previous one
		bSnap |= Kind != NewKind;
		Kind = NewKind;
		Look = NewLook;

		const bool bPlayer = Kind == EStudioKind::Player;
		UMaterialInterface* Shirt = bPlayer ? Look.GetShirtMaterial() : ADenActor::LoadMaterial(TEXT("Cloth"));
		for (USceneComponent* Joint : Joints)
		{
			Joint->SetVisibility(bShown);
		}
		if (bShown)
		{
			CastChecked<UStaticMeshComponent>(Joints[HeadJoint])->EmptyOverrideMaterials();
			CastChecked<UStaticMeshComponent>(Joints[HeadJoint])->SetStaticMesh(ADenActor::LoadMesh(bPlayer ? TEXT("LookHead") : TEXT("FigureDummyHead")));
			for (USceneComponent* Joint : Joints)
			{
				CastChecked<UStaticMeshComponent>(Joint)->SetMaterialByName(TEXT("Shirt"), Shirt);
			}

			UMaterialInterface* Skin = bPlayer ? Look.GetSkinMaterial() : ADenActor::LoadMaterial(TEXT("White"));
			for (const int32 Index : SkinJoints)
			{
				CastChecked<UStaticMeshComponent>(Joints[Index])->SetMaterialByName(TEXT("White"), Skin);
			}
			PlayerNeck->SetMaterial(0, Skin);

			// A red bow tie would disappear on a red shirt
			const bool bRed = bPlayer && Look.Get(ELookPart::Color) == 0;
			CastChecked<UStaticMeshComponent>(Joints[TorsoJoint])->SetMaterialByName(TEXT("ChipRed"), ADenActor::LoadMaterial(bRed ? TEXT("Mustard") : TEXT("ChipRed")));
		}
		else
		{
			Lamp->SetVisibility(false);
		}
	}

	const bool bNewProp = Prop != NewProp;
	if (Prop != NewProp || !bShown)
	{
		Prop = NewProp;
		const FProp& Data = Props[static_cast<int32>(Prop)];
		const bool bHasProp = bShown && Prop != EStudioProp::None;
		if (bHasProp)
		{
			PropMesh->SetStaticMesh(ADenActor::LoadMesh(Data.Mesh));
			PropMesh->AttachToComponent(Joints[Data.Joint], FAttachmentTransformRules::KeepRelativeTransform);
			PropMesh->SetRelativeLocation(Data.Location);
		}
	}
	PropMesh->SetVisibility(bShown && Prop != EStudioProp::None);
	if (bNewFace || bNewProp)
	{
		ShowFace(Kind == EStudioKind::Player);
	}

	if (Pose != NewPose)
	{
		Pose = NewPose;
		bMoving = true;
	}
	if (bSnap)
	{
		bMoving = true;
		Animate(100.0f);
	}
}

void UStudioFigure::Animate(float DeltaSeconds)
{
	using namespace FourFacingFearFigure;

	if (!bMoving || Joints.Num() != NumJoints)
	{
		return;
	}
	bMoving = false;

	const FPose& Data = Poses[static_cast<int32>(Pose)];
	const FVector Hips(0.0, 0.0, Data.Height);
	Joints[0]->SetRelativeLocation(FMath::VInterpTo(Joints[0]->GetRelativeLocation(), Hips, DeltaSeconds, 9.0f));
	bMoving |= !Joints[0]->GetRelativeLocation().Equals(Hips, 0.05);

	for (int32 Index = 0; Index < NumJoints; ++Index)
	{
		const FQuat Goal = Data.Rotations[Index].Quaternion();
		const FQuat Current = Joints[Index]->GetRelativeRotation().Quaternion();
		Joints[Index]->SetRelativeRotation(FMath::QInterpTo(Current, Goal, DeltaSeconds, 9.0f));
		bMoving |= Current.AngularDistance(Goal) > 0.002;
	}
}

void UStudioFigure::ShowFace(bool bShown)
{
	using namespace FourFacingFearFigure;

	for (int32 Index = 0; Index < Face.Num(); ++Index)
	{
		if (bShown)
		{
			Face[Index]->EmptyOverrideMaterials();
			Face[Index]->SetStaticMesh(ADenActor::LoadMesh(FString::Printf(TEXT("%s%d"), FaceMeshes[Index], Look.Get(FaceParts[Index]))));
		}
		Face[Index]->SetVisibility(bShown && (Index != HairFace || !CoversHair(Prop)));
	}
	PlayerNeck->SetVisibility(bShown);
	if (bShown)
	{
		Face[HairFace]->SetMaterialByName(TEXT("Hair"), Look.GetHairMaterial());
	}
}

void UStudioFigure::HideFromOwner()
{
	TArray<USceneComponent*> Parts;
	GetChildrenComponents(true, Parts);
	for (USceneComponent* Part : Parts)
	{
		if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Part))
		{
			Primitive->SetOwnerNoSee(true);
		}
	}
}

void UStudioFigure::Talk(float DeltaSeconds, bool bTalking)
{
	using namespace FourFacingFearFigure;

	// Opens like the mouth of a puppet, from its own middle
	TalkTime = bTalking ? TalkTime + DeltaSeconds : 0.0;
	const double Opening = 1.0 + 0.9 * FMath::Abs(FMath::Sin(TalkTime * 13.0));
	Face[MouthFace]->SetRelativeScale3D(FVector(1.0, 1.0, Opening));
	Face[MouthFace]->SetRelativeLocation(FVector(0.0, 0.0, MouthHeight * (1.0 - Opening)));
}

void UStudioFigure::Walk(float DeltaSeconds, const FVector& Velocity, bool bOnGround, double AimPitch, bool bHoldsLamp)
{
	using namespace FourFacingFearFigure;

	if (Kind != EStudioKind::Player || Joints.Num() != NumJoints)
	{
		return;
	}

	const double Speed = Velocity.Size2D();
	const FVector Direction = Speed > 10.0 ? FVector(Velocity.X, Velocity.Y, 0.0) / Speed : FVector::ForwardVector;
	WalkTime += DeltaSeconds;
	WalkPhase = FMath::Fmod(WalkPhase + Speed * DeltaSeconds * UE_DOUBLE_PI / StepLength, UE_DOUBLE_TWO_PI);
	Stride = FMath::FInterpTo(Stride, bOnGround ? FMath::Min(1.0, Speed / FullSpeed) : 0.0, static_cast<double>(DeltaSeconds), 10.0);
	Flight = FMath::FInterpTo(Flight, bOnGround ? 0.0 : 1.0, static_cast<double>(DeltaSeconds), 10.0);

	const double Swing = FMath::Sin(WalkPhase);
	const double Breath = FMath::Sin(WalkTime * 1.7);
	FRotator Rotations[NumJoints];
	for (FRotator& Rotation : Rotations)
	{
		Rotation = FRotator::ZeroRotator;
	}

	// The body leans towards where it goes, and the head swings like the one of a puppet
	Rotations[TorsoJoint] = FRotator(-7.0 * Stride * Direction.X, 5.0 * Stride * Swing, 1.2 * Breath);
	Rotations[HeadJoint] = FRotator(FMath::Clamp(AimPitch, -55.0, 55.0) * 0.8, -4.0 * Stride * Swing, 8.0 * Stride * Swing - 2.0 * Breath);

	const double Reach = 40.0 * Stride;
	for (const double Side : { -1.0, 1.0 })
	{
		const bool bLeft = Side < 0.0;
		const int32 ArmJoint = bLeft ? 3 : 5;
		const int32 LegJoint = bLeft ? 7 : 9;

		// The knee bends while the foot comes back
		const double Leg = Reach * Side * Swing;
		const double Knee = 6.0 * Stride + 60.0 * Stride * FMath::Max(0.0, Side * FMath::Cos(WalkPhase));
		Rotations[LegJoint] = FRotator(Leg * Direction.X + Flight * (bLeft ? 42.0 : -14.0), 0.0, -0.6 * Leg * Direction.Y);
		Rotations[LegJoint + 1] = FRotator(-Knee - Flight * 50.0, 0.0, 0.0);

		// The arms go the other way, and fly up during a jump
		Rotations[ArmJoint] = FRotator(-0.9 * Leg * Direction.X, 0.0, -Side * (7.0 + 2.0 * Breath + 105.0 * Flight));
		Rotations[ArmJoint + 1] = FRotator(28.0 * Stride, 0.0, 0.0);
	}
	if (bHoldsLamp)
	{
		Rotations[LampJoint - 1] = FRotator(22.0 + 0.3 * AimPitch, 0.0, -6.0);
		Rotations[LampJoint] = FRotator(66.0 + 0.7 * AimPitch, 0.0, 0.0);
	}
	Lamp->SetVisibility(bHoldsLamp);

	const double Drop = 60.0 * (1.0 - FMath::Cos(FMath::DegreesToRadians(Reach * Swing)));
	Joints[0]->SetRelativeLocation(FVector(0.0, 0.0, Poses[0].Height - Drop));
	for (int32 Index = 0; Index < NumJoints; ++Index)
	{
		Joints[Index]->SetRelativeRotation(Rotations[Index]);
	}
}

UStaticMeshComponent* UStudioMonster::AddPart(USceneComponent* Parent, const TCHAR* Path, const FVector& Location)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(GetOwner());
	Part->SetupAttachment(Parent);
	Part->SetRelativeLocation(Location);
	Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Path));
	Part->SetVisibility(false);
	Part->RegisterComponent();
	Parts.Add(Part);
	return Part;
}

UStudioMonster* UStudioMonster::Create(USceneComponent* Parent)
{
	UStudioMonster* Monster = NewObject<UStudioMonster>(Parent->GetOwner());
	Monster->SetupAttachment(Parent);
	Monster->RegisterComponent();

	Monster->Neck = NewObject<USceneComponent>(Parent->GetOwner());
	Monster->Neck->SetupAttachment(Monster);
	Monster->Neck->SetRelativeLocation(FVector(0.0, 0.0, 158.0));
	Monster->Neck->RegisterComponent();

	// Same places as in the apparition
	const TCHAR* const ArmPath = TEXT("/Game/Monster/SM_MonsterArm.SM_MonsterArm");
	Monster->AddPart(Monster, TEXT("/Game/Monster/SM_MonsterBody.SM_MonsterBody"), FVector::ZeroVector);
	UStaticMeshComponent* Head = Monster->AddPart(Monster->Neck, TEXT("/Game/Monster/SM_MonsterHead.SM_MonsterHead"), FVector(7.0, 0.0, 28.0));
	Monster->LeftArm = Monster->AddPart(Monster, ArmPath, FVector(-4.0, -20.5, 149.0));
	Monster->RightArm = Monster->AddPart(Monster, ArmPath, FVector(-4.0, 20.5, 149.0));
	Monster->RightArm->SetRelativeScale3D(FVector(1.0, -1.0, 1.0));
	Monster->Hat = Monster->AddPart(Head, TEXT("/Engine/BasicShapes/Cone.Cone"), FVector(-2.0, 3.0, 23.0));
	Monster->Hat->SetRelativeScale3D(FVector(0.15, 0.15, 0.26));
	Monster->Hat->SetRelativeRotation(FRotator(8.0, 0.0, 14.0));
	Monster->Hat->SetMaterial(0, ADenActor::LoadMaterial(TEXT("ChipRed")));
	return Monster;
}

void UStudioMonster::Threaten(float Threat)
{
	const double ArmPitch = FMath::Lerp(-78.0, 8.0, static_cast<double>(Threat));
	Neck->SetRelativeRotation(FRotator(-12.0 * Threat, 0.0, FMath::Lerp(4.0, 24.0, static_cast<double>(Threat))));
	LeftArm->SetRelativeRotation(FRotator(ArmPitch, -14.0, 0.0));
	RightArm->SetRelativeRotation(FRotator(ArmPitch, 14.0, 0.0));
}

void UStudioMonster::Smile()
{
	Neck->SetRelativeRotation(FRotator(0.0, 0.0, 14.0));
	LeftArm->SetRelativeRotation(FRotator(-6.0, -72.0, 0.0));
	RightArm->SetRelativeRotation(FRotator(-6.0, 72.0, 0.0));
}

void UStudioMonster::Show(bool bShown)
{
	for (USceneComponent* Part : Parts)
	{
		Part->SetVisibility(bShown);
	}
}
