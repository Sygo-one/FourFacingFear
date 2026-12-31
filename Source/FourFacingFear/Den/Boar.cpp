// Four Facing Fear

#include "Boar.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "Horror/HouseAmbience.h"

namespace FourFacingFearBoar
{
	const FVector NeckLocation(6.0, 0.0, 196.0);
	const FVector HipLocation(0.0, 0.0, 100.0);
	constexpr float UpperArmLength = 36.0f;

	/** From the elbow to the middle of the hand */
	constexpr float ForearmLength = 50.0f;

	/** Pitch of all his sounds */
	constexpr float VoicePitch = 0.72f;

	/** His small sounds are never closer than this, in seconds */
	constexpr float VoiceInterval = 6.0f;

	const FVector ChairLocation(-52.0, 0.0, 0.0);
	const FVector SeatedChairLocation(-2.0, -22.0, 0.0);

	/** Where the left hand lies on the table, from the right elbow */
	const FVector LeftHandOffset(-2.0, -60.0, 0.0);
	const FVector LeftElbowDirection(-0.5, -1.0, 0.1);

	/** Where the right hand holds a mug: above the table, then in front of his mouth */
	const FVector LowMugHand(41.0, 30.0, 106.0);
	const FVector HighMugHand(57.0, 15.0, 191.0);
	const FVector RightElbowDirection(-0.3, 1.0, -0.6);

	/** On the chair, with the right shoulder in front of the opponent */
	const FVector WrestlingOffset(0.0, -22.0, -50.0);
	constexpr float WrestlingLean = -20.0f;

	constexpr int32 NumStars = 5;
	constexpr double StarRadius = 42.0;
	constexpr double StarHeight = 252.0;

	/** The piano has pushed him in the floor */
	constexpr double StunDepth = 32.0;
}

ABoar::ABoar()
{
	PrimaryActorTick.bCanEverTick = true;

	Torso = CreateDefaultSubobject<USceneComponent>(TEXT("Torso"));
	Torso->SetupAttachment(DenRoot);

	Body = AddMesh(TEXT("Body"), TEXT("BoarBody"), Torso);
	SeatedBody = AddMesh(TEXT("SeatedBody"), TEXT("BoarTorso"), Torso);
	SeatedLegs = AddMesh(TEXT("SeatedLegs"), TEXT("BoarLegs"));
	SeatedLegs->SetRelativeLocation(FVector(0.0, FourFacingFearBoar::WrestlingOffset.Y, 0.0));
	for (UStaticMeshComponent* Part : { SeatedBody.Get(), SeatedLegs.Get() })
	{
		Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Part->SetVisibility(false);
	}

	Chair = AddMesh(TEXT("Chair"), TEXT("Chair"));
	Chair->SetRelativeLocation(FourFacingFearBoar::ChairLocation);

	Head = AddMesh(TEXT("Head"), TEXT("BoarHead"), Torso);
	Head->SetRelativeLocation(FourFacingFearBoar::NeckLocation);

	AddArm(-1);
	AddArm(1);

	for (int32 Index = 0; Index < FourFacingFearBoar::NumStars; ++Index)
	{
		UStaticMeshComponent* Star = AddMesh(*FString::Printf(TEXT("Star%d"), Index), TEXT("StunStar"));
		Star->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Star->SetVisibility(false);
		Stars.Add(Star);
	}
}

void ABoar::AddArm(int32 Side)
{
	const FString Prefix = Side < 0 ? TEXT("Left") : TEXT("Right");

	USceneComponent* Shoulder = CreateDefaultSubobject<USceneComponent>(*(Prefix + TEXT("Shoulder")));
	Shoulder->SetupAttachment(Torso);
	Shoulder->SetRelativeLocation(FVector(-1.0, 44.0 * Side, 167.0));
	Shoulders.Add(Shoulder);

	USceneComponent* Elbow = CreateDefaultSubobject<USceneComponent>(*(Prefix + TEXT("Elbow")));
	Elbow->SetupAttachment(Shoulder);
	Elbow->SetRelativeLocation(FVector(0.0, 0.0, -FourFacingFearBoar::UpperArmLength));
	Elbows.Add(Elbow);

	// The meshes are made for the left side
	const FVector Mirror(1.0, -Side, 1.0);
	UStaticMeshComponent* UpperArm = AddMesh(*(Prefix + TEXT("UpperArm")), TEXT("BoarUpperArm"), Shoulder);
	UpperArm->SetRelativeScale3D(Mirror);
	UpperArms.Add(UpperArm);

	UStaticMeshComponent* Forearm = AddMesh(*(Prefix + TEXT("Forearm")), TEXT("BoarForearm"), Elbow);
	Forearm->SetRelativeRotation(FRotator(0.0, 180.0, 0.0));
	Forearm->SetRelativeScale3D(Mirror);
	Forearms.Add(Forearm);
}

