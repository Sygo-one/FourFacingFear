// Four Facing Fear

#include "RouletteTable.h"
#include "Boar.h"
#include "Components/StaticMeshComponent.h"
#include "UI/PaintedTextComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/Pawn.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace FourFacingFearRoulette
{
	/** Same places as in the mesh of the table */
	const FVector WheelLocation(-65.0, 0.0, 86.0);
	/** Red, black, then green on the right */
	const FVector FieldLocations[] = { FVector(8.0, -14.0, 85.2), FVector(52.0, -14.0, 85.2), FVector(92.0, -14.0, 85.2) };
	const double FieldWidths[] = { 40.0, 40.0, 30.0 };
}

ARouletteTable::ARouletteTable()
{
	PrimaryActorTick.bCanEverTick = true;

	AddMesh(TEXT("Table"), TEXT("Roulette"));
	Wheel = AddMesh(TEXT("Wheel"), TEXT("RouletteWheel"));
	Wheel->SetRelativeLocation(FourFacingFearRoulette::WheelLocation);
	Wheel->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Ball = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ball"));
	Ball->SetupAttachment(DenRoot);
	Ball->SetStaticMesh(SphereMesh.Object);
	Ball->SetRelativeScale3D(FVector(0.044));
	Ball->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	// Flat on the table, read from the +Y side
	for (int32 Color = 0; Color < NumColors; ++Color)
	{
		const FName LabelName(*FString::Printf(TEXT("Price%d"), Color));
		PriceTexts.Add(AddText(LabelName, FourFacingFearRoulette::FieldLocations[Color] + FVector(0.0, 22.0, 0.3), FRotator(90.0, 90.0, 0.0), 12.0f, EPaintedTextStyle::Letters));
		Piles.Add(AddChipPile(FString::Printf(TEXT("Pile%d"), Color), FourFacingFearRoulette::FieldLocations[Color]));
	}

	Totals.Init(0, NumColors);
}

void ARouletteTable::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ARouletteTable, Totals);
}

void ARouletteTable::BeginPlay()
{
	Super::BeginPlay();

	Ball->SetMaterial(0, LoadMaterial(TEXT("White")));
	OnRep_Totals();

	if (HasAuthority())
	{
		for (int32 Color = 0; Color < NumColors; ++Color)
		{
			AInteractiveSpot* Spot = AInteractiveSpot::SpawnOn(this, FourFacingFearRoulette::FieldLocations[Color] + FVector(0.0, 0.0, 3.0), FVector(FourFacingFearRoulette::FieldWidths[Color], 68.0, 8.0), FString());
			Spot->SetBetting();
			Spot->SetBoard(FVector(50.0, -76.0, 98.0), 90.0);
			Spot->OnBet.AddUObject(this, &ARouletteTable::HandleBet);
			Spot->OnUsed.AddUObject(this, &ARouletteTable::HandleSpin);
			Spot->OnAction.AddUObject(this, &ARouletteTable::HandleAction);
			BetSpots.Add(Spot);
		}

		// The wheel itself, away from the fields
		SpinSpot = AInteractiveSpot::SpawnOn(this, FourFacingFearRoulette::WheelLocation + FVector(-4.0, 0.0, 8.0), FVector(94.0, 100.0, 26.0), FString());
		SpinSpot->SetBoard(FVector(-65.0, -76.0, 98.0), 90.0);
		SpinSpot->OnUsed.AddUObject(this, &ARouletteTable::HandleSpin);
		SpinSpot->OnAction.AddUObject(this, &ARouletteTable::HandleAction);
		RefreshBets();
	}
}

int32 ARouletteTable::PickPocket()
{
	const int32 Share = FMath::RandHelper(NumShares);
	return Share == 0 ? 0 : 1 + (Share - 1) / 2;
}

float ARouletteTable::GetPocketYaw(int32 PocketIndex)
{
	// The green pocket is centered on 0
	const float ShareAngle = 360.0f / NumShares;
	return PocketIndex == 0 ? 0.0f : ShareAngle * (0.5f + 2.0f * (PocketIndex - 1) + 1.0f);
}

