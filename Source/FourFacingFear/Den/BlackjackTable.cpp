// Four Facing Fear

#include "BlackjackTable.h"
#include "Boar.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerState.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace FourFacingFearBlackjack
{
	/** Same places as in the mesh of the table */
	const FVector CircleLocation(-22.0, -42.0, 85.5);
	const FVector ShoeLocation(0.0, 66.0, 89.0);

	const FVector PlayerHand(-20.0, 12.0, 85.4);
	const FVector BoarHand(5.0, 4.0, 85.4);
	constexpr double CardSpacing = 7.0;

	/** Width of each hand after a split, and what is left between two hands */
	constexpr double HandWidths[] = { 80.0, 34.0, 27.0, 23.0 };
	constexpr double CardWidth = 12.0;

	constexpr float DealInterval = 0.45f;
	constexpr float BoarInterval = 1.1f;
	constexpr float ResultDelay = 0.9f;
	constexpr float OverDuration = 3.4f;
	constexpr int32 BoarStop = 17;

	/** Animation of a card: goes to its place, then turns over */
	constexpr float MoveSpeed = 13.0f;
	constexpr float TurnDelay = 0.18f;
	constexpr float TurnDuration = 0.22f;

	/** Row of the back in the picture, after the four suits */
	constexpr float BackRow = 4.0f;

	template <int32 Num>
	const TCHAR* Pick(const TCHAR* const (&Lines)[Num])
	{
		return Lines[FMath::RandHelper(Num)];
	}
}

ABlackjackTable::ABlackjackTable()
{
	PrimaryActorTick.bCanEverTick = true;

	AddMesh(TEXT("Table"), TEXT("BlackjackTable"));
	AddBetCircle(FourFacingFearBlackjack::CircleLocation);

	for (int32 Index = 0; Index < NumCards; ++Index)
	{
		UStaticMeshComponent* Card = AddMesh(*FString::Printf(TEXT("Card%d"), Index), TEXT("Card"));
		Card->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Card->SetCastShadow(false);
		Card->SetVisibility(false);
		CardMeshes.Add(Card);
	}

	Sign = AddText(TEXT("Sign"), FVector(29.0, 0.0, 112.0), FRotator(0.0, 180.0, 0.0), 7.5f);
	Sign->SetTextRenderColor(FColor(255, 190, 90));

	// The lamps of the den are too far
	UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(DenRoot);
	Lamp->SetRelativeLocation(FVector(-15.0, 0.0, 215.0));
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->IntensityUnits = ELightUnits::Candelas;
	Lamp->SetIntensity(3.0f);
	Lamp->SetAttenuationRadius(420.0f);
	Lamp->SetLightColor(FLinearColor(1.0f, 0.66f, 0.36f));
	Lamp->SetCastShadows(false);
}

void ABlackjackTable::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABlackjackTable, State);
	DOREPLIFETIME(ABlackjackTable, Hands);
	DOREPLIFETIME(ABlackjackTable, ActiveHand);
	DOREPLIFETIME(ABlackjackTable, BoarCards);
	DOREPLIFETIME(ABlackjackTable, bSecondHidden);
}

void ABlackjackTable::BeginPlay()
{
	Super::BeginPlay();

	for (UStaticMeshComponent* Card : CardMeshes)
	{
		CardMaterials.Add(Card->CreateDynamicMaterialInstance(0));
	}
	CardAges.Init(-1.0f, NumCards);
	CardLocations.Init(FVector::ZeroVector, NumCards);
	CardsInPlay.Init(false, NumCards);
	UpdateSign();

	if (HasAuthority())
	{
		SpawnBetSpot(TEXT("Blackjack bet"));
		MainSpot = AInteractiveSpot::SpawnOn(this, FVector(-10.0, 18.0, 88.0), FVector(46.0, 84.0, 10.0), FString());
		MainSpot->OnUsed.AddUObject(this, &ABlackjackTable::HandleMain);
		MainSpot->OnSecondUsed.AddUObject(this, &ABlackjackTable::HandleStand);
		MainSpot->OnGrabUsed.AddUObject(this, &ABlackjackTable::HandleDouble);
		MainSpot->OnTakeBackUsed.AddUObject(this, &ABlackjackTable::HandleSplit);
		RefreshPrompts();
	}
}

int32 ABlackjackTable::GetTotal(const TArray<uint8>& Cards)
{
	int32 Total = 0;
	bool bAce = false;
	for (const uint8 Card : Cards)
	{
		const int32 Value = Card % 13 + 1;
		Total += FMath::Min(Value, 10);
		bAce |= Value == 1;
	}
	return bAce && Total <= 11 ? Total + 10 : Total;
}

