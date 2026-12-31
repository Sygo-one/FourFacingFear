// Four Facing Fear

#include "DrinkingDuel.h"
#include "ArmWrestling.h"
#include "Boar.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace FourFacingFearDrinking
{
	/** On the table, relative to its center. The player is on the -X side */
	const FVector CircleLocation(-28.0, -66.0, 85.7);
	const FVector TrayLocation(2.0, -112.0, 95.0);
	const FVector Seat(-85.0, 3.0, 98.0);

	const FVector PotLocation(-14.0, 56.0, 85.0);
	constexpr double PotHeight = 15.0;
	constexpr double CactusHeight = 27.0;

	/** Middle of the hand of the player: mug down, pretending to drink, then above the cactus */
	const FVector LowHand(-24.0, 33.0, 97.0);
	const FVector HighHand(-58.0, 20.0, 151.0);
	const FVector PourHand(-26.0, 67.0, 150.0);

	/** From the hand to the middle of the mug, and where the forearm goes, for the same poses */
	const FVector LowHandle(0.0, -11.0, 0.0);
	const FVector HighHandle(0.0, -17.0, 0.0);
	const FVector PourHandle(0.0, -11.0, 0.0);
	const FVector LowForearm(-0.95, 0.2, 0.05);
	const FVector HighForearm(0.05, 0.65, -0.75);
	const FVector PourForearm(-0.9, 0.05, -0.42);
	constexpr double ForearmLength = 44.0;
	const FVector PlayerShoulder(-90.0, 36.0, 120.0);

	/** Difficulty, the same for every bet, in seconds. The boar only drinks while he does not look */
	constexpr float PourDuration = 2.6f;
	constexpr float BoarMugDuration = 16.0f / 3.0f;
	constexpr float ChangeDuration = 0.6f;
	constexpr float StunDuration = 1.6f;

	/** Time to react, for each mug of the player */
	constexpr float SuspiciousDurations[] = { 0.45f, 0.35f, 0.25f };

	/** He lowers his mug for nothing, or comes back almost at once */
	constexpr float FalseAlarmChances[] = { 0.0f, 0.35f, 0.4f };
	constexpr float QuickReturnChances[] = { 0.0f, 0.2f, 0.35f };

	/** Not noticed right away */
	constexpr float Grace = 0.08f;

	constexpr float ReportInterval = 0.1f;

	/** Fastest progress that the server accepts */
	constexpr float MaxReport = 0.3f;
}

ADrinkingDuel::ADrinkingDuel()
{
	PrimaryActorTick.bCanEverTick = true;

	for (int32 Index = 0; Index < NumMugs * 2; ++Index)
	{
		UStaticMeshComponent* Mug = AddMesh(*FString::Printf(TEXT("TrayMug%d"), Index), TEXT("BeerMug"));
		Mug->SetRelativeLocationAndRotation(FourFacingFearDrinking::TrayLocation + FVector(Index % 2 == 0 ? -12.0 : 12.0, (Index / 2 - 1) * 20.0, 0.0), FRotator(0.0, Index * 71.0, 0.0));
		TrayMugs.Add(Mug);

		UStaticMeshComponent* Beer = AddMesh(*FString::Printf(TEXT("TrayBeer%d"), Index), TEXT("Beer"), Mug);
		Beer->SetRelativeLocation(FVector(0.0, 0.0, 6.0));
		Beer->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	}

	UStaticMeshComponent* Pot = AddMesh(TEXT("Pot"), TEXT("CactusPot"));
	Pot->SetRelativeLocation(FourFacingFearDrinking::PotLocation);
	Cactus = AddMesh(TEXT("Cactus"), TEXT("Cactus"));
	Cactus->SetRelativeLocation(FourFacingFearDrinking::PotLocation + FVector(0.0, 0.0, FourFacingFearDrinking::PotHeight));
	Cactus->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Stream = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stream"));
	Stream->SetupAttachment(DenRoot);
	Stream->SetStaticMesh(CylinderMesh.Object);
	Stream->SetCastShadow(false);

	PlayerMug = AddMesh(TEXT("PlayerMug"), TEXT("BeerMug"));
	PlayerBeer = AddMesh(TEXT("PlayerBeer"), TEXT("Beer"), PlayerMug);
	BoarMug = AddMesh(TEXT("BoarMug"), TEXT("BeerMug"));
	BoarBeer = AddMesh(TEXT("BoarBeer"), TEXT("Beer"), BoarMug);
	PlayerGrip = AddMesh(TEXT("PlayerGrip"), TEXT("PlayerGrip"));
	PlayerSleeve = AddMesh(TEXT("PlayerSleeve"), TEXT("PlayerSleeve"));

	for (UStaticMeshComponent* Part : { PlayerMug.Get(), PlayerBeer.Get(), BoarMug.Get(), BoarBeer.Get(), PlayerGrip.Get(), PlayerSleeve.Get(), Stream.Get() })
	{
		Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Part->SetVisibility(false);
	}

	AddBetCircle(FourFacingFearDrinking::CircleLocation);
}