void ABoar::SetWrestling(bool bNewWrestling, const FVector& NewElbowLocation, const FRotator& NewHeadPose)
{
	bWrestling = bNewWrestling;
	ElbowLocation = NewElbowLocation;
	WrestlingHeadPose = NewHeadPose;
}

void ABoar::SetDrinking(bool bNewDrinking, float Raise)
{
	bDrinking = bNewDrinking;
	MugRaise = Raise;
}

void ABoar::SetAttic(float NewListening, bool bNewBroom, const FVector& NewBroomLocation, bool bNewStunned)
{
	Listening = NewListening;
	bBroom = bNewBroom;
	BroomLocation = NewBroomLocation;
	bStunned = bNewStunned;
}

FVector ABoar::GetMugHand(float Raise) const
{
	return GetActorTransform().TransformPosition(FMath::Lerp(FourFacingFearBoar::LowMugHand, FourFacingFearBoar::HighMugHand, static_cast<double>(Raise)));
}

void ABoar::React(EBoarEmote NewEmote, const FString& Line)
{
	if (HasAuthority() && !bStunned)
	{
		MulticastReact(NewEmote, Line);
	}
}

void ABoar::MulticastReact_Implementation(EBoarEmote NewEmote, const FString& Line)
{
	Emote = NewEmote;
	EmoteTime = 0.0f;

	const TCHAR* SoundName = TEXT("S_BoarGrunt");
	if (Emote == EBoarEmote::Laugh)
	{
		SoundName = TEXT("S_BoarLaugh");
	}
	else if (Emote == EBoarEmote::Angry)
	{
		SoundName = TEXT("S_BoarRoar");
	}

	// Not at every sentence
	if (Emote == EBoarEmote::Angry || VoiceAge >= FourFacingFearBoar::VoiceInterval)
	{
		VoiceAge = 0.0f;
		PlayVoice(SoundName);
	}

	// The rescuers hear him through the floor
	const EPlayerPlace Place = AFourFacingFearPlayerState::GetLocalPlace(GetWorld());
	if (!Line.IsEmpty() && (Place == EPlayerPlace::Den || Place == EPlayerPlace::Attic))
	{
		if (AFourFacingFearPlayerController* PlayerController = Cast<AFourFacingFearPlayerController>(GetWorld()->GetFirstPlayerController()))
		{
			PlayerController->ShowSubtitle(FString::Printf(TEXT("BOAR: %s"), *Line));
		}
	}
}

void ABoar::PlayVoice(const TCHAR* SoundName, float Volume) const
{
	AHouseAmbience::PlayWorldSound(this, AHouseAmbience::LoadSound(SoundName), Head->GetComponentLocation(), Volume, FourFacingFearBoar::VoicePitch);
}

void ABoar::PlaceHand(int32 Arm, const FVector& HandLocation, const FVector& ElbowDirection, float Weight)
{
	USceneComponent* Shoulder = Shoulders[Arm];
	USceneComponent* Elbow = Elbows[Arm];

	// Two bones of a known length: the elbow is on a circle around the line from the shoulder to the hand
	const double UpperLength = FourFacingFearBoar::UpperArmLength;
	const double LowerLength = FourFacingFearBoar::ForearmLength;
	const FVector Start = Shoulder->GetComponentLocation();
	const FVector Direction = (HandLocation - Start).GetSafeNormal();
	const double Distance = FMath::Clamp(FVector::Dist(Start, HandLocation), LowerLength - UpperLength + 1.0, LowerLength + UpperLength - 1.0);
	const double Along = (FMath::Square(UpperLength) - FMath::Square(LowerLength) + FMath::Square(Distance)) / (2.0 * Distance);
	const double Away = FMath::Sqrt(FMath::Max(0.0, FMath::Square(UpperLength) - FMath::Square(Along)));
	const FVector Side = FVector::VectorPlaneProject(GetActorRotation().RotateVector(ElbowDirection), Direction).GetSafeNormal();
	const FVector ElbowTarget = Start + Direction * Along + Side * Away;

	const FQuat UpperRotation = FRotationMatrix::MakeFromZX(Start - ElbowTarget, FVector::UpVector).ToQuat();
	const FQuat LowerRotation = FRotationMatrix::MakeFromZX(ElbowTarget - HandLocation, FVector::UpVector).ToQuat();
	Shoulder->SetWorldRotation(FQuat::Slerp(Shoulder->GetComponentQuat(), UpperRotation, Weight));
	Elbow->SetWorldRotation(FQuat::Slerp(Elbow->GetComponentQuat(), LowerRotation, Weight));
}