void ABlackjackTable::RefreshPrompts()
{
	Super::RefreshPrompts();

	const bool bTurn = State == EBlackjackState::PlayerTurn;
	MainSpot->SetSecondPrompt(bTurn ? TEXT("Stop") : TEXT(""));
	const int32 HandBet = bTurn && Hands.IsValidIndex(ActiveHand) ? Hands[ActiveHand].Bet : 0;
	MainSpot->SetExtraPrompts(bTurn && CanDouble() ? FString::Printf(TEXT("Double (+%d)"), HandBet) : FString(),
		bTurn && CanSplit() ? FString::Printf(TEXT("Split (+%d)"), HandBet) : FString());
	if (bTurn)
	{
		MainSpot->SetPrompt(TEXT("Card"));
	}
	else if (IsPlaying())
	{
		MainSpot->SetPrompt(FString());
	}
	else
	{
		MainSpot->SetPrompt(Bet > 0 ? FString::Printf(TEXT("Play blackjack for %d"), Bet) : FString(TEXT("!Bet in the black circle first")));
	}
}

void ABlackjackTable::SetState(EBlackjackState NewState)
{
	State = NewState;
	StateAge = 0.0f;
	RefreshPrompts();
	ForceNetUpdate();
}

void ABlackjackTable::DrawCard(TArray<uint8>& Cards)
{
	if (!Deck.IsEmpty())
	{
		Cards.Add(Deck.Pop());
		ForceNetUpdate();
	}
}

void ABlackjackTable::HandleMain(AInteractiveSpot* Spot, APawn* Player)
{
	if (State == EBlackjackState::PlayerTurn)
	{
		if (CanChoose(Player))
		{
			DrawCard(Hands[ActiveHand].Cards);
			PlayNextHand();
		}
		return;
	}

	if (!CanStart(Player))
	{
		return;
	}

	// A new deck every time
	Deck.Reset();
	for (int32 Card = 0; Card < NumCards; ++Card)
	{
		Deck.Add(static_cast<uint8>(Card));
	}
	for (int32 Index = Deck.Num() - 1; Index > 0; --Index)
	{
		Deck.Swap(Index, FMath::RandRange(0, Index));
	}

	Hands.Reset();
	Hands.AddDefaulted_GetRef().Bet = Bet;
	ActiveHand = 0;
	BoarCards.Reset();
	bSecondHidden = true;
	TimeToNextCard = 0.2f;
	SetState(EBlackjackState::Deal);

	if (ABoar* Boar = Find<ABoar>(GetWorld()))
	{
		const TCHAR* const Lines[] = { TEXT("The house always wins. I am the house."), TEXT("Do not look at the cards like that. They are shy."), TEXT("I ate a card this morning. Guess which one.") };
		Boar->React(EBoarEmote::Grunt, FourFacingFearBlackjack::Pick(Lines));
	}
}

bool ABlackjackTable::CanChoose(const APawn* Player) const
{
	if (State != EBlackjackState::PlayerTurn || !Hands.IsValidIndex(ActiveHand))
	{
		return false;
	}
	if (Player != GetBetOwner())
	{
		Warn(Player, TEXT("THIS IS NOT YOUR GAME."));
		return false;
	}
	return true;
}

bool ABlackjackTable::CanDouble() const
{
	return Hands.IsValidIndex(ActiveHand) && Hands[ActiveHand].Cards.Num() == 2;
}

bool ABlackjackTable::CanSplit() const
{
	if (!Hands.IsValidIndex(ActiveHand) || Hands.Num() >= MaxHands || Hands[ActiveHand].Cards.Num() != 2)
	{
		return false;
	}

	// A king and a ten are worth the same
	const TArray<uint8>& Cards = Hands[ActiveHand].Cards;
	return FMath::Min(Cards[0] % 13, 9) == FMath::Min(Cards[1] % 13, 9);
}

bool ABlackjackTable::IsNatural(const FBlackjackHand& Hand) const
{
	return Hands.Num() == 1 && Hand.Cards.Num() == 2 && GetTotal(Hand.Cards) == 21;
}

void ABlackjackTable::HandleStand(AInteractiveSpot* Spot, APawn* Player)
{
	if (CanChoose(Player))
	{
		Hands[ActiveHand].bDone = true;
		PlayNextHand();
	}
}