void ADrinkingDuel::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ADrinkingDuel, State);
	DOREPLIFETIME(ADrinkingDuel, Drinker);
	DOREPLIFETIME(ADrinkingDuel, CountdownTime);
	DOREPLIFETIME(ADrinkingDuel, PlayerProgress);
	DOREPLIFETIME(ADrinkingDuel, bPlayerPouring);
	DOREPLIFETIME(ADrinkingDuel, BoarProgress);
	DOREPLIFETIME(ADrinkingDuel, Gaze);
}

void ADrinkingDuel::BeginPlay()
{
	Super::BeginPlay();

	Stream->SetMaterial(0, LoadMaterial(TEXT("Mustard")));

	if (HasAuthority())
	{
		// The whole frame painted on the table, with the tray and the circle
		SpawnBetSpot(TEXT("BEER DUEL"), FVector(-5.0, -100.0, 96.0), FVector(80.0, 90.0, 24.0));
		GetBetSpot()->SetBoard(FVector(43.0, -100.0, 108.0), 180.0);
		RefreshPrompts();
	}
}

bool ADrinkingDuel::IsAtTable(const APawn* Pawn) const
{
	return Pawn && IsPlaying() && Drinker.Get() == Pawn;
}

ADrinkingDuel* ADrinkingDuel::GetDuelOf(const APawn* Pawn)
{
	ADrinkingDuel* Duel = Pawn ? Find<ADrinkingDuel>(Pawn->GetWorld()) : nullptr;
	return Duel && Duel->State != EDrinkingState::Over && Duel->IsAtTable(Pawn) ? Duel : nullptr;
}

void ADrinkingDuel::HandlePlay(AInteractiveSpot* Spot, APawn* Player)
{
	AFourFacingFearCharacter* Character = Cast<AFourFacingFearCharacter>(Player);
	AFourFacingFearPlayerController* PlayerController = Character ? Character->GetController<AFourFacingFearPlayerController>() : nullptr;
	if (!PlayerController || !CanStart(Player))
	{
		return;
	}

	const AArmWrestling* Match = Find<AArmWrestling>(GetWorld());
	if (Match && Match->GetState() != EWrestlingState::Idle)
	{
		Warn(Player, TEXT("THE BOAR ONLY HAS TWO ARMS. WAIT."));
		return;
	}

	RememberBet();
	Drinker = Character;
	CountdownTime = PickCountdown(Player);
	PlayerProgress = 0.0f;
	BoarProgress = 0.0f;
	bPlayerPouring = false;
	SetGaze(EBoarGaze::Looking, 0.8f);

	// In front of the boar, with the cactus in view
	const FRotator Rotation(0.0, GetActorRotation().Yaw, 0.0);
	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->TeleportTo(GetActorTransform().TransformPosition(FourFacingFearDrinking::Seat), Rotation, false, true);
	PlayerController->ClientSetRotation(FRotator(-5.0, Rotation.Yaw + 12.0, 0.0));
	PlayerController->ClientIgnoreMoveInput(true);

	SetState(EDrinkingState::Countdown);

	if (ABoar* Host = Find<ABoar>(GetWorld()))
	{
		const TCHAR* const Lines[] = { TEXT("Three mugs. And do not touch my cactus."), TEXT("Drink! I will know if you cheat."), TEXT("Say hello to Kevin. He does not drink.") };
		Host->React(EBoarEmote::Laugh, Lines[FMath::RandHelper(3)]);
	}
}

