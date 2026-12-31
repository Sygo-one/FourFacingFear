// Four Facing Fear

#include "BetGame.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Net/UnrealNetwork.h"

void ABetGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABetGame, Bet);
}

void ABetGame::AddBetCircle(const FVector& Location)
{
	BetLocation = Location;
	BetPile = AddChipPile(TEXT("BetPile"), Location);
}

void ABetGame::SpawnBetSpot(const FString& GameName, const FVector& Location, const FVector& Size)
{
	Name = GameName;
	BetSpot = AInteractiveSpot::SpawnOn(this, Location, Size, FString());
	BetSpot->SetBetting();
	BetSpot->OnBet.AddUObject(this, &ABetGame::HandleBet);
	BetSpot->OnUsed.AddUObject(this, &ABetGame::HandlePlay);
	BetSpot->OnAction.AddUObject(this, &ABetGame::HandleAction);
}

void ABetGame::RefreshPrompts()
{
	const bool bFree = !IsPlaying();
	const bool bHasBet = bFree && Bet > 0;
	BetSpot->SetBetting(bFree);
	BetSpot->SetTitle(bHasBet ? FString::Printf(TEXT("%s  -  BET %d"), *Name, Bet) : (bFree ? Name : FString()));
	BetSpot->SetPrompt(bHasBet ? TEXT("PLAY") : TEXT(""));
	BetSpot->SetActionPrompt(EActionKey::Primary, bFree ? TEXT("+10 (hold for more)") : TEXT(""));
	BetSpot->SetActionPrompt(EActionKey::Secondary, bHasBet ? TEXT("Take back") : TEXT(""));
	BetSpot->SetActionPrompt(EActionKey::Again, FString());
	for (const TPair<TWeakObjectPtr<APlayerState>, int32>& LastBet : LastBets)
	{
		BetSpot->SetAgainPrompt(LastBet.Key.Get(), bFree && Bet <= 0 ? FString::Printf(TEXT("Bet %d again and play"), LastBet.Value) : FString());
	}
}

void ABetGame::HandleAction(AInteractiveSpot* Spot, APawn* Player, EActionKey Key)
{
	if (Key == EActionKey::Again)
	{
		BetAgain(Player);
	}
}

float ABetGame::PickCountdown(const APawn* Player)
{
	bool bAlreadyKnown = false;
	KnowTheRules.Add(AFourFacingFearPlayerState::Get(Player), &bAlreadyKnown);
	return bAlreadyKnown ? 4.5f : 9.0f;
}

void ABetGame::RememberBet()
{
	if (APlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(BetOwner.Get()))
	{
		LastBets.Add(PlayerInfo, Bet);
	}
}

void ABetGame::BetAgain(APawn* Player)
{
	const int32* LastBet = LastBets.Find(AFourFacingFearPlayerState::Get(Player));
	if (!LastBet || IsPlaying() || Bet > 0)
	{
		return;
	}

	HandleBet(BetSpot, Player, *LastBet);
	if (Bet > 0)
	{
		HandlePlay(BetSpot, Player);
	}
}

void ABetGame::OnRep_Bet()
{
	BetPile.Show(Bet);
	if (Bet > ShownBet)
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Chip"), GetActorTransform().TransformPosition(BetLocation), 0.8f);
	}
	ShownBet = Bet;
}

void ABetGame::HandleBet(AInteractiveSpot* Spot, APawn* Player, int32 Amount)
{
	AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(Player);
	if (IsPlaying() || !Character)
	{
		return;
	}

	if (Bet > 0 && BetOwner != Character)
	{
		Warn(Player, TEXT("SOMEONE IS ALREADY BETTING HERE."));
		return;
	}

	if (Amount == 0)
	{
		FinishBet(Bet);
	}
	else if (Pay(Player, Amount))
	{
		Bet += Amount;
		BetOwner = Character;
		BetAge = 0.0f;
		OnRep_Bet();
		RefreshPrompts();
	}
}

int32 ABetGame::GetChipsOf(const APawn* Player) const
{
	return Player && BetOwner.Get() == Player ? Bet : 0;
}

bool ABetGame::RaiseBet(int32 Amount)
{
	if (!Pay(BetOwner.Get(), Amount))
	{
		return false;
	}
	Bet += Amount;
	OnRep_Bet();
	return true;
}

bool ABetGame::CanStart(APawn* Player) const
{
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Player);
	if (IsPlaying() || !PlayerInfo || PlayerInfo->GetPlace() != EPlayerPlace::Den)
	{
		return false;
	}

	// Somebody else's chips cannot be played
	if (Bet <= 0 || BetOwner.Get() != Player)
	{
		Warn(Player, TEXT("BET FIRST."));
		return false;
	}
	return true;
}

bool ABetGame::IsOwnerHere() const
{
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(BetOwner.Get());
	return PlayerInfo && PlayerInfo->GetPlace() == EPlayerPlace::Den;
}

void ABetGame::FinishBet(int32 Payment)
{
	AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(BetOwner.Get());
	if (PlayerInfo && Payment > 0)
	{
		PlayerInfo->AddMoney(Payment);
	}
	Bet = 0;
	BetOwner = nullptr;
	OnRep_Bet();
	RefreshPrompts();
}

void ABetGame::ClearChips()
{
	Bet = 0;
	OnRep_Bet();
}

void ABetGame::TellResult(const FString& Text, bool bGood) const
{
	if (AFourFacingFearPlayerController* PlayerController = BetOwner.IsValid() ? BetOwner->GetController<AFourFacingFearPlayerController>() : nullptr)
	{
		PlayerController->ClientShowMessage(Text, bGood ? FLinearColor(0.3f, 1.0f, 0.35f) : FLinearColor(1.0f, 0.25f, 0.2f));
		PlayerController->ClientPlaySoundByName(bGood ? TEXT("S_Win") : TEXT("S_Lose"), 0.6f);
	}
}

void ABetGame::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Gives the chips back if their owner has left, or does not play
	if (HasAuthority() && Bet > 0 && !IsPlaying())
	{
		BetAge += DeltaSeconds;
		if (!IsOwnerHere() || BetAge >= BetTimeout)
		{
			FinishBet(Bet);
		}
	}
}