ERouletteColor ARouletteTable::GetPocketColor(int32 PocketIndex)
{
	if (PocketIndex == 0)
	{
		return ERouletteColor::Green;
	}
	return PocketIndex % 2 == 1 ? ERouletteColor::Red : ERouletteColor::Black;
}

const TCHAR* ARouletteTable::GetColorName(ERouletteColor Color)
{
	switch (Color)
	{
	case ERouletteColor::Red:
		return TEXT("RED");
	case ERouletteColor::Green:
		return TEXT("GREEN");
	default:
		return TEXT("BLACK");
	}
}

int32 ARouletteTable::GetPayout(ERouletteColor Color)
{
	return Color == ERouletteColor::Green ? 35 : 2;
}

void ARouletteTable::HandleBet(AInteractiveSpot* Spot, APawn* Player, int32 Amount)
{
	const int32 ColorIndex = BetSpots.IndexOfByKey(Spot);
	AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Player);
	if (bSpinning || !State || ColorIndex == INDEX_NONE)
	{
		return;
	}

	const ERouletteColor Color = static_cast<ERouletteColor>(ColorIndex);
	const int32 BetIndex = Bets.IndexOfByPredicate([State](const FRouletteBet& Other) { return Other.Player == State; });

	if (Amount == 0)
	{
		if (BetIndex != INDEX_NONE)
		{
			MulticastChip(static_cast<int32>(Bets[BetIndex].Color));
			Refund(BetIndex);
			RefreshBets();
		}
		return;
	}

	if (BetIndex != INDEX_NONE && Bets[BetIndex].Color != Color)
	{
		Warn(Player, TEXT("ONLY ONE COLOR. TAKE YOUR CHIPS BACK FIRST."));
		return;
	}
	if (!Pay(Player, Amount))
	{
		return;
	}
	MulticastChip(ColorIndex);

	FRouletteBet& Bet = BetIndex == INDEX_NONE ? Bets.AddDefaulted_GetRef() : Bets[BetIndex];
	Bet.Player = State;
	Bet.Color = Color;
	Bet.Amount += Amount;
	RefreshBets();
}

int32 ARouletteTable::GetChipsOf(const APawn* Player) const
{
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Player);
	const FRouletteBet* Found = Bets.FindByPredicate([PlayerInfo](const FRouletteBet& Other) { return Other.Player.Get() == PlayerInfo; });
	return PlayerInfo && Found ? Found->Amount : 0;
}

void ARouletteTable::Refund(int32 BetIndex)
{
	if (AFourFacingFearPlayerState* State = Bets[BetIndex].Player.Get())
	{
		State->AddMoney(Bets[BetIndex].Amount);
	}
	Bets.RemoveAt(BetIndex);
}

void ARouletteTable::MulticastChip_Implementation(int32 ColorIndex)
{
	AHouseAmbience::PlayWorldSound(this, TEXT("S_Chip"), PriceTexts[ColorIndex]->GetComponentLocation(), 0.8f);
}

void ARouletteTable::RefundMissingPlayers()
{
	if (bSpinning)
	{
		return;
	}

	const int32 NumBets = Bets.Num();
	for (int32 Index = Bets.Num() - 1; Index >= 0; --Index)
	{
		const AFourFacingFearPlayerState* State = Bets[Index].Player.Get();
		if (!State || State->GetPlace() != EPlayerPlace::Den)
		{
			Refund(Index);
		}
	}

	if (Bets.Num() != NumBets)
	{
		RefreshBets();
	}
}