void ADrinkingDuel::SetState(EDrinkingState NewState)
{
	State = NewState;
	OnRep_State();
	RefreshPrompts();
	ForceNetUpdate();
}

void ADrinkingDuel::OnRep_State()
{
	StateAge = 0.0f;
	LastTick = 0;
	bPouring = false;

	if (State == EDrinkingState::Countdown)
	{
		LocalProgress = 0.0f;
		StunTime = 0.0f;
		ChangeTime = 0.0f;
		ShownBoarProgress = 0.0f;
		ShownPlayerProgress = 0.0f;
		ShownPlayerMugs = 0;
		ShownBoarMugs = 0;
		bHolding = false;
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Clink"), GetActorTransform().TransformPosition(FourFacingFearDrinking::TrayLocation));
	}
}

void ADrinkingDuel::SetGaze(EBoarGaze NewGaze, float Duration)
{
	Gaze = NewGaze;
	TimeToNextGaze = Duration;
	OnRep_Gaze();
	ForceNetUpdate();
}

void ADrinkingDuel::OnRep_Gaze()
{
	GazeAge = 0.0f;
	// Not a sound with the last mug
	if (Gaze == EBoarGaze::Suspicious && Boar && GetPlayerProgress() < NumMugs - 1)
	{
		Boar->PlayVoice(TEXT("S_Hmm"), 0.9f);
	}
}

bool ADrinkingDuel::IsLocalDuel() const
{
	return Drinker && Drinker->IsLocallyControlled();
}

float ADrinkingDuel::GetPlayerProgress() const
{
	return IsLocalDuel() ? LocalProgress : ShownPlayerProgress;
}

void ADrinkingDuel::Report(bool bCaught)
{
	TimeToReport = FourFacingFearDrinking::ReportInterval;
	if (AFourFacingFearPlayerController* PlayerController = Drinker ? Drinker->GetController<AFourFacingFearPlayerController>() : nullptr)
	{
		PlayerController->ServerReportDrinking(LocalProgress, bPouring, bCaught);
	}
}

void ADrinkingDuel::HandleReport(const APawn* Player, float NewProgress, bool bNewPouring, bool bCaught)
{
	if (State != EDrinkingState::Drink || Player != Drinker.Get() || !FMath::IsFinite(NewProgress))
	{
		return;
	}

	bPlayerPouring = bNewPouring;
	if (bCaught)
	{
		// The mug is full again
		PlayerProgress = FMath::FloorToFloat(PlayerProgress);
		SetGaze(EBoarGaze::Looking, FourFacingFearDrinking::StunDuration + 0.2f);
		if (ABoar* Host = Find<ABoar>(GetWorld()))
		{
			const TCHAR* const Lines[] = { TEXT("MY CACTUS! Full mug. Again."), TEXT("I SAW THAT!"), TEXT("Kevin is on a diet! DRINK!"), TEXT("Do I look blind to you?!") };
			Host->React(EBoarEmote::Angry, Lines[FMath::RandHelper(4)]);
		}
		return;
	}

	PlayerProgress = FMath::Clamp(NewProgress, PlayerProgress, FMath::Min(static_cast<float>(NumMugs), PlayerProgress + FourFacingFearDrinking::MaxReport));
	if (PlayerProgress >= NumMugs - 0.001f)
	{
		Finish(true);
	}
}