void ABlackjackTable::HandleDouble(AInteractiveSpot* Spot, APawn* Player)
{
	if (CanChoose(Player) && CanDouble() && RaiseBet(Hands[ActiveHand].Bet))
	{
		FBlackjackHand& Hand = Hands[ActiveHand];
		Hand.Bet *= 2;
		Hand.bDoubled = true;
		Hand.bDone = true;
		DrawCard(Hand.Cards);
		PlayNextHand();
	}
}

void ABlackjackTable::HandleSplit(AInteractiveSpot* Spot, APawn* Player)
{
	if (!CanChoose(Player) || !CanSplit() || !RaiseBet(Hands[ActiveHand].Bet))
	{
		return;
	}

	FBlackjackHand& Hand = Hands[ActiveHand];
	FBlackjackHand NewHand;
	NewHand.Bet = Hand.Bet;
	NewHand.Cards.Add(Hand.Cards.Pop());

	// Two aces only get one card each
	const bool bAces = Hand.Cards[0] % 13 == 0;
	Hand.bDone = bAces;
	NewHand.bDone = bAces;
	DrawCard(Hand.Cards);
	DrawCard(NewHand.Cards);
	Hands.Insert(NewHand, ActiveHand + 1);
	PlayNextHand();
}

void ABlackjackTable::PlayNextHand()
{
	StateAge = 0.0f;
	while (Hands.IsValidIndex(ActiveHand) && (Hands[ActiveHand].bDone || GetTotal(Hands[ActiveHand].Cards) >= 21))
	{
		++ActiveHand;
	}

	if (Hands.IsValidIndex(ActiveHand))
	{
		RefreshPrompts();
		ForceNetUpdate();
	}
	else
	{
		StartBoarTurn();
	}
}

void ABlackjackTable::StartBoarTurn()
{
	SetState(EBlackjackState::BoarTurn);
	TimeToNextCard = FourFacingFearBlackjack::ResultDelay;
}

void ABlackjackTable::UpdateGame()
{
	if (!IsPlaying())
	{
		return;
	}

	// The player has left the game, or the others came to save them
	if (!IsOwnerHere())
	{
		FinishBet(State == EBlackjackState::Over ? 0 : Bet);
		Hands.Reset();
		BoarCards.Reset();
		SetState(EBlackjackState::Idle);
		return;
	}

	switch (State)
	{
	case EBlackjackState::Deal:
		if (TimeToNextCard > 0.0f)
		{
			break;
		}
		TimeToNextCard = FourFacingFearBlackjack::DealInterval;

		if (BoarCards.Num() < 2)
		{
			DrawCard(Hands[0].Cards.Num() > BoarCards.Num() ? BoarCards : Hands[0].Cards);
		}
		else if (GetTotal(Hands[0].Cards) == 21 || GetTotal(BoarCards) == 21)
		{
			// The boar looks at his cards first: nobody doubles against a blackjack
			StartBoarTurn();
		}
		else
		{
			SetState(EBlackjackState::PlayerTurn);
		}
		break;

	case EBlackjackState::PlayerTurn:
		if (StateAge >= TurnTimeout)
		{
			StartBoarTurn();
		}
		break;

	case EBlackjackState::BoarTurn:
	{
		if (TimeToNextCard > 0.0f)
		{
			break;
		}
		TimeToNextCard = FourFacingFearBlackjack::BoarInterval;

		// Nothing more to draw if every hand is already lost, or won with the first two cards
		bool bDecided = true;
		for (const FBlackjackHand& Hand : Hands)
		{
			bDecided &= GetTotal(Hand.Cards) > 21 || IsNatural(Hand);
		}
		if (bSecondHidden)
		{
			bSecondHidden = false;
			ForceNetUpdate();
		}
		else if (!bDecided && GetTotal(BoarCards) < FourFacingFearBlackjack::BoarStop)
		{
			DrawCard(BoarCards);
		}
		else
		{
			Finish();
		}
		break;
	}

	case EBlackjackState::Over:
		if (StateAge >= FourFacingFearBlackjack::OverDuration)
		{
			Hands.Reset();
			BoarCards.Reset();
			SetState(EBlackjackState::Idle);
		}
		break;

	default:
		break;
	}
}

