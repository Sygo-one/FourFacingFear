// Four Facing Fear

#include "FootstepComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseAmbience.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"

UFootstepComponent::UFootstepComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UFootstepComponent::BeginPlay()
{
	Super::BeginPlay();

	for (const TCHAR* Name : { TEXT("S_Footstep1"), TEXT("S_Footstep2"), TEXT("S_Footstep3"), TEXT("S_Footstep4") })
	{
		if (USoundWave* Sound = AHouseAmbience::LoadSound(Name))
		{
			StepSounds.Add(Sound);
		}
	}
}

void UFootstepComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || StepSounds.IsEmpty())
	{
		return;
	}

	const float Speed = Character->GetVelocity().Size2D();
	const bool bWalking = Speed > 50.0f && Character->GetCharacterMovement()->IsMovingOnGround();

	if (!bWalking)
	{
		if (WalkDuration > 0.0f && Character->IsLocallyControlled())
		{
			HandleStopped(*Character);
		}

		// The next walk starts with a step almost right away
		WalkDuration = 0.0f;
		DistanceSinceStep = StrideLength * 0.7f;
		return;
	}

	WalkDuration += DeltaTime;
	DistanceSinceStep += Speed * DeltaTime;

	if (DistanceSinceStep >= StrideLength)
	{
		DistanceSinceStep = 0.0f;
		const FVector Feet = Character->GetActorLocation() - FVector(0.0, 0.0, Character->GetDefaultHalfHeight());
		PlayStep(Feet, Character->IsLocallyControlled() ? OwnVolume : OtherVolume);
	}
}

void UFootstepComponent::HandleStopped(const ACharacter& Character)
{
	const AHouseAmbience* Ambience = AHouseAmbience::Get(GetWorld());
	if (!Ambience || WalkDuration < MinWalkDuration || !Character.GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}

	if (FMath::FRand() < ExtraStepChance * (1.0f + 2.0f * Ambience->GetAnger()))
	{
		NumExtraSteps = FMath::RandRange(1, 2);
		GetWorld()->GetTimerManager().SetTimer(ExtraStepTimerHandle, this, &UFootstepComponent::PlayExtraStep, 0.45f, true);
	}
}

void UFootstepComponent::PlayExtraStep()
{
	// Right behind the player, and closer each time
	const FVector Behind = -GetOwner()->GetActorForwardVector() * (120.0 + 80.0 * NumExtraSteps);
	PlayStep(GetOwner()->GetActorLocation() + Behind - FVector(0.0, 0.0, 90.0), OtherVolume);

	if (--NumExtraSteps <= 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(ExtraStepTimerHandle);
	}
}

void UFootstepComponent::PlayStep(const FVector& Location, float Volume)
{
	// Never the same sound twice in a row
	int32 SoundIndex = FMath::RandHelper(StepSounds.Num());
	if (SoundIndex == LastSoundIndex)
	{
		SoundIndex = (SoundIndex + 1) % StepSounds.Num();
	}
	LastSoundIndex = SoundIndex;

	AHouseAmbience::PlayWorldSound(this, StepSounds[SoundIndex], Location, Volume * FMath::FRandRange(0.85f, 1.0f), FMath::FRandRange(0.92f, 1.06f));
}
