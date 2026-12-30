// Four Facing Fear

#include "ArmWrestling.h"
#include "Boar.h"
#include "DrinkingDuel.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Net/UnrealNetwork.h"

namespace FourFacingFearWrestling
{
	/** On the table, relative to its center. The player is on the -X side */
	const FVector PlayerElbow(-22.0, 0.0, 90.0);
	const FVector BoarElbow(36.0, 0.0, 91.0);
	const FVector PlayerShoulder(-75.0, 32.0, 128.0);
	const FVector HandPivot(0.0, 0.0, 90.0);
	constexpr double HandRadius = 38.0;
	constexpr float MaxAngle = 75.0f;

	/** Where the player stands */
	const FVector Seat(-85.0, 3.0, 98.0);

	/** Same places as in the mesh of the table */
	const FVector BetLocation(-28.0, -36.0, 85.7);

	/** Difficulty, the same for every bet. Times are in seconds */
	constexpr float PushDuration = 0.74f;
	constexpr float WindowDuration = 0.112f;
	constexpr float ComboChance = 0.4f;
	constexpr float MinPause = 0.12f;
	constexpr float MaxPause = 0.9f;
	constexpr float TiredDuration = 1.15f;
	constexpr float TiredChance = 0.75f;

	/** From 0, the rhythms change the speed of the line a lot, to 1, not at all */
	constexpr float RhythmSmoothing = 0.2f;

	/** What the player loses every second, and what they lose if they do not press when he is tired */
	constexpr float Weight = 0.04f;
	constexpr float TiredWeight = 0.14f;

	/** What each answer does to the balance */
	float GetEffect(EWrestlingAnswer Answer)
	{
		switch (Answer)
		{
		case EWrestlingAnswer::Blocked:
			return 0.18f;
		case EWrestlingAnswer::Missed:
			return -0.36f;
		default:
			return 0.032f;
		}
	}

	void PlaceArm(UStaticMeshComponent* Arm, const FVector& Start, const FVector& End, const FVector& Front)
	{
		Arm->SetRelativeLocationAndRotation(Start, FRotationMatrix::MakeFromZX(End - Start, Front).Rotator());
	}
}

AArmWrestling::AArmWrestling()
{
	PrimaryActorTick.bCanEverTick = true;

	PlayerGrip = AddMesh(TEXT("PlayerGrip"), TEXT("PlayerGrip"));
	PlayerSleeve = AddMesh(TEXT("PlayerSleeve"), TEXT("PlayerSleeve"));
	BoarGrip = AddMesh(TEXT("BoarGrip"), TEXT("BoarGrip"));

	for (UStaticMeshComponent* Arm : { PlayerGrip.Get(), PlayerSleeve.Get(), BoarGrip.Get() })
	{
		Arm->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Arm->SetVisibility(false);
	}

	BetPile = AddChipPile(TEXT("BetPile"), FourFacingFearWrestling::BetLocation);
}

void AArmWrestling::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AArmWrestling, State);
	DOREPLIFETIME(AArmWrestling, Wrestler);
	DOREPLIFETIME(AArmWrestling, Balance);
	DOREPLIFETIME(AArmWrestling, Bet);
}

void AArmWrestling::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		StartSpot = AInteractiveSpot::SpawnOn(this, FVector(-12.0, 0.0, 93.0), FVector(56.0, 42.0, 20.0), FString());
		StartSpot->OnUsed.AddUObject(this, &AArmWrestling::HandleStart);

		// The circle on the left of the player
		BetSpot = AInteractiveSpot::SpawnOn(this, FourFacingFearWrestling::BetLocation + FVector(0.0, 0.0, 4.0), FVector(28.0, 26.0, 12.0), FString());
		BetSpot->SetBetting();
		BetSpot->OnBet.AddUObject(this, &AArmWrestling::HandleBet);
		RefreshPrompts();
	}
}

AArmWrestling* AArmWrestling::GetMatchOf(const APawn* Pawn)
{
	AArmWrestling* Match = Pawn ? Find<AArmWrestling>(Pawn->GetWorld()) : nullptr;
	return Match && Match->State != EWrestlingState::Idle && Match->Wrestler.Get() == Pawn ? Match : nullptr;
}

void AArmWrestling::RefreshPrompts()
{
	const bool bIdle = State == EWrestlingState::Idle;
	if (!bIdle)
	{
		StartSpot->SetPrompt(FString());
		BetSpot->SetPrompt(FString());
		return;
	}

	StartSpot->SetPrompt(Bet > 0
		? FString::Printf(TEXT("Arm wrestle for %d"), Bet)
		: FString(TEXT("!Bet in the black circle first")));
	BetSpot->SetPrompt(TEXT("Arm wrestling bet"));
}