void ADrinkingDuel::UpdatePouring(float DeltaSeconds)
{
	using namespace FourFacingFearDrinking;

	if (State != EDrinkingState::Drink || !IsLocalDuel())
	{
		return;
	}

	const bool bWasPouring = bPouring;
	const float OldProgress = LocalProgress;
	bool bCaught = false;
	bPouring = false;

	if (LocalProgress >= NumMugs)
	{
		// Until the server agrees
	}
	else if (StunTime > 0.0f)
	{
		StunTime -= DeltaSeconds;
	}
	else if (ChangeTime > 0.0f)
	{
		// Takes the next mug
		ChangeTime -= DeltaSeconds;
	}
	else if (bHolding && Gaze == EBoarGaze::Looking)
	{
		bCaught = GazeAge >= Grace;
		if (bCaught)
		{
			// The key must be pressed again
			bHolding = false;
			StunTime = StunDuration;
			LocalProgress = FMath::FloorToFloat(LocalProgress);
		}
	}
	else if (bHolding)
	{
		// Never more than one mug at once
		bPouring = true;
		const float MugEnd = FMath::FloorToFloat(LocalProgress) + 1.0f;
		LocalProgress += DeltaSeconds / PourDuration;
		if (LocalProgress >= MugEnd - 0.001f)
		{
			LocalProgress = MugEnd;
			ChangeTime = ChangeDuration;
		}
	}

	TimeToReport -= DeltaSeconds;
	const bool bFinishes = LocalProgress >= NumMugs && OldProgress < NumMugs;
	if (bCaught || bFinishes || TimeToReport <= 0.0f || bPouring != bWasPouring)
	{
		Report(bCaught);
	}
}

void ADrinkingDuel::UpdateBoar(float DeltaSeconds)
{
	using namespace FourFacingFearDrinking;

	if (Gaze != EBoarGaze::Looking)
	{
		BoarProgress += DeltaSeconds / BoarMugDuration;
		if (BoarProgress >= NumMugs)
		{
			BoarProgress = NumMugs;
			Finish(false);
			return;
		}
	}

	TimeToNextGaze -= DeltaSeconds;
	if (TimeToNextGaze > 0.0f)
	{
		return;
	}

	// Each mug of the player makes him harder to trick
	const int32 Mug = FMath::Clamp(FMath::FloorToInt32(PlayerProgress), 0, NumMugs - 1);
	switch (Gaze)
	{
	case EBoarGaze::Looking:
	{
		const bool bQuick = FMath::FRand() < QuickReturnChances[Mug];
		SetGaze(EBoarGaze::Drinking, bQuick ? FMath::FRandRange(0.5f, 0.9f) : FMath::FRandRange(1.0f, 2.6f));
		break;
	}
	case EBoarGaze::Drinking:
		bFalseAlarm = FMath::FRand() < FalseAlarmChances[Mug];
		SetGaze(EBoarGaze::Suspicious, SuspiciousDurations[Mug]);
		break;
	default:
		if (bFalseAlarm)
		{
			SetGaze(EBoarGaze::Drinking, FMath::FRandRange(0.6f, 1.6f));
		}
		else
		{
			SetGaze(EBoarGaze::Looking, FMath::FRandRange(0.9f, 1.7f));
		}
		break;
	}
}

void ADrinkingDuel::Finish(bool bPlayerWins)
{
	bPlayerPouring = false;

	if (bPlayerWins)
	{
		TellResult(FString::Printf(TEXT("THE CACTUS IS DRUNK! YOU WIN %d {coin}!"), Bet), true);
	}
	else
	{
		TellResult(FString::Printf(TEXT("THE BOAR FINISHED FIRST. YOU LOSE %d {coin}."), Bet), false);
	}
	AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Drinker);
	if (PlayerInfo && bPlayerWins)
	{
		PlayerInfo->AddMoney(Bet * 2);
	}

	if (ABoar* Host = Find<ABoar>(GetWorld()))
	{
		const TCHAR* const WinLines[] = { TEXT("Where do you even put it?!"), TEXT("Impossible! And why does Kevin smell like beer?"), TEXT("Respect. Disgusting, but respect.") };
		const TCHAR* const LoseLines[] = { TEXT("Burp. Sorry. Not sorry."), TEXT("Next time I bring you a baby bottle."), TEXT("And that was my breakfast.") };
		Host->React(bPlayerWins ? EBoarEmote::Angry : EBoarEmote::Laugh, bPlayerWins ? WinLines[FMath::RandHelper(3)] : LoseLines[FMath::RandHelper(3)]);
	}

	// Nobody has to stay there while the boar laughs
	SetState(EDrinkingState::Over);
	ClearChips();
	FreePlayer();
}

