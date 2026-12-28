// Four Facing Fear

#include "ShoutDetectorComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "FourFacingFear.h"
#include "GameFramework/PlayerController.h"
#include "MicrophoneSubsystem.h"

UShoutDetectorComponent::UShoutDetectorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UShoutDetectorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Each machine only listens to its own player
	const APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		SetComponentTickEnabled(PlayerController && PlayerController->Player == nullptr);
		return;
	}

	const UMicrophoneSubsystem* Microphones = GetWorld()->GetGameInstance()->GetSubsystem<UMicrophoneSubsystem>();
	const float Level = Microphones ? Microphones->GetVoiceChatLevel() : 0.0f;

	// Some microphones are so loud that their usual voice is already close to the maximum
	const float ShoutLevel = FMath::Min(0.9f, FMath::Max(MinShoutLevel, UsualLevel * ShoutRatio));

	if (Level > UMicrophoneSubsystem::GetVoiceThreshold())
	{
		// Learns the voice over about 15 seconds of speech. The shouts barely count
		UsualLevel += (FMath::Min(Level, ShoutLevel) - UsualLevel) * FMath::Min(1.0f, DeltaTime / 15.0f);
	}

	LoudDuration = Level > ShoutLevel ? LoudDuration + DeltaTime : FMath::Max(0.0f, LoudDuration - DeltaTime * 2.0f);
	TimeToNextShout -= DeltaTime;

	if (LoudDuration >= MinShoutDuration && TimeToNextShout <= 0.0f)
	{
		LoudDuration = 0.0f;
		TimeToNextShout = 2.0f;
		UE_LOG(LogFourFacingFear, Log, TEXT("Shout: level %.2f, usual voice %.2f"), Level, UsualLevel);
		OnShout.Broadcast();
	}
}