void ABlackjackTable::Finish()
{
	using namespace FourFacingFearBlackjack;

	const int32 BoarTotal = GetTotal(BoarCards);
	const bool bBoarNatural = BoarTotal == 21 && BoarCards.Num() == 2;
	const bool bPlayerNatural = IsNatural(Hands[0]);

	int32 Payment = 0;
	bool bAllBust = true;
	FString Totals;
	for (const FBlackjackHand& Hand : Hands)
	{
		const int32 Total = GetTotal(Hand.Cards);
		Totals += (Totals.IsEmpty() ? TEXT("") : TEXT(" / ")) + FString::FromInt(Total);
		if (Total > 21)
		{
			continue;
		}

		bAllBust = false;
		if (bPlayerNatural && !bBoarNatural)
		{
			// Twice the bet instead of once
			Payment += Hand.Bet * 3;
		}
		else if (BoarTotal > 21 || Total > BoarTotal)
		{
			Payment += Hand.Bet * 2;
		}
		else if (Total == BoarTotal && bPlayerNatural == bBoarNatural)
		{
			Payment += Hand.Bet;
		}
	}

	EBoarEmote Emote = EBoarEmote::Laugh;
	const TCHAR* Line = nullptr;
	const int32 Gain = Payment - Bet;
	const FString Scores = bAllBust ? FString::Printf(TEXT("%s: TOO MUCH."), *Totals) : FString::Printf(TEXT("%s AGAINST %d."), *Totals, BoarTotal);

	if (Gain > 0 && bPlayerNatural)
	{
		Emote = EBoarEmote::Angry;
		Line = TEXT("BLACKJACK?! Show me your sleeves!");
		TellResult(FString::Printf(TEXT("BLACKJACK! YOU WIN %d COINS!"), Gain), true);
	}
	else if (Gain > 0)
	{
		const TCHAR* const Lines[] = { TEXT("These cards are broken."), TEXT("I let you win. Out of pity."), TEXT("Who shuffled this? Oh. Me.") };
		Emote = EBoarEmote::Grunt;
		Line = Pick(Lines);
		TellResult(FString::Printf(TEXT("%s YOU WIN %d COINS!"), *Scores, Gain), true);
	}
	else if (Gain == 0)
	{
		Emote = EBoarEmote::Grunt;
		Line = TEXT("A draw. How boring. Again!");
		Warn(GetBetOwner(), Scores + TEXT(" YOU GET YOUR CHIPS BACK."));
	}
	else if (bAllBust)
	{
		const TCHAR* const Lines[] = { TEXT("Greedy little thing. I like that."), TEXT("Too much! Story of my life."), TEXT("You can count, right?") };
		Line = Pick(Lines);
		TellResult(FString::Printf(TEXT("%s YOU LOSE %d COINS."), *Scores, -Gain), false);
	}
	else
	{
		const TCHAR* const Lines[] = { TEXT("Read them and weep. If you can read."), TEXT("Your chips are happier with me."), TEXT("Again? Please say again.") };
		Line = Pick(Lines);
		TellResult(FString::Printf(TEXT("%s YOU LOSE %d COINS."), *Scores, -Gain), false);
	}

	if (ABoar* Boar = Find<ABoar>(GetWorld()))
	{
		Boar->React(Emote, Line);
	}

	// Still needed to know when the player leaves
	AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(GetBetOwner());
	if (PlayerInfo && Payment > 0)
	{
		PlayerInfo->AddMoney(Payment);
	}
	SetState(EBlackjackState::Over);
	ClearChips();
}

void ABlackjackTable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	StateAge += DeltaSeconds;
	TimeToNextCard -= DeltaSeconds;
	if (HasAuthority())
	{
		UpdateGame();
	}
	UpdateCards(DeltaSeconds);
	UpdateSign();
}

void ABlackjackTable::PlaceCard(int32 Card, const FVector& Target, const FQuat& Turned, bool bFaceDown, float DeltaSeconds)
{
	using namespace FourFacingFearBlackjack;

	if (!CardMeshes.IsValidIndex(Card))
	{
		return;
	}

	// Comes out of the box. After a split, only slides to its new place
	UStaticMeshComponent* Mesh = CardMeshes[Card];
	if (CardAges[Card] < 0.0f)
	{
		CardAges[Card] = 0.0f;
		CardLocations[Card] = ShoeLocation;
		Mesh->SetVisibility(true);
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Card"), GetActorTransform().TransformPosition(ShoeLocation), 0.8f);
	}
	CardsInPlay[Card] = true;
	CardAges[Card] += DeltaSeconds;
	CardLocations[Card] = FMath::VInterpTo(CardLocations[Card], Target, DeltaSeconds, MoveSpeed);

	// Shows its back, then its face
	const bool bSecond = BoarCards.IsValidIndex(1) && BoarCards[1] == Card;
	const float TurnAge = bFaceDown ? 0.0f : (bSecond ? RevealAge : CardAges[Card] - TurnDelay);
	const float Turn = FMath::Clamp(TurnAge / TurnDuration, 0.0f, 1.0f);
	const bool bFace = Turn > 0.5f;
	if (UMaterialInstanceDynamic* Material = CardMaterials[Card])
	{
		Material->SetScalarParameterValue(TEXT("Column"), bFace ? static_cast<float>(Card % 13) : 0.0f);
		Material->SetScalarParameterValue(TEXT("Row"), bFace ? static_cast<float>(Card / 13) : BackRow);
	}

	// Flat, read by the player
	const FQuat Flat = FRotationMatrix::MakeFromXZ(FVector::UpVector, FVector::ForwardVector).ToQuat();
	const FQuat Crooked(FVector::UpVector, FMath::DegreesToRadians((Card * 37 % 7 - 3) * 0.8));
	const FVector Hop(0.0, 0.0, 5.0 * FMath::Sin(Turn * UE_PI));
	Mesh->SetRelativeLocationAndRotation(CardLocations[Card] + Hop, Crooked * Turned * Flat);
	Mesh->SetRelativeScale3D(FVector(1.0, FMath::Max(0.03f, FMath::Abs(1.0f - 2.0f * Turn)), 1.0));
}

