// Four Facing Fear

#include "WalkieTalkieComponent.h"
#include "Components/AudioComponent.h"
#include "Den/DenActor.h"
#include "Engine/World.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Horror/HouseAmbience.h"
#include "Kismet/GameplayStatics.h"
#include "Puzzles/Cellar/CellarCreature.h"
#include "Puzzles/Cellar/CellarPuzzle.h"
#include "Sound/SoundWave.h"

UWalkieTalkieComponent::UWalkieTalkieComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UWalkieTalkieComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (StaticAudio)
	{
		StaticAudio->Stop();
	}

	Super::EndPlay(EndPlayReason);
}

void UWalkieTalkieComponent::SetTalking(bool bNewTalking)
{
	AFourFacingFearPlayerController* PlayerController = Cast<AFourFacingFearPlayerController>(GetOwner());
	if (!PlayerController || bTalking == bNewTalking)
	{
		return;
	}

	bTalking = bNewTalking;
	PlayerController->ServerSetOnRadio(bTalking);
	if (USoundWave* Sound = AHouseAmbience::LoadSound(bTalking ? TEXT("S_RadioOn") : TEXT("S_RadioOff")))
	{
		UGameplayStatics::PlaySound2D(this, Sound, 0.5f);
	}
}

void UWalkieTalkieComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// The server also has the controllers of the others
	const APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	if (PlayerController && PlayerController->IsLocalController())
	{
		UpdateClicks();
		UpdateStatic(DeltaTime);
	}
}

void UWalkieTalkieComponent::UpdateClicks()
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return;
	}

	const APlayerState* LocalState = CastChecked<APlayerController>(GetOwner())->PlayerState;
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		const AFourFacingFearPlayerState* PlayerInfo = Cast<AFourFacingFearPlayerState>(PlayerState);
		if (!PlayerInfo || PlayerState == LocalState || Talkers.Contains(PlayerState) == PlayerInfo->IsOnRadio())
		{
			continue;
		}

		if (PlayerInfo->IsOnRadio())
		{
			Talkers.Add(PlayerState);
		}
		else
		{
			Talkers.Remove(PlayerState);
		}
		if (USoundWave* Sound = AHouseAmbience::LoadSound(PlayerInfo->IsOnRadio() ? TEXT("S_RadioOn") : TEXT("S_RadioOff")))
		{
			UGameplayStatics::PlaySound2D(this, Sound, 0.7f);
		}
	}
}

float UWalkieTalkieComponent::GetStaticStrength() const
{
	const ACellarPuzzle* Cellar = ADenActor::Find<ACellarPuzzle>(GetWorld());
	const ACellarCreature* Creature = Cellar ? Cellar->GetCreature() : nullptr;
	const APawn* Pawn = CastChecked<APlayerController>(GetOwner())->GetPawn();
	if (!Creature || Creature->IsHidden() || !Pawn)
	{
		return 0.0f;
	}
	return FMath::Clamp(1.0f - static_cast<float>(FVector::Dist(Creature->GetActorLocation(), Pawn->GetActorLocation())) / StaticDistance, 0.0f, 1.0f);
}

void UWalkieTalkieComponent::UpdateStatic(float DeltaTime)
{
	StaticStrength = FMath::FInterpTo(StaticStrength, GetStaticStrength(), DeltaTime, 4.0f);

	if (!StaticAudio && StaticStrength > 0.01f)
	{
		if (USoundWave* Sound = AHouseAmbience::LoadSound(TEXT("S_RadioStatic")))
		{
			Sound->bLooping = true;
			Sound->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
			StaticAudio = UGameplayStatics::SpawnSound2D(this, Sound, 0.01f, 1.0f, 0.0f, nullptr, false, false);
		}
	}
	if (StaticAudio)
	{
		StaticAudio->SetVolumeMultiplier(FMath::Max(0.0001f, StaticVolume * StaticStrength));
	}
}