FRotator ABoar::GetLookRotation() const
{
	const FVector HeadLocation = Head->GetComponentLocation();
	const APawn* Closest = nullptr;
	double ClosestDistance = 1100.0;

	for (TActorIterator<AFourFacingFearCharacter> It(GetWorld()); It; ++It)
	{
		const double Distance = FVector::Dist(It->GetActorLocation(), HeadLocation);
		if (Distance < ClosestDistance)
		{
			ClosestDistance = Distance;
			Closest = *It;
		}
	}

	if (!Closest)
	{
		return FRotator::ZeroRotator;
	}

	const FVector Direction = GetActorTransform().InverseTransformVectorNoScale(Closest->GetPawnViewLocation() - HeadLocation);
	const FRotator Rotation = Direction.Rotation();
	return FRotator(FMath::Clamp(Rotation.Pitch, -30.0, 15.0), FMath::Clamp(Rotation.Yaw, -65.0, 65.0), 0.0);
}

void ABoar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Time = GetWorld()->GetTimeSeconds();
	EmoteTime += DeltaSeconds;
	VoiceAge += DeltaSeconds;

	// Slow breathing
	const float Breath = FMath::Sin(Time * 1.6f);
	float BodyLift = Breath * 0.5f;
	FRotator HeadOffset(Breath * 0.8f, 0.0f, 0.0f);
	float ArmPitch = 20.0f + Breath * 0.6f;
	float ElbowPitch = 20.0f;

	if (Emote == EBoarEmote::Laugh && EmoteTime < 2.0f)
	{
		const float Strength = FMath::Clamp((2.0f - EmoteTime) * 2.0f, 0.0f, 1.0f);
		const float Bounce = FMath::Abs(FMath::Sin(EmoteTime * 13.0f)) * Strength;
		HeadOffset.Pitch += 14.0f * Strength + 7.0f * Bounce;
		BodyLift += 2.5f * Bounce;
	}
	else if (Emote == EBoarEmote::Grunt && EmoteTime < 0.8f)
	{
		HeadOffset.Pitch -= 9.0f * FMath::Sin(EmoteTime / 0.8f * UE_PI);
	}
	else if (Emote == EBoarEmote::Angry && EmoteTime < 3.0f)
	{
		// Both fists up
		const float Raise = FMath::SmoothStep(0.0f, 0.35f, EmoteTime) * (1.0f - FMath::SmoothStep(2.2f, 3.0f, EmoteTime));
		ArmPitch += 100.0f * Raise;
		ElbowPitch += 45.0f * Raise;
		HeadOffset.Pitch += 18.0f * Raise;
		HeadOffset.Yaw += FMath::Sin(EmoteTime * 22.0f) * 8.0f * Raise;
	}

	// Something is above him
	HeadOffset.Pitch += 24.0f * Listening * (1.0f - DrinkingWeight);

	// His head goes back with the mug
	DrinkingWeight = FMath::FInterpConstantTo(DrinkingWeight, bDrinking && !bStunned ? 1.0f : 0.0f, DeltaSeconds, 2.5f);
	HeadOffset.Pitch += 22.0f * MugRaise * DrinkingWeight;

	// Sits down at the table, and stays there until the end of the match
	StunWeight = FMath::FInterpConstantTo(StunWeight, bStunned ? 1.0f : 0.0f, DeltaSeconds, 9.0f);
	WrestlingWeight = FMath::FInterpConstantTo(WrestlingWeight, bWrestling && !bStunned ? 1.0f : 0.0f, DeltaSeconds, 1.6f);
	const float Weight = FMath::SmoothStep(0.0f, 1.0f, WrestlingWeight);
	const FRotator Lean(FourFacingFearBoar::WrestlingLean * Weight, 0.0f, 0.0f);
	Torso->SetRelativeLocationAndRotation(FourFacingFearBoar::HipLocation - Lean.RotateVector(FourFacingFearBoar::HipLocation) + FourFacingFearBoar::WrestlingOffset * Weight - FVector(0.0, 0.0, FourFacingFearBoar::StunDepth * StunWeight), Lean);

	// The legs are replaced halfway, when the table hides them the most
	const bool bSeated = Weight >= 0.5f;
	Body->SetVisibility(!bSeated);
	SeatedBody->SetVisibility(bSeated);
	SeatedLegs->SetVisibility(bSeated);
	Chair->SetRelativeLocation(FMath::Lerp(FourFacingFearBoar::ChairLocation, FourFacingFearBoar::SeatedChairLocation, static_cast<double>(Weight)));

	// The head stays straight
	HeadOffset -= Lean;
	HeadOffset += WrestlingHeadPose * Weight;

	LookRotation = FMath::RInterpTo(LookRotation, GetLookRotation(), DeltaSeconds, 3.0f);

	Body->SetRelativeLocation(FVector(0.0, 0.0, FMath::Max(0.0f, BodyLift)));
	SeatedBody->SetRelativeLocation(Body->GetRelativeLocation());
	Head->SetRelativeLocation(FourFacingFearBoar::NeckLocation + FVector(0.0, 0.0, BodyLift));
	Head->SetRelativeRotation(LookRotation + HeadOffset);
	if (StunWeight > 0.0f)
	{
		const FRotator Dizzy(-16.0f + 5.0f * FMath::Sin(Time * 2.6f), 12.0f * FMath::Sin(Time * 1.3f), 17.0f * FMath::Sin(Time * 2.1f));
		Head->SetRelativeRotation(FQuat::Slerp(Head->GetRelativeRotation().Quaternion(), Dizzy.Quaternion(), StunWeight));
	}
	for (int32 Index = 0; Index < Stars.Num(); ++Index)
	{
		const double Angle = Time * 3.4 + UE_DOUBLE_TWO_PI * Index / Stars.Num();
		const FVector Orbit(FMath::Cos(Angle) * FourFacingFearBoar::StarRadius, FMath::Sin(Angle) * FourFacingFearBoar::StarRadius, FourFacingFearBoar::StarHeight - FourFacingFearBoar::StunDepth + 5.0 * FMath::Sin(Angle * 2.0));
		Stars[Index]->SetVisibility(bStunned);
		Stars[Index]->SetRelativeLocationAndRotation(Orbit, FRotator(0.0, FMath::RadiansToDegrees(Angle), Time * 120.0));
	}

	for (int32 Index = 0; Index < Shoulders.Num(); ++Index)
	{
		const float Side = Index == 0 ? -1.0f : 1.0f;
		Shoulders[Index]->SetRelativeRotation(FRotator(ArmPitch, -4.0f * Side, 7.0f * Side));
		Elbows[Index]->SetRelativeRotation(FRotator(ElbowPitch, -14.0f * Side, 0.0f));
		if (StunWeight > 0.0f)
		{
			// Over the edges of the piano
			Shoulders[Index]->SetRelativeRotation(FQuat::Slerp(Shoulders[Index]->GetRelativeRotation().Quaternion(), FRotator(4.0f, 0.0f, -66.0f * Side).Quaternion(), StunWeight));
			Elbows[Index]->SetRelativeRotation(FQuat::Slerp(Elbows[Index]->GetRelativeRotation().Quaternion(), FRotator(0.0f, 0.0f, (62.0f + 4.0f * FMath::Sin(Time * 1.7f + Index)) * Side).Quaternion(), StunWeight));
		}
	}

	// The left forearm lies on the table during a match
	if (Weight > 0.0f)
	{
		PlaceHand(0, ElbowLocation + GetActorRotation().RotateVector(FourFacingFearBoar::LeftHandOffset), FourFacingFearBoar::LeftElbowDirection, Weight);
	}

	// The right elbow goes on the table, and the forearm is replaced by the one that holds a hand
	USceneComponent* Shoulder = Shoulders[1];
	const FVector ToShoulder = Shoulder->GetComponentLocation() - ElbowLocation;
	const FVector Front = GetActorForwardVector() + FVector(0.0, 0.0, 0.3);
	const FQuat TableRotation = FRotationMatrix::MakeFromZX(ToShoulder, Front).ToQuat();
	Shoulder->SetWorldRotation(FQuat::Slerp(Shoulder->GetComponentQuat(), TableRotation, Weight));

	const float Stretch = FMath::Lerp(1.0f, static_cast<float>(ToShoulder.Size()) / FourFacingFearBoar::UpperArmLength, Weight);
	UpperArms[1]->SetRelativeScale3D(FVector(1.0, -1.0, Stretch));
	Elbows[1]->SetRelativeLocation(FVector(0.0, 0.0, -FourFacingFearBoar::UpperArmLength * Stretch));
	Forearms[1]->SetVisibility(!IsReadyToWrestle());

	if (DrinkingWeight > 0.0f)
	{
		PlaceHand(1, GetMugHand(MugRaise), FourFacingFearBoar::RightElbowDirection, FMath::SmoothStep(0.0f, 1.0f, DrinkingWeight));
	}

	// The broom is in his right hand
	BroomWeight = FMath::FInterpConstantTo(BroomWeight, bBroom ? 1.0f : 0.0f, DeltaSeconds, 6.0f);
	if (BroomWeight > 0.0f)
	{
		PlaceHand(1, BroomLocation, FourFacingFearBoar::RightElbowDirection, BroomWeight);
	}
}