void AArmWrestling::OnRep_Bet()
{
	BetPile.Show(Bet);
	if (Bet > 0 && State == EWrestlingState::Idle)
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Chip"), GetActorTransform().TransformPosition(FourFacingFearWrestling::BetLocation), 0.8f);
	}
}

void AArmWrestling::HandleBet(AInteractiveSpot* Spot, APawn* Player, int32 Amount)
{
	AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(Player);
	if (State != EWrestlingState::Idle || !Character)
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
		RefundBet();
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

int32 AArmWrestling::GetChipsOf(const APawn* Player) const
{
	return Player && BetOwner.Get() == Player ? Bet : 0;
}

void AArmWrestling::RefundBet()
{
	if (AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(BetOwner.Get()))
	{
		PlayerInfo->AddMoney(Bet);
	}
	Bet = 0;
	OnRep_Bet();
	RefreshPrompts();
}

void AArmWrestling::UpdateBet(float DeltaSeconds)
{
	if (Bet <= 0)
	{
		return;
	}

	BetAge += DeltaSeconds;
	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(BetOwner.Get());
	if (!PlayerInfo || PlayerInfo->GetPlace() != EPlayerPlace::Den || BetAge >= BetTimeout)
	{
		RefundBet();
	}
}

void AArmWrestling::HandleStart(AInteractiveSpot* Spot, APawn* Player)
{
	AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(Player);
	AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Player);
	AFourFacingFearPlayerController* PlayerController = Character ? Character->GetController<AFourFacingFearPlayerController>() : nullptr;
	if (State != EWrestlingState::Idle || !PlayerInfo || !PlayerController || PlayerInfo->GetPlace() != EPlayerPlace::Den)
	{
		return;
	}

	// Somebody else's chips cannot be played
	if (Bet <= 0 || BetOwner != Character)
	{
		Warn(Player, TEXT("BET IN THE BLACK CIRCLE FIRST."));
		return;
	}

	const ADrinkingDuel* Duel = Find<ADrinkingDuel>(GetWorld());
	if (Duel && Duel->IsPlaying())
	{
		Warn(Player, TEXT("THE BOAR IS BUSY DRINKING. WAIT."));
		return;
	}

	Wrestler = Character;
	Balance = 0.0f;
	bMoveOpen = false;
	PreviousMove = EBoarMove::None;
	ComboLeft = 0;
	TimeToNextMove = 0.6f;

	// Sits down, looking at both hands
	const FRotator Rotation(0.0, GetActorRotation().Yaw, 0.0);
	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->TeleportTo(GetActorTransform().TransformPosition(FourFacingFearWrestling::Seat), Rotation, false, true);
	PlayerController->ClientSetRotation(FRotator(-17.0, Rotation.Yaw, 0.0));
	PlayerController->ClientIgnoreMoveInput(true);

	SetState(EWrestlingState::Countdown);
	RefreshPrompts();

	if (ABoar* Host = Find<ABoar>(GetWorld()))
	{
		const TCHAR* const Lines[] = { TEXT("Oh? The little one wants to play."), TEXT("Now we are talking. Give me that hand."), TEXT("I will use your arm as a toothpick.") };
		Host->React(EBoarEmote::Laugh, Lines[FMath::RandHelper(3)]);
	}
}

void AArmWrestling::SetState(EWrestlingState NewState)
{
	State = NewState;
	OnRep_State();
	ForceNetUpdate();
}

void AArmWrestling::OnRep_State()
{
	StateAge = 0.0f;
	LastTick = 0;
	Move = EBoarMove::None;
	bAnswered = true;

	if (State == EWrestlingState::Countdown)
	{
		ShownBalance = 0.0f;
		OutcomeAge = 100.0f;
		SilenceAge = 0.0f;
		TimeToNextSound = 3.0f;
	}
}

