// Four Facing Fear

#include "InteractiveSpot.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "FourFacingFearPlayerState.h"
#include "Net/UnrealNetwork.h"

AInteractiveSpot::AInteractiveSpot()
{
	bReplicates = true;
	bAlwaysRelevant = true;

	// Only stops the interaction trace
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionObjectType(ECC_WorldDynamic);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetRootComponent(Box);
	OnRep_Size();
}

void AInteractiveSpot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AInteractiveSpot, Size);
	DOREPLIFETIME(AInteractiveSpot, Prompt);
	DOREPLIFETIME(AInteractiveSpot, SecondPrompt);
	DOREPLIFETIME(AInteractiveSpot, GrabPrompt);
	DOREPLIFETIME(AInteractiveSpot, TakeBackPrompt);
	DOREPLIFETIME(AInteractiveSpot, bBetting);
	DOREPLIFETIME(AInteractiveSpot, bGrab);
	DOREPLIFETIME(AInteractiveSpot, bQuiet);
	DOREPLIFETIME(AInteractiveSpot, bAlternating);
	DOREPLIFETIME(AInteractiveSpot, bSecondKeyNext);
}

AInteractiveSpot* AInteractiveSpot::SpawnOn(AActor* SpotOwner, const FVector& Location, const FVector& SpotSize, const FString& SpotPrompt)
{
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = SpotOwner;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FVector WorldLocation = SpotOwner->GetActorTransform().TransformPosition(Location);
	AInteractiveSpot* Spot = SpotOwner->GetWorld()->SpawnActor<AInteractiveSpot>(WorldLocation, SpotOwner->GetActorRotation(), SpawnParameters);
	if (Spot)
	{
		Spot->Size = SpotSize;
		Spot->Prompt = SpotPrompt;
		Spot->OnRep_Size();
	}
	return Spot;
}

void AInteractiveSpot::SetPrompt(const FString& NewPrompt)
{
	if (HasAuthority() && Prompt != NewPrompt)
	{
		Prompt = NewPrompt;
		ForceNetUpdate();
	}
}

FString AInteractiveSpot::GetPrompt() const
{
	if (!IsUsable())
	{
		return Prompt.RightChop(1);
	}
	return bGrab ? FString() : Prompt;
}

void AInteractiveSpot::SetGrab()
{
	if (HasAuthority())
	{
		bGrab = true;
	}
}

void AInteractiveSpot::Grab(APawn* InstigatorPawn)
{
	if (HasAuthority() && bGrab && !Prompt.IsEmpty())
	{
		OnUsed.Broadcast(this, InstigatorPawn);
	}
	else if (HasAuthority() && !GrabPrompt.IsEmpty())
	{
		OnGrabUsed.Broadcast(this, InstigatorPawn);
	}
}

void AInteractiveSpot::TakeBack(APawn* InstigatorPawn)
{
	if (HasAuthority() && !TakeBackPrompt.IsEmpty())
	{
		OnTakeBackUsed.Broadcast(this, InstigatorPawn);
	}
}

void AInteractiveSpot::SetExtraPrompts(const FString& NewGrabPrompt, const FString& NewTakeBackPrompt)
{
	if (HasAuthority() && (GrabPrompt != NewGrabPrompt || TakeBackPrompt != NewTakeBackPrompt))
	{
		GrabPrompt = NewGrabPrompt;
		TakeBackPrompt = NewTakeBackPrompt;
		ForceNetUpdate();
	}
}

void AInteractiveSpot::SetSecondPrompt(const FString& NewPrompt)
{
	if (HasAuthority() && SecondPrompt != NewPrompt)
	{
		SecondPrompt = NewPrompt;
		ForceNetUpdate();
	}
}

void AInteractiveSpot::InteractSecond(APawn* InstigatorPawn)
{
	if (HasAuthority() && !SecondPrompt.IsEmpty())
	{
		OnSecondUsed.Broadcast(this, InstigatorPawn);
	}
}

void AInteractiveSpot::Interact_Implementation(APawn* InstigatorPawn)
{
	if (bBetting)
	{
		Bet(InstigatorPawn, 10);
	}
	else if (bAlternating)
	{
		PressKey(InstigatorPawn, false);
	}
	else if (HasAuthority() && !bGrab && !Prompt.IsEmpty())
	{
		OnUsed.Broadcast(this, InstigatorPawn);
	}
}

void AInteractiveSpot::SetBetting()
{
	if (HasAuthority())
	{
		bBetting = true;
	}
}

void AInteractiveSpot::SetQuiet()
{
	if (HasAuthority())
	{
		bQuiet = true;
	}
}

void AInteractiveSpot::SetAlternating()
{
	if (HasAuthority())
	{
		bAlternating = true;
	}
}

void AInteractiveSpot::PressKey(APawn* Player, bool bSecondKey)
{
	if (HasAuthority() && bAlternating && bSecondKey == bSecondKeyNext && !Prompt.IsEmpty())
	{
		bSecondKeyNext = !bSecondKeyNext;
		ForceNetUpdate();
		OnUsed.Broadcast(this, Player);
	}
}

void AInteractiveSpot::Bet(APawn* Player, int32 Amount)
{
	// The client could send anything
	const bool bValid = Amount == 0 || Amount == 10 || Amount == AllIn;
	if (HasAuthority() && bBetting && bValid && !Prompt.IsEmpty())
	{
		if (Amount == AllIn)
		{
			// Without any money, asks for the smallest bet: the table says why it is refused
			const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Player);
			Amount = FMath::Max(10, PlayerInfo ? PlayerInfo->GetMoney() : 0);
		}
		OnBet.Broadcast(this, Player, Amount);
	}
}

void AInteractiveSpot::OnRep_Size()
{
	Box->SetBoxExtent(Size * 0.5);
}