void ARouletteTable::RefreshBets()
{
	Totals.Init(0, NumColors);
	for (const FRouletteBet& Bet : Bets)
	{
		Totals[static_cast<int32>(Bet.Color)] += Bet.Amount;
	}
	OnRep_Totals();
	ForceNetUpdate();

	for (int32 Index = 0; Index < BetSpots.Num(); ++Index)
	{
		const ERouletteColor Color = static_cast<ERouletteColor>(Index);
		AInteractiveSpot* Spot = BetSpots[Index];
		Spot->SetTitle(bSpinning ? FString() : FString::Printf(TEXT("%s  -  PAYS x%d"), GetColorName(Color), GetPayout(Color)));
		Spot->SetPrompt(!bSpinning && !Bets.IsEmpty() ? TEXT("SPIN") : TEXT(""));
		Spot->SetBetting(!bSpinning);
		Spot->SetActionPrompt(EActionKey::Primary, bSpinning ? TEXT("") : TEXT("+10 (hold for more)"));
		Spot->SetActionPrompt(EActionKey::Secondary, !bSpinning && !Bets.IsEmpty() ? TEXT("Take back") : TEXT(""));
	}
	if (SpinSpot)
	{
		SpinSpot->SetPrompt(bSpinning ? FString() : FString(Bets.IsEmpty() ? TEXT("!Bet on a color first") : TEXT("SPIN")));
	}

	// Each player only sees their own
	for (const FRouletteBet& LastBet : LastBets)
	{
		const bool bHasBet = Bets.ContainsByPredicate([&LastBet](const FRouletteBet& Other) { return Other.Player == LastBet.Player; });
		const FString Text = bSpinning || bHasBet ? FString() : FString::Printf(TEXT("%d on %s again, and spin"), LastBet.Amount, GetColorName(LastBet.Color));
		for (AInteractiveSpot* Spot : BetSpots)
		{
			Spot->SetAgainPrompt(LastBet.Player.Get(), Text);
		}
		if (SpinSpot)
		{
			SpinSpot->SetAgainPrompt(LastBet.Player.Get(), Text);
		}
	}
}

void ARouletteTable::OnRep_Totals()
{
	for (int32 Index = 0; Index < PriceTexts.Num(); ++Index)
	{
		const ERouletteColor Color = static_cast<ERouletteColor>(Index);
		const int32 Total = Totals.IsValidIndex(Index) ? Totals[Index] : 0;
		PriceTexts[Index]->SetText(Total > 0 ? FString::FromInt(Total) : FString::Printf(TEXT("x%d"), GetPayout(Color)));
		Piles[Index].Show(Total);
	}
}

void ARouletteTable::HandleAction(AInteractiveSpot* Spot, APawn* Player, EActionKey Key)
{
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Player);
	const auto IsMine = [PlayerInfo](const FRouletteBet& Other) { return Other.Player.Get() == PlayerInfo; };
	const FRouletteBet* LastBet = PlayerInfo ? LastBets.FindByPredicate(IsMine) : nullptr;
	if (Key != EActionKey::Again || bSpinning || !LastBet || Bets.ContainsByPredicate(IsMine))
	{
		return;
	}

	HandleBet(BetSpots[static_cast<int32>(LastBet->Color)], Player, LastBet->Amount);
	if (Bets.ContainsByPredicate(IsMine))
	{
		HandleSpin(Spot, Player);
	}
}

void ARouletteTable::HandleSpin(AInteractiveSpot* Spot, APawn* Player)
{
	if (bSpinning || Bets.IsEmpty())
	{
		return;
	}

	for (const FRouletteBet& Bet : Bets)
	{
		LastBets.RemoveAll([&Bet](const FRouletteBet& Other) { return Other.Player == Bet.Player; });
		LastBets.Add(Bet);
	}

	bSpinning = true;
	RefreshBets();
	MulticastSpin(PickPocket());
	GetWorldTimerManager().SetTimer(SpinTimerHandle, this, &ARouletteTable::FinishSpin, SpinDuration + 0.3f, false);
}

void ARouletteTable::MulticastSpin_Implementation(int32 NewPocket)
{
	Pocket = NewPocket;
	SpinTime = 0.0f;
	AHouseAmbience::PlayWorldSound(this, TEXT("S_RouletteSpin"), Wheel->GetComponentLocation());
}