float AArmWrestling::GetShownProgress(float TimeAlpha) const
{
	const float Alpha = FMath::Clamp(TimeAlpha, 0.0f, 1.0f);
	float Progress = Alpha;

	switch (MoveRhythm)
	{
	case EPushRhythm::Accelerate:
		Progress = FMath::Square(Alpha);
		break;
	case EPushRhythm::Brake:
		Progress = 1.0f - FMath::Square(1.0f - Alpha);
		break;
	case EPushRhythm::Hesitate:
		// Quick start, almost stops, then rushes
		Progress = Alpha < 0.25f ? Alpha * 1.6f : (Alpha < 0.55f ? 0.4f + (Alpha - 0.25f) * 0.1f : 0.43f + (Alpha - 0.55f) / 0.45f * 0.57f);
		break;
	default:
		break;
	}
	Progress = FMath::Lerp(Progress, Alpha, FourFacingFearWrestling::RhythmSmoothing);
	return bMoveReversed ? 1.0f - Progress : Progress;
}

FVector2D AArmWrestling::GetWindow() const
{
	const float First = GetShownProgress(MoveWindow.X);
	const float Second = GetShownProgress(MoveWindow.Y);
	return FVector2D(FMath::Min(First, Second), FMath::Max(First, Second));
}

float AArmWrestling::GetPause()
{
	if (ComboLeft > 0)
	{
		return FMath::FRandRange(0.04f, 0.12f);
	}
	return FMath::FRandRange(FourFacingFearWrestling::MinPause, FourFacingFearWrestling::MaxPause);
}

void AArmWrestling::StartMove()
{
	EBoarMove NewMove = EBoarMove::Push;
	float Duration = FourFacingFearWrestling::PushDuration;

	if (ComboLeft > 0)
	{
		--ComboLeft;
	}
	else if (PreviousMove != EBoarMove::None && FMath::FRand() < FourFacingFearWrestling::ComboChance)
	{
		// Two or three pushes in a row
		ComboLeft = FMath::RandRange(1, 2);
	}
	else if (PreviousMove == EBoarMove::Push && FMath::FRand() < FourFacingFearWrestling::TiredChance)
	{
		NewMove = EBoarMove::Tired;
		Duration = FourFacingFearWrestling::TiredDuration;
	}

	// Two moves are never the same
	Duration *= NewMove == EBoarMove::Tired ? FMath::FRandRange(0.7f, 1.35f) : FMath::FRandRange(0.82f, 1.3f);
	const EPushRhythm Rhythm = static_cast<EPushRhythm>(FMath::RandHelper(static_cast<int32>(EPushRhythm::Count)));
	const bool bReversed = FMath::FRand() < 0.35f;

	// The green zone is always where the line moves, or it would be too small to be seen
	const float WindowSize = FourFacingFearWrestling::WindowDuration / Duration;
	const float FirstStart = Rhythm == EPushRhythm::Hesitate ? 0.58f : 0.38f;
	const float LastStart = Rhythm == EPushRhythm::Brake ? 0.6f : 0.97f - WindowSize;
	const float WindowStart = FMath::FRandRange(FirstStart, FMath::Max(FirstStart, LastStart));

	PreviousMove = NewMove;
	bMoveOpen = true;
	MulticastMove(NewMove, ++LastMoveId, Duration, FVector2D(WindowStart, WindowStart + WindowSize), Rhythm, bReversed);
}

void AArmWrestling::MulticastMove_Implementation(EBoarMove NewMove, int32 NewMoveId, float NewDuration, FVector2D NewWindow, EPushRhythm NewRhythm, bool bNewReversed)
{
	Move = NewMove;
	CurrentMoveId = NewMoveId;
	MoveDuration = NewDuration;
	MoveWindow = NewWindow;
	MoveRhythm = NewRhythm;
	bMoveReversed = bNewReversed;
	MoveAge = 0.0f;
	bAnswered = false;

	if (Move == EBoarMove::Tired)
	{
		PlayBoarSound(TEXT("S_BoarPant"), 1.5f);
	}
	else
	{
		PlayBoarSound(TEXT("S_BoarTell"), 4.0f);
	}
}

void AArmWrestling::PlayBoarSound(const TCHAR* SoundName, float MinSilence, float Volume)
{
	if (Boar && SilenceAge >= MinSilence)
	{
		SilenceAge = 0.0f;
		Boar->PlayVoice(SoundName, Volume);
	}
}

bool AArmWrestling::IsLocalMatch() const
{
	return Wrestler && Wrestler->IsLocallyControlled();
}

void AArmWrestling::PressLocally()
{
	if (State != EWrestlingState::Fight || bAnswered || (Move != EBoarMove::Tired && MoveAge < IgnoredDuration))
	{
		return;
	}

	switch (Move)
	{
	case EBoarMove::Push:
		// Too early is as bad as too late
		AnswerLocally(MoveAge >= MoveDuration * MoveWindow.X && MoveAge <= MoveDuration * MoveWindow.Y + Grace ? EWrestlingAnswer::Blocked : EWrestlingAnswer::Missed);
		break;
	case EBoarMove::Tired:
		AnswerLocally(EWrestlingAnswer::Pressed);
		break;
	default:
		break;
	}
}