void ADrinkingDuel::FreePlayer() const
{
	if (AFourFacingFearPlayerController* PlayerController = IsValid(Drinker) ? Drinker->GetController<AFourFacingFearPlayerController>() : nullptr)
	{
		PlayerController->ClientIgnoreMoveInput(false);
	}
}

void ADrinkingDuel::LeaveTable()
{
	// Already done when the duel has a winner
	if (State != EDrinkingState::Over)
	{
		FreePlayer();
	}

	Drinker = nullptr;
	bPlayerPouring = false;
	SetState(EDrinkingState::Idle);
}

void ADrinkingDuel::Interrupt()
{
	if (!IsPlaying())
	{
		return;
	}
	if (State != EDrinkingState::Over)
	{
		FinishBet(Bet);
	}
	LeaveTable();
}

void ADrinkingDuel::UpdateDuel(float DeltaSeconds)
{
	if (!IsPlaying())
	{
		return;
	}

	// The player has left the game, or the others came to save them
	if (State != EDrinkingState::Over && !IsOwnerHere())
	{
		FinishBet(Bet);
		LeaveTable();
		return;
	}

	switch (State)
	{
	case EDrinkingState::Countdown:
		if (StateAge >= CountdownTime)
		{
			SetState(EDrinkingState::Drink);
		}
		break;
	case EDrinkingState::Drink:
		UpdateBoar(DeltaSeconds);
		break;
	case EDrinkingState::Over:
		if (StateAge >= OverDuration)
		{
			LeaveTable();
		}
		break;
	default:
		break;
	}
}

void ADrinkingDuel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	StateAge += DeltaSeconds;
	GazeAge += DeltaSeconds;
	if (HasAuthority())
	{
		UpdateDuel(DeltaSeconds);
	}

	if (State == EDrinkingState::Countdown)
	{
		const int32 SecondsLeft = FMath::CeilToInt32(GetCountdown());
		if (SecondsLeft != LastTick && SecondsLeft <= 3)
		{
			AHouseAmbience::PlayWorldSound(this, TEXT("S_Tick"), GetActorTransform().TransformPosition(FourFacingFearDrinking::LowHand));
		}
		LastTick = SecondsLeft;
	}

	UpdatePouring(DeltaSeconds);

	// Between two updates of the network
	ShownBoarProgress = FMath::FInterpTo(ShownBoarProgress, BoarProgress, DeltaSeconds, 12.0f);
	ShownPlayerProgress = FMath::FInterpTo(ShownPlayerProgress, PlayerProgress, DeltaSeconds, 12.0f);

	UpdatePose(DeltaSeconds);
	UpdateSounds(DeltaSeconds);
}

void ADrinkingDuel::UpdateSounds(float DeltaSeconds)
{
	if (State != EDrinkingState::Drink && State != EDrinkingState::Over)
	{
		return;
	}

	const FTransform& Table = GetActorTransform();
	const FVector CactusLocation = Table.TransformPosition(FourFacingFearDrinking::PotLocation);
	const bool bPours = IsLocalDuel() ? bPouring : bPlayerPouring;
	PourSoundTime = bPours ? PourSoundTime - DeltaSeconds : 0.05f;
	if (PourSoundTime <= 0.0f)
	{
		PourSoundTime = 0.42f;
		AHouseAmbience::PlayWorldSound(this, AHouseAmbience::LoadSound(TEXT("S_Pour")), CactusLocation, 0.7f, FMath::FRandRange(0.92f, 1.1f));
	}

	const bool bBoarGulps = State == EDrinkingState::Drink && Gaze == EBoarGaze::Drinking;
	GulpSoundTime = bBoarGulps ? GulpSoundTime - DeltaSeconds : 0.2f;
	if (GulpSoundTime <= 0.0f && Boar)
	{
		GulpSoundTime = 0.5f;
		Boar->PlayVoice(TEXT("S_Gulp"), 0.8f);
	}

	// The cactus does not hold its drink
	const int32 PlayerMugs = FMath::FloorToInt32(IsLocalDuel() ? LocalProgress : PlayerProgress);
	if (PlayerMugs > ShownPlayerMugs)
	{
		AHouseAmbience::PlayWorldSound(this, PlayerMugs >= NumMugs ? TEXT("S_Burp") : TEXT("S_Hiccup"), CactusLocation);
	}
	ShownPlayerMugs = PlayerMugs;

	const int32 BoarMugs = FMath::FloorToInt32(BoarProgress);
	if (BoarMugs > ShownBoarMugs && Boar)
	{
		Boar->PlayVoice(TEXT("S_Burp"));
	}
	ShownBoarMugs = BoarMugs;
}

