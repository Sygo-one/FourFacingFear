// Four Facing Fear

#include "InteractiveSpot.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "UI/PaintedTextComponent.h"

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

	ActionPrompts.SetNum(static_cast<int32>(EActionKey::Count));
}

void AInteractiveSpot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AInteractiveSpot, Size);
	DOREPLIFETIME(AInteractiveSpot, Prompt);
	DOREPLIFETIME(AInteractiveSpot, Title);
	DOREPLIFETIME(AInteractiveSpot, ActionPrompts);
	DOREPLIFETIME(AInteractiveSpot, AgainPrompts);
	DOREPLIFETIME(AInteractiveSpot, bBetting);
	DOREPLIFETIME(AInteractiveSpot, bQuiet);
	DOREPLIFETIME(AInteractiveSpot, BoardLocation);
	DOREPLIFETIME(AInteractiveSpot, BoardYaw);
	DOREPLIFETIME(AInteractiveSpot, BoardLetterSize);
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

void AInteractiveSpot::SetTitle(const FString& NewTitle)
{
	if (HasAuthority() && Title != NewTitle)
	{
		Title = NewTitle;
		ForceNetUpdate();
	}
}

void AInteractiveSpot::SetActionPrompt(EActionKey Key, const FString& Text)
{
	FString& Current = ActionPrompts[static_cast<int32>(Key)];
	if (HasAuthority() && Current != Text)
	{
		Current = Text;
		ForceNetUpdate();
	}
}

void AInteractiveSpot::SetAgainPrompt(APlayerState* Player, const FString& Text)
{
	if (!HasAuthority() || !Player)
	{
		return;
	}

	FPersonalPrompt* Found = AgainPrompts.FindByPredicate([Player](const FPersonalPrompt& Other) { return Other.Player.Get() == Player; });
	if (!Found)
	{
		Found = &AgainPrompts.AddDefaulted_GetRef();
		Found->Player = Player;
	}
	if (Found->Text != Text)
	{
		Found->Text = Text;
		ForceNetUpdate();
	}
}

FString AInteractiveSpot::GetPrompt() const
{
	if (IsExplanation())
	{
		return Prompt.RightChop(1);
	}
	return bAlternating ? FString() : Prompt;
}

FString AInteractiveSpot::GetActionPrompt(EActionKey Key) const
{
	if (bAlternating)
	{
		return Key != EActionKey::Again && !Prompt.IsEmpty() ? TEXT("Scrub") : TEXT("");
	}

	const int32 Index = static_cast<int32>(Key);
	if (Key != EActionKey::Again || !ActionPrompts[Index].IsEmpty())
	{
		return ActionPrompts[Index];
	}

	// Depends on the player of this machine
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APlayerState* LocalPlayer = PlayerController ? PlayerController->PlayerState.Get() : nullptr;
	const FPersonalPrompt* Found = AgainPrompts.FindByPredicate([LocalPlayer](const FPersonalPrompt& Other) { return LocalPlayer && Other.Player.Get() == LocalPlayer; });
	return Found ? Found->Text : FString();
}

bool AInteractiveSpot::IsUsable() const
{
	if (!Prompt.IsEmpty() && !IsExplanation())
	{
		return true;
	}
	for (int32 Index = 0; Index < static_cast<int32>(EActionKey::Count); ++Index)
	{
		if (!GetActionPrompt(static_cast<EActionKey>(Index)).IsEmpty())
		{
			return true;
		}
	}
	return false;
}

void AInteractiveSpot::Interact_Implementation(APawn* InstigatorPawn)
{
	if (HasAuthority() && !bAlternating && !Prompt.IsEmpty())
	{
		OnUsed.Broadcast(this, InstigatorPawn);
	}
}

void AInteractiveSpot::UseAction(EActionKey Key, APawn* InstigatorPawn)
{
	if (!HasAuthority() || Key == EActionKey::Count)
	{
		return;
	}

	if (bAlternating)
	{
		// The wrong button does nothing
		if (Key != EActionKey::Again && !Prompt.IsEmpty() && (Key == EActionKey::Secondary) == bSecondKeyNext)
		{
			bSecondKeyNext = !bSecondKeyNext;
			ForceNetUpdate();
			OnUsed.Broadcast(this, InstigatorPawn);
		}
	}
	else if (bBetting && Key != EActionKey::Again)
	{
		OnBet.Broadcast(this, InstigatorPawn, Key == EActionKey::Primary ? BetStep : 0);
	}
	else
	{
		OnAction.Broadcast(this, InstigatorPawn, Key);
	}
}

void AInteractiveSpot::SetBetting(bool bNewBetting)
{
	if (HasAuthority())
	{
		bBetting = bNewBetting;
	}
}

void AInteractiveSpot::SetQuiet()
{
	if (HasAuthority())
	{
		bQuiet = true;
	}
}

void AInteractiveSpot::SetBoard(const FVector& Place, double Yaw, float LetterSize)
{
	if (HasAuthority() && GetOwner())
	{
		BoardLocation = GetOwner()->GetActorTransform().TransformPosition(Place);
		BoardYaw = static_cast<float>(GetOwner()->GetActorRotation().Yaw + Yaw);
		BoardLetterSize = LetterSize;
		ForceNetUpdate();
	}
}

void AInteractiveSpot::ShowBoard(const FString& Text)
{
	if (Text.IsEmpty())
	{
		if (Board)
		{
			Board->SetHiddenInGame(true);
		}
		return;
	}

	if (!Board)
	{
		Board = NewObject<UPaintedTextComponent>(this);
		Board->SetupAttachment(Box);
		Board->SetStyle(BoardLetterSize);
		Board->RegisterComponent();
	}
	Board->SetHiddenInGame(false);
	Board->SetText(Text);
	Board->SetWorldLocationAndRotation(BoardLocation + FVector(0.0, 0.0, Board->GetPaintedHeight() * 0.5), FRotator(0.0, BoardYaw, 0.0));
}

void AInteractiveSpot::SetAlternating()
{
	if (HasAuthority())
	{
		bAlternating = true;
	}
}

void AInteractiveSpot::OnRep_Size()
{
	Box->SetBoxExtent(Size * 0.5);
}