void AArmWrestling::AnswerLocally(EWrestlingAnswer Answer)
{
	// Only the presses on a tired boar can be repeated
	bAnswered = Answer != EWrestlingAnswer::Pressed;

	if (AFourFacingFearPlayerController* PlayerController = Wrestler ? Wrestler->GetController<AFourFacingFearPlayerController>() : nullptr)
	{
		PlayerController->ServerAnswerBoar(CurrentMoveId, Answer);
	}
}

void AArmWrestling::HandleAnswer(const APawn* Player, int32 MoveId, EWrestlingAnswer Answer)
{
	if (State != EWrestlingState::Fight || Player != Wrestler.Get() || MoveId != LastMoveId || !bMoveOpen)
	{
		return;
	}

	// An answer that does not match the move is a bug, or a cheater
	const bool bValid = (PreviousMove == EBoarMove::Tired && Answer == EWrestlingAnswer::Pressed)
		|| (PreviousMove == EBoarMove::Push && (Answer == EWrestlingAnswer::Blocked || Answer == EWrestlingAnswer::Missed));
	if (!bValid)
	{
		return;
	}

	if (Answer != EWrestlingAnswer::Pressed)
	{
		bMoveOpen = false;
		TimeToNextMove = GetPause();
	}
	MulticastOutcome(Answer);
	AddBalance(FourFacingFearWrestling::GetEffect(Answer));
}

void AArmWrestling::MulticastOutcome_Implementation(EWrestlingAnswer Answer)
{
	LastAnswer = Answer;
	OutcomeAge = 0.0f;
	if (Answer != EWrestlingAnswer::Pressed)
	{
		bAnswered = true;
	}

	const FVector Location = GetActorTransform().TransformPosition(FourFacingFearWrestling::HandPivot);
	switch (Answer)
	{
	case EWrestlingAnswer::Blocked:
		AHouseAmbience::PlayWorldSound(this, TEXT("S_ArmBlock"), Location);
		PlayBoarSound(TEXT("S_BoarSnort"), 4.0f);
		break;
	case EWrestlingAnswer::Missed:
		AHouseAmbience::PlayWorldSound(this, TEXT("S_ArmPush"), Location);
		PlayBoarSound(TEXT("S_BoarPush"), 3.0f);
		break;
	case EWrestlingAnswer::Pressed:
		AHouseAmbience::PlayWorldSound(this, TEXT("S_ArmPush"), Location, 0.4f);
		break;
	default:
		break;
	}
}

FString AArmWrestling::GetOutcomeText() const
{
	if (OutcomeAge > 0.9f)
	{
		return FString();
	}

	switch (LastAnswer)
	{
	case EWrestlingAnswer::Blocked:
		return TEXT("BLOCKED!");
	case EWrestlingAnswer::Missed:
		return TEXT("MISSED!");
	default:
		return FString();
	}
}

void AArmWrestling::AddBalance(float Amount)
{
	Balance = FMath::Clamp(Balance + Amount, -1.0f, 1.0f);

	if (State == EWrestlingState::Fight && FMath::Abs(Balance) >= 1.0f)
	{
		FinishMatch(Balance > 0.0f);
	}
}

void AArmWrestling::FinishMatch(bool bPlayerWins)
{
	SetState(EWrestlingState::Over);

	AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Wrestler);
	if (PlayerInfo && bPlayerWins)
	{
		PlayerInfo->AddMoney(Bet * 2);
	}

	if (AFourFacingFearPlayerController* PlayerController = Wrestler ? Wrestler->GetController<AFourFacingFearPlayerController>() : nullptr)
	{
		PlayerController->ClientShowMessage(bPlayerWins ? FString::Printf(TEXT("YOU WIN %d COINS!"), Bet) : FString::Printf(TEXT("YOU LOSE %d COINS."), Bet), bPlayerWins ? FLinearColor(0.3f, 1.0f, 0.35f) : FLinearColor(1.0f, 0.25f, 0.2f));
		PlayerController->ClientPlaySoundByName(bPlayerWins ? TEXT("S_Win") : TEXT("S_Lose"), 0.6f);
	}

	if (ABoar* Host = Find<ABoar>(GetWorld()))
	{
		const TCHAR* const WinLines[] = { TEXT("I was just warming up!"), TEXT("MY ARM! You cheated!"), TEXT("IMPOSSIBLE! Nobody beats me!") };
		const TCHAR* const LoseLines[] = { TEXT("Was that your arm, or a noodle?"), TEXT("My grandmother is stronger. She is a ham."), TEXT("Next time, bring the other three!") };
		Host->React(bPlayerWins ? EBoarEmote::Grunt : EBoarEmote::Laugh, bPlayerWins ? WinLines[FMath::RandHelper(3)] : LoseLines[FMath::RandHelper(3)]);
	}
}