void ADrinkingDuel::ShowBeer(UStaticMeshComponent* Beer, float Level, bool bVisible)
{
	Beer->SetVisibility(bVisible && Level > 0.03f);
	Beer->SetRelativeLocation(FVector(0.0, 0.0, FMath::Lerp(-6.0f, 6.0f, Level)));
}

void ADrinkingDuel::UpdatePose(float DeltaSeconds)
{
	using namespace FourFacingFearDrinking;

	if (!Boar)
	{
		Boar = Find<ABoar>(GetWorld());
	}

	const bool bPlaying = IsPlaying();
	const bool bLocal = IsLocalDuel();
	const bool bFighting = State == EDrinkingState::Drink;
	const float Time = GetWorld()->GetTimeSeconds();

	// Pretends to drink as soon as the boar looks, but not when he has just been caught
	const bool bPours = bFighting && (bLocal ? bPouring : bPlayerPouring);
	const bool bPretends = bFighting && !bPours && Gaze != EBoarGaze::Drinking && StunTime <= 0.0f;
	PourWeight = FMath::FInterpTo(PourWeight, bPours ? 1.0f : 0.0f, DeltaSeconds, 16.0f);
	PretendWeight = FMath::FInterpTo(PretendWeight, bPretends ? 1.0f : 0.0f, DeltaSeconds, 12.0f);

	// The boar can be read from the height of his mug
	float RaiseTarget = 0.0f;
	if (bFighting && Gaze != EBoarGaze::Looking)
	{
		RaiseTarget = Gaze == EBoarGaze::Drinking ? 1.0f : 0.5f;
	}
	BoarRaise = FMath::FInterpTo(BoarRaise, RaiseTarget, DeltaSeconds, 11.0f);

	const float Progress = GetPlayerProgress();
	const bool bChanging = bLocal && ChangeTime > 0.0f;
	const float PlayerLevel = Progress >= NumMugs || bChanging ? 0.0f : 1.0f - FMath::Frac(Progress);
	const float BoarLevel = ShownBoarProgress >= NumMugs - 0.01f ? 0.0f : 1.0f - FMath::Frac(ShownBoarProgress);

	// The mugs in the hands come from the tray
	const int32 PlayerTaken = bPlaying ? FMath::Min(NumMugs, FMath::FloorToInt32(Progress) + 1) : 0;
	const int32 BoarTaken = bPlaying ? FMath::Min(NumMugs, FMath::FloorToInt32(ShownBoarProgress) + 1) : 0;
	for (int32 Index = 0; Index < TrayMugs.Num(); ++Index)
	{
		TrayMugs[Index]->SetVisibility(Index / 2 >= (Index % 2 == 0 ? PlayerTaken : BoarTaken), true);
	}

	// Player: the lower the beer, the higher the bottom of the mug
	const double Pour = PourWeight;
	const double Pretend = PretendWeight;
	const auto Mix = [Pour, Pretend](const FVector& Low, const FVector& High, const FVector& Poured)
	{
		return FMath::Lerp(FMath::Lerp(Low, High, Pretend), Poured, Pour);
	};
	const FVector Shiver = StunTime > 0.0f ? FVector(0.0, 0.0, 1.5 * FMath::Sin(Time * 55.0f)) : FVector::ZeroVector;
	const FVector Hand = Mix(LowHand, HighHand, PourHand) + Shiver;
	const FVector Elbow = Hand + Mix(LowForearm, HighForearm, PourForearm).GetSafeNormal() * ForearmLength;
	const FVector MugLocation = Hand + Mix(LowHandle, HighHandle, PourHandle);
	const double PourAngle = FMath::Lerp(75.0, 115.0, 1.0 - PlayerLevel);
	const FRotator Tilt(FMath::Lerp(-50.0 * Pretend, PourAngle, Pour), 180.0, 0.0);
	PlayerMug->SetRelativeLocationAndRotation(MugLocation, Tilt);
	PlayerGrip->SetRelativeLocationAndRotation(Elbow, FRotationMatrix::MakeFromZX(Hand - Elbow, FVector::ForwardVector).Rotator());
	PlayerSleeve->SetRelativeLocationAndRotation(Elbow, FRotationMatrix::MakeFromZX(PlayerShoulder - Elbow, FVector::ForwardVector).Rotator());
	// The player leaves with their arm
	const bool bHoldsBeer = bPlaying && State != EDrinkingState::Over;
	PlayerMug->SetVisibility(bHoldsBeer);
	const FPlayerLook Look = FPlayerLook::Of(Drinker);
	Look.PaintArm(PlayerGrip, TEXT("PlayerGrip"));
	Look.PaintArm(PlayerSleeve, TEXT("PlayerSleeve"));
	PlayerGrip->SetVisibility(bHoldsBeer);
	PlayerSleeve->SetVisibility(bHoldsBeer);
	ShowBeer(PlayerBeer, PlayerLevel, bHoldsBeer);

	// The cactus swells and cannot stand straight anymore
	const float Drunk = bPlaying ? Progress / NumMugs : 0.0f;
	CactusSize = FMath::FInterpTo(CactusSize, 1.0f + 0.35f * Drunk, DeltaSeconds, 6.0f);
	const float Gulping = bPours ? 0.05f * FMath::Sin(Time * 22.0f) : 0.0f;
	Cactus->SetRelativeScale3D(FVector(CactusSize * (1.0f + Gulping), CactusSize * (1.0f + Gulping), CactusSize * (1.0f - Gulping)));
	Cactus->SetRelativeRotation(FRotator(9.0f * Drunk * FMath::Sin(Time * 2.3f), 14.0f * Drunk * FMath::Sin(Time * 1.1f), 13.0f * Drunk * FMath::Sin(Time * 1.7f)));

	// From the rim to the flower
	const FVector Rim = MugLocation + Tilt.RotateVector(FVector(-5.0, 0.0, 8.0));
	const double Top = PotLocation.Z + PotHeight + CactusHeight * CactusSize - 2.0;
	const bool bFlows = bPlaying && PourWeight > 0.8f && PlayerLevel > 0.02f && Rim.Z > Top + 1.0;
	Stream->SetVisibility(bFlows);
	if (bFlows)
	{
		Stream->SetRelativeLocation(FVector(Rim.X, Rim.Y, (Rim.Z + Top) * 0.5));
		Stream->SetRelativeScale3D(FVector(0.022, 0.022, (Rim.Z - Top) / 100.0));
	}

	if (Boar)
	{
		Boar->SetDrinking(bPlaying, BoarRaise);
		const bool bHoldsMug = bPlaying && Boar->IsHoldingMug();
		const FVector BoarHand = GetActorTransform().InverseTransformPosition(Boar->GetMugHand(BoarRaise));
		BoarMug->SetRelativeLocationAndRotation(BoarHand - LowHandle, FRotator(-FMath::Lerp(40.0f, 80.0f, 1.0f - BoarLevel) * BoarRaise, 0.0f, 0.0f));
		BoarMug->SetVisibility(bHoldsMug);
		ShowBeer(BoarBeer, BoarLevel, bHoldsMug);
	}

	// The usual first person arms would be in the way
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const AFourFacingFearCharacter* LocalCharacter = PlayerController ? Cast<AFourFacingFearCharacter>(PlayerController->GetPawn()) : nullptr;
	const bool bHide = bHoldsBeer && LocalCharacter && LocalCharacter == Drinker.Get();
	if (LocalCharacter && bHide != bHidesOwnArms)
	{
		bHidesOwnArms = bHide;
		LocalCharacter->GetFirstPersonMesh()->SetVisibility(!bHide);
	}
}
