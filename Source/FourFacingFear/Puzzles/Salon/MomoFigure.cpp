// Four Facing Fear

#include "MomoFigure.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace FourFacingFearMomo
{
	/** Same places as in the apparition */
	const FVector NeckPlace(4.0, 0.0, 138.0);
	const FVector HeadPlace(4.0, 0.0, 19.0);
	const FVector Shoulders(4.0, 0.0, 124.0);
	const FVector ChainsawPlace(43.0, -2.0, -31.0);
	const FVector ChainsawBlade(0.4212, -0.7421, 0.5215);
	const FVector ChainsawTop(-0.2574, 0.4535, 0.8533);

	/** Of the left leg, whose mesh is mirrored for the other one */
	const FVector HipPlace(4.0, -20.0, 56.0);

	/** Half of the angle between his legs at each step, and how high he lifts his feet */
	constexpr double Stride = 27.0;
	constexpr double FootLift = 9.0;

	constexpr float EyeIntensity = 2600.0f;
	constexpr float FaceIntensity = 95.0f;
}

UStaticMeshComponent* UMomoFigure::AddPart(USceneComponent* Parent, const TCHAR* Path, const FVector& Location)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(GetOwner());
	Part->SetupAttachment(Parent);
	Part->SetRelativeLocation(Location);
	Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Path));
	Part->RegisterComponent();
	return Part;
}

UMomoFigure* UMomoFigure::Create(USceneComponent* Parent)
{
	using namespace FourFacingFearMomo;

	UMomoFigure* Figure = NewObject<UMomoFigure>(Parent->GetOwner());
	Figure->SetupAttachment(Parent);
	Figure->SetRelativeScale3D(FVector(Size));
	Figure->RegisterComponent();

	Figure->Hips = NewObject<USceneComponent>(Parent->GetOwner());
	Figure->Hips->SetupAttachment(Figure);
	Figure->Hips->RegisterComponent();

	Figure->Neck = NewObject<USceneComponent>(Parent->GetOwner());
	Figure->Neck->SetupAttachment(Figure->Hips);
	Figure->Neck->SetRelativeLocation(NeckPlace);
	Figure->Neck->RegisterComponent();

	Figure->Body = Figure->AddPart(Figure->Hips, TEXT("/Game/Momo/SM_MomoBody.SM_MomoBody"), FVector::ZeroVector);
	for (const double Side : { 1.0, -1.0 })
	{
		UStaticMeshComponent* Leg = Figure->AddPart(Figure->Hips, TEXT("/Game/Momo/SM_MomoLeg.SM_MomoLeg"), HipPlace * FVector(1.0, Side, 1.0));
		Leg->SetRelativeScale3D(FVector(1.0, Side, 1.0));
		Figure->Legs.Add(Leg);
	}
	Figure->AddPart(Figure->Neck, TEXT("/Game/Momo/SM_MomoHead.SM_MomoHead"), HeadPlace);
	Figure->Arms = Figure->AddPart(Figure->Hips, TEXT("/Game/Momo/SM_MomoArms.SM_MomoArms"), Shoulders);
	Figure->Chainsaw = Figure->AddPart(Figure->Arms, TEXT("/Game/Den/SM_Chainsaw.SM_Chainsaw"), ChainsawPlace);
	Figure->Chainsaw->SetRelativeRotation(FRotationMatrix::MakeFromXZ(ChainsawBlade, ChainsawTop).Rotator());

	// Shows what he is looking at
	USpotLightComponent* Light = NewObject<USpotLightComponent>(Parent->GetOwner());
	Light->SetupAttachment(Figure->Hips);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetRelativeLocation(FVector(46.0, 0.0, 159.0));
	Light->IntensityUnits = ELightUnits::Candelas;
	Light->SetIntensity(0.0f);
	Light->SetAttenuationRadius(7500.0f);
	Light->SetInnerConeAngle(7.0f);
	Light->SetOuterConeAngle(11.0f);
	Light->SetLightColor(FLinearColor(0.85f, 1.0f, 0.25f));
	Light->RegisterComponent();
	Figure->EyeLight = Light;

	UPointLightComponent* Glow = NewObject<UPointLightComponent>(Parent->GetOwner());
	Glow->SetupAttachment(Figure->Neck);
	Glow->SetMobility(EComponentMobility::Movable);
	Glow->SetRelativeLocation(HeadPlace + FVector(44.0, 0.0, -16.0));
	Glow->IntensityUnits = ELightUnits::Candelas;
	Glow->SetIntensity(0.0f);
	Glow->SetAttenuationRadius(1100.0f);
	Glow->SetCastShadows(false);
	Glow->SetLightColor(FLinearColor(1.0f, 0.62f, 0.45f));
	Glow->RegisterComponent();
	Figure->FaceLight = Glow;
	return Figure;
}

FVector UMomoFigure::GetHeadLocation() const
{
	return Neck->GetComponentTransform().TransformPosition(FourFacingFearMomo::HeadPlace);
}