void AArmWrestling::LeaveTable()
{
	if (AFourFacingFearPlayerController* PlayerController = Wrestler ? Wrestler->GetController<AFourFacingFearPlayerController>() : nullptr)
	{
		PlayerController->ClientIgnoreMoveInput(false);
	}

	Bet = 0;
	OnRep_Bet();
	Wrestler = nullptr;
	SetState(EWrestlingState::Idle);
	RefreshPrompts();
}

void AArmWrestling::UpdateMatch(float DeltaSeconds)
{
	if (State == EWrestlingState::Idle)
	{
		UpdateBet(DeltaSeconds);
		return;
	}

	// The player has left the game, or the others came to save them
	AFourFacingFearPlayerState* PlayerInfo = IsValid(Wrestler) ? AFourFacingFearPlayerState::Get(Wrestler) : nullptr;
	if (!PlayerInfo || PlayerInfo->GetPlace() != EPlayerPlace::Den)
	{
		if (PlayerInfo && State != EWrestlingState::Over)
		{
			PlayerInfo->AddMoney(Bet);
		}
		LeaveTable();
		return;
	}

	switch (State)
	{
	case EWrestlingState::Countdown:
		if (StateAge >= CountdownDuration)
		{
			SetState(EWrestlingState::Fight);
		}
		break;

	case EWrestlingState::Fight:
		// The boar is heavier: doing nothing is losing
		AddBalance(-(bMoveOpen && PreviousMove == EBoarMove::Tired ? FourFacingFearWrestling::TiredWeight : FourFacingFearWrestling::Weight) * DeltaSeconds);
		if (State != EWrestlingState::Fight)
		{
			break;
		}

		if (!bMoveOpen)
		{
			TimeToNextMove -= DeltaSeconds;
			if (TimeToNextMove <= 0.0f)
			{
				StartMove();
			}
		}
		else if (PreviousMove == EBoarMove::Tired)
		{
			if (MoveAge > MoveDuration + 0.12f)
			{
				bMoveOpen = false;
				TimeToNextMove = GetPause();
			}
		}
		else if (MoveAge > MoveDuration + 1.5f)
		{
			// The answer got lost
			HandleAnswer(Wrestler, LastMoveId, EWrestlingAnswer::Missed);
		}
		break;

	case EWrestlingState::Over:
		if (StateAge >= OverDuration)
		{
			LeaveTable();
		}
		break;

	default:
		break;
	}
}

void AArmWrestling::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	StateAge += DeltaSeconds;
	MoveAge += DeltaSeconds;
	OutcomeAge += DeltaSeconds;
	SilenceAge += DeltaSeconds;

	if (HasAuthority())
	{
		UpdateMatch(DeltaSeconds);
	}

	// Last three seconds before the fight
	if (State == EWrestlingState::Countdown)
	{
		const int32 SecondsLeft = FMath::CeilToInt32(GetCountdown());
		if (SecondsLeft != LastTick && SecondsLeft <= 3)
		{
			AHouseAmbience::PlayWorldSound(this, TEXT("S_Tick"), GetActorTransform().TransformPosition(FourFacingFearWrestling::HandPivot));
		}
		LastTick = SecondsLeft;
	}

	if (State == EWrestlingState::Fight && !bAnswered)
	{
		if (Move == EBoarMove::Tired && MoveAge > MoveDuration)
		{
			bAnswered = true;
		}
		else if (Move == EBoarMove::Push && MoveAge > MoveDuration * MoveWindow.Y + Grace + 0.02f && IsLocalMatch())
		{
			AnswerLocally(EWrestlingAnswer::Missed);
		}
	}

	UpdateEffortSounds(DeltaSeconds);
	UpdatePose(DeltaSeconds);
}