void ABlackjackTable::UpdateCards(float DeltaSeconds)
{
	using namespace FourFacingFearBlackjack;

	RevealAge = bSecondHidden ? 0.0f : RevealAge + DeltaSeconds;
	for (bool& bInPlay : CardsInPlay)
	{
		bInPlay = false;
	}

	const FQuat Across(FVector::UpVector, UE_DOUBLE_HALF_PI);
	const int32 NumHands = FMath::Min(Hands.Num(), MaxHands);
	for (int32 HandIndex = 0; HandIndex < NumHands; ++HandIndex)
	{
		// The more cards, the closer they are
		const FBlackjackHand& Hand = Hands[HandIndex];
		const int32 Num = Hand.Cards.Num();
		const double Width = HandWidths[NumHands - 1];
		const double Spacing = FMath::Min(CardSpacing, (Width - CardWidth) / FMath::Max(1, Num - 1));
		const bool bActive = NumHands > 1 && State == EBlackjackState::PlayerTurn && HandIndex == ActiveHand;
		const FVector Center = PlayerHand + FVector(0.0, (HandIndex - (NumHands - 1) * 0.5) * Width, bActive ? 2.5 : 0.0);
		for (int32 Place = 0; Place < Num; ++Place)
		{
			const bool bAcross = Hand.bDoubled && Place == 2;
			PlaceCard(Hand.Cards[Place], Center + FVector(0.0, (Place - (Num - 1) * 0.5) * Spacing, 0.12 * Place), bAcross ? Across : FQuat::Identity, false, DeltaSeconds);
		}
	}

	for (int32 Place = 0; Place < BoarCards.Num(); ++Place)
	{
		const FVector Target = BoarHand + FVector(0.0, (Place - (BoarCards.Num() - 1) * 0.5) * CardSpacing, 0.12 * Place);
		PlaceCard(BoarCards[Place], Target, FQuat::Identity, Place == 1 && bSecondHidden, DeltaSeconds);
	}

	for (int32 Card = 0; Card < NumCards; ++Card)
	{
		if (!CardsInPlay[Card] && CardAges[Card] >= 0.0f)
		{
			CardAges[Card] = -1.0f;
			CardMeshes[Card]->SetVisibility(false);
		}
	}
}

void ABlackjackTable::UpdateSign()
{
	FString NewText = TEXT("BLACKJACK");
	if (IsPlaying() && !Hands.IsEmpty() && !Hands[0].Cards.IsEmpty())
	{
		FString BoarText = TEXT("?");
		if (!BoarCards.IsEmpty())
		{
			const TArray<uint8> FirstCard = { BoarCards[0] };
			BoarText = bSecondHidden ? FString::Printf(TEXT("%d + ?"), GetTotal(FirstCard)) : FString::FromInt(GetTotal(BoarCards));
		}

		// The hand to play is between brackets
		FString PlayerText;
		for (int32 Index = 0; Index < Hands.Num(); ++Index)
		{
			const bool bActive = Hands.Num() > 1 && State == EBlackjackState::PlayerTurn && Index == ActiveHand;
			const int32 Total = GetTotal(Hands[Index].Cards);
			PlayerText += bActive ? FString::Printf(TEXT("  [ %d ]"), Total) : FString::Printf(TEXT("  %d"), Total);
		}
		NewText = FString::Printf(TEXT("BOAR  %s<br>YOU%s"), *BoarText, *PlayerText);
	}
	if (NewText != SignText)
	{
		SignText = NewText;
		Sign->SetText(FText::FromString(NewText));
	}
}