void ARouletteTable::FinishSpin()
{
	const ERouletteColor Color = GetPocketColor(Pocket);

	// Total won or lost by each player
	TMap<AFourFacingFearPlayerState*, int32> Results;
	for (const FRouletteBet& Bet : Bets)
	{
		if (AFourFacingFearPlayerState* State = Bet.Player.Get())
		{
			const int32 Winnings = Bet.Color == Color ? Bet.Amount * GetPayout(Color) : 0;
			State->AddMoney(Winnings);
			Results.FindOrAdd(State) += Winnings - Bet.Amount;
		}
	}

	bool bSomeoneWon = false;
	for (const TPair<AFourFacingFearPlayerState*, int32>& Result : Results)
	{
		const bool bWon = Result.Value > 0;
		bSomeoneWon |= bWon;

		const APawn* Pawn = Result.Key->GetPawn();
		if (AFourFacingFearPlayerController* PlayerController = Pawn ? Pawn->GetController<AFourFacingFearPlayerController>() : nullptr)
		{
			const FString Text = FString::Printf(TEXT("%s! YOU %s %d"), GetColorName(Color), bWon ? TEXT("WIN") : TEXT("LOSE"), FMath::Abs(Result.Value));
			PlayerController->ClientShowMessage(Text, bWon ? FLinearColor(0.3f, 1.0f, 0.35f) : FLinearColor(1.0f, 0.25f, 0.2f));
			PlayerController->ClientPlaySoundByName(bWon ? TEXT("S_Win") : TEXT("S_Lose"), 0.6f);
		}
	}

	if (ABoar* Boar = Find<ABoar>(GetWorld()))
	{
		const TCHAR* const WinLines[] = { TEXT("Hmpf. Beginner's luck."), TEXT("Enjoy it while it lasts."), TEXT("Who greased my wheel?!") };
		const TCHAR* const LoseLines[] = { TEXT("The house always wins!"), TEXT("Oh no. So sad. Again?"), TEXT("Thank you for your donation!") };
		const TCHAR* Line = bSomeoneWon ? WinLines[FMath::RandHelper(3)] : LoseLines[FMath::RandHelper(3)];
		Boar->React(bSomeoneWon ? EBoarEmote::Grunt : EBoarEmote::Laugh, Line);
	}

	Bets.Empty();
	bSpinning = false;
	RefreshBets();
}

void ARouletteTable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateWheel(DeltaSeconds);
	if (HasAuthority() && !Bets.IsEmpty())
	{
		RefundMissingPlayers();
	}
}

void ARouletteTable::UpdateWheel(float DeltaSeconds)
{
	SpinTime += DeltaSeconds;
	const float Alpha = FMath::Clamp(SpinTime / SpinDuration, 0.0f, 1.0f);
	const float Remaining = 1.0f - Alpha;

	// Never fully stops
	WheelYaw = FMath::Fmod(WheelYaw + DeltaSeconds * (8.0f + 190.0f * Remaining), 360.0f);
	Wheel->SetRelativeRotation(FRotator(0.0f, WheelYaw, 0.0f));

	// The ball runs the other way, then falls in its pocket and turns with the wheel
	const float PocketYaw = WheelYaw + GetPocketYaw(Pocket);
	const float BallYaw = PocketYaw - 360.0f * 6.0f * FMath::Pow(Remaining, 2.2f);
	const float Fall = FMath::SmoothStep(0.62f, 0.92f, Alpha);
	const float Bounce = Alpha < 1.0f ? FMath::Abs(FMath::Sin(Alpha * 40.0f)) * 3.0f * FMath::SmoothStep(0.6f, 0.7f, Alpha) * Remaining * 2.0f : 0.0f;

	const FVector Offset = FRotator(0.0f, BallYaw, 0.0f).RotateVector(FVector(FMath::Lerp(44.5f, 36.0f, Fall), 0.0, FMath::Lerp(9.5f, 4.2f, Fall) + Bounce));
	Ball->SetRelativeLocation(FourFacingFearRoulette::WheelLocation + Offset);
}