void AArmWrestling::UpdateEffortSounds(float DeltaSeconds)
{
	TimeToNextSound -= DeltaSeconds;
	if (State != EWrestlingState::Fight || !bAnswered || TimeToNextSound > 0.0f)
	{
		return;
	}
	TimeToNextSound = FMath::FRandRange(3.5f, 6.0f);

	// Panics when he is about to lose
	if (ShownBalance > 0.45f && FMath::RandBool())
	{
		PlayBoarSound(TEXT("S_BoarSqueal"), 3.0f, 0.8f);
		return;
	}

	const TCHAR* const Strains[] = { TEXT("S_BoarStrain1"), TEXT("S_BoarStrain2"), TEXT("S_BoarStrain3") };
	PlayBoarSound(Strains[FMath::RandHelper(3)], 3.0f, 0.6f);
}

void AArmWrestling::UpdatePose(float DeltaSeconds)
{
	if (!Boar)
	{
		Boar = Find<ABoar>(GetWorld());
	}
	if (!Boar)
	{
		return;
	}

	const FTransform& Table = GetActorTransform();
	const bool bPlaying = State != EWrestlingState::Idle;
	const float Time = GetWorld()->GetTimeSeconds();

	// The boar shows what he is about to do
	FRotator HeadPose = FRotator::ZeroRotator;
	float Lean = 0.0f;
	if (State == EWrestlingState::Fight && !bAnswered)
	{
		const float Strength = FMath::Clamp(MoveAge / 0.18f, 0.0f, 1.0f);
		if (Move == EBoarMove::Push)
		{
			HeadPose = FRotator(16.0f * Strength, FMath::Sin(Time * 45.0f) * 2.5f * Strength, 0.0f);
			Lean = -0.03f * Strength;
		}
		else if (Move == EBoarMove::Tired)
		{
			HeadPose = FRotator(-14.0f + FMath::Sin(MoveAge * 13.6f) * 5.0f, 0.0f, -4.0f) * Strength;
		}
	}
	Boar->SetWrestling(bPlaying, Table.TransformPosition(FourFacingFearWrestling::BoarElbow), HeadPose);

	// The hands fall fast at the end
	const float PreviousBalance = ShownBalance;
	const float TargetBalance = State == EWrestlingState::Over ? (Balance > 0.0f ? 1.0f : -1.0f) : Balance * 0.85f + Lean;
	ShownBalance = FMath::FInterpTo(ShownBalance, TargetBalance, DeltaSeconds, State == EWrestlingState::Over ? 14.0f : 7.0f);
	if (State == EWrestlingState::Over && FMath::Abs(ShownBalance) > 0.97f && FMath::Abs(PreviousBalance) <= 0.97f)
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_ArmSlam"), Table.TransformPosition(FourFacingFearWrestling::HandPivot));
	}

	const float Effort = State == EWrestlingState::Fight ? 0.012f * FMath::PerlinNoise1D(Time * 9.0f) + 0.006f * FMath::Sin(Time * 38.0f) : 0.0f;
	const float Angle = FMath::DegreesToRadians(FourFacingFearWrestling::MaxAngle) * (ShownBalance + Effort);
	const FVector Hand = FourFacingFearWrestling::HandPivot + FVector(0.0, -FMath::Sin(Angle), FMath::Cos(Angle)) * FourFacingFearWrestling::HandRadius;

	FourFacingFearWrestling::PlaceArm(PlayerGrip, FourFacingFearWrestling::PlayerElbow, Hand, FVector::ForwardVector);
	FourFacingFearWrestling::PlaceArm(PlayerSleeve, FourFacingFearWrestling::PlayerElbow, FourFacingFearWrestling::PlayerShoulder, FVector::ForwardVector);
	FourFacingFearWrestling::PlaceArm(BoarGrip, FourFacingFearWrestling::BoarElbow, Hand, FVector::BackwardVector);

	const bool bGripping = bPlaying && Boar->IsReadyToWrestle();
	PlayerGrip->SetVisibility(bGripping);
	PlayerSleeve->SetVisibility(bGripping);
	BoarGrip->SetVisibility(bGripping);

	// The usual first person arms would be in the way
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const AFourFacingFearCharacter* LocalCharacter = PlayerController ? Cast<AFourFacingFearCharacter>(PlayerController->GetPawn()) : nullptr;
	const bool bHide = bPlaying && LocalCharacter && LocalCharacter == Wrestler.Get();
	if (LocalCharacter && bHide != bHidesOwnArms)
	{
		bHidesOwnArms = bHide;
		LocalCharacter->GetFirstPersonMesh()->SetVisibility(!bHide);
	}
}