void UMomoFigure::Animate(float DeltaSeconds, const FMomoMood& Mood)
{
	using namespace FourFacingFearMomo;

	const double Time = GetWorld()->GetTimeSeconds();
	ShownAlert = FMath::FInterpTo(ShownAlert, Mood.Alert, DeltaSeconds, 9.0f);
	ShownWatch = FMath::FInterpTo(ShownWatch, Mood.bWatching ? 1.0f : 0.0f, DeltaSeconds, 5.0f);

	// Waddles, one foot after the other
	const double Step = Mood.Walked / StepLength * UE_DOUBLE_PI;
	const double Waddle = Mood.bWalking ? 1.0 : 0.0;
	const FRotator BodyGoal(2.0 * Waddle, 0.0, 5.0 * FMath::Sin(Step) * Waddle);
	const bool bAttacks = Mood.Attack > 0.0f;
	Hips->SetRelativeRotation(bAttacks ? FRotator(-Mood.Lean, 0.0f, 0.0f) : FMath::RInterpTo(Hips->GetRelativeRotation(), BodyGoal, DeltaSeconds, 6.0f));

	// Opposite legs. The one that goes forward is in the air, and the hips are lower when the legs are far apart
	ShownWalk = FMath::FInterpTo(ShownWalk, Mood.bWalking && !bAttacks ? 1.0f : 0.0f, DeltaSeconds, 7.0f);
	const double Swing = Stride * FMath::Cos(Step) * ShownWalk;
	const double Drop = HipPlace.Z * (1.0 - FMath::Cos(FMath::DegreesToRadians(Swing)));
	Hips->SetRelativeLocation(FVector(0.0, 0.0, -Drop) + (Mood.bEngine ? FMath::VRand() * 0.12 : FVector::ZeroVector));
	for (int32 Index = 0; Index < Legs.Num(); ++Index)
	{
		const double Side = Index == 0 ? 1.0 : -1.0;
		const double Lift = FootLift * FMath::Max(0.0, -Side * FMath::Sin(Step)) * ShownWalk;
		Legs[Index]->SetRelativeLocation(HipPlace * FVector(1.0, Side, 1.0) + FVector(0.0, 0.0, Lift));
		Legs[Index]->SetRelativeRotation(FRotator(Side * Swing + 1.2 * Lift, 0.0, 0.0));
	}

	// The head turns towards what he looks at
	FRotator HeadGoal(-3.0, 0.0, 4.0 * FMath::Sin(Time * 0.7));
	if (Mood.bWatching)
	{
		const FVector Target = Hips->GetComponentTransform().InverseTransformPosition(Mood.LookAt) - (NeckPlace + HeadPlace);
		const FRotator Look = Target.Rotation();
		HeadGoal = FRotator(FMath::Clamp(Look.Pitch * 0.7, -38.0, 20.0), FMath::Clamp(Look.Yaw, -75.0, 75.0), 14.0 * ShownAlert * FMath::Sign(Look.Yaw));
		if (bAttacks)
		{
			// Straight in the eyes, shaken by the engine
			HeadGoal = FRotator(FMath::Clamp(Look.Pitch, -38.0, 60.0) + FMath::FRandRange(-1.5, 1.5), FMath::Clamp(Look.Yaw, -75.0, 75.0), FMath::FRandRange(-2.5, 2.5));
		}
	}
	Neck->SetRelativeRotation(FMath::RInterpTo(Neck->GetRelativeRotation(), HeadGoal, DeltaSeconds, bAttacks ? 22.0f : (Mood.Alert > 0.2f ? 11.0f : 4.0f)));

	const float Shake = Mood.bEngine ? 1.0f : 0.0f;
	const float ArmGoal = bAttacks ? 78.0f * Mood.Attack + 5.0f * static_cast<float>(FMath::Sin(Time * 17.0)) : -6.0f + 34.0f * ShownAlert + 3.0f * static_cast<float>(FMath::Sin(Time * 1.3)) * Shake;
	Arms->SetRelativeRotation(FRotator(ArmGoal + FMath::FRandRange(-0.7f, 0.7f) * Shake, 0.0f, 0.0f));
	Chainsaw->SetRelativeLocation(ChainsawPlace + FMath::VRand() * 0.4 * Shake);

	FaceLight->SetIntensity(FaceIntensity * Mood.Attack);
	EyeLight->SetIntensity(bAttacks ? 0.0f : EyeIntensity * ShownWatch * (1.0f + ShownAlert));
	EyeLight->SetLightColor(FMath::Lerp(FLinearColor(0.85f, 1.0f, 0.25f), FLinearColor(1.0f, 0.12f, 0.04f), ShownAlert));
	if (Mood.bWatching)
	{
		const FRotator Beam = (Mood.LookAt - EyeLight->GetComponentLocation()).Rotation();
		EyeLight->SetWorldRotation(FMath::RInterpTo(EyeLight->GetComponentRotation(), Beam, DeltaSeconds, Mood.Alert > 0.2f ? 14.0f : 5.0f));
	}
}
