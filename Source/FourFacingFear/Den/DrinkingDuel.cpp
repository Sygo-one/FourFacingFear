// Four Facing Fear

#include "DrinkingDuel.h"
#include "ArmWrestling.h"
#include "Boar.h"
#include "Camera/CameraTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Net/UnrealNetwork.h"

namespace FourFacingFearDrinking
{
	/** On the table, relative to its center. The player is on the -X side */
	const FVector CircleLocation(-28.0, -66.0, 85.7);
	const FVector TrayLocation(2.0, -112.0, 95.0);
	const FVector Seat(-85.0, 3.0, 98.0);

	/** Middle of the hand of the player, with the mug down then up, and where the forearm goes */
	const FVector LowHand(-24.0, 33.0, 97.0);
	const FVector HighHand(-58.0, 20.0, 151.0);
	const FVector LowForearm(-0.95, 0.2, 0.05);
	const FVector HighForearm(0.05, 0.65, -0.75);
	constexpr double ForearmLength = 44.0;
	const FVector PlayerShoulder(-90.0, 36.0, 120.0);

	/** From the hand to the middle of a mug */
	constexpr double LowHandle = 11.0;
	constexpr double HighHandle = 17.0;

	/** Difficulty, the same for every bet. Times are in seconds, speeds in mugs or bellies per second */
	constexpr float DrinkSpeed = 0.2f;

	/** The fuller the belly, the faster: staying close to the limit is worth the risk */
	constexpr float BellyBonus = 0.2f;
	constexpr float FillSpeed = 0.75f;
	constexpr float RestSpeed = 0.95f;
	constexpr float BurpDuration = 1.3f;
	constexpr float BellyAfterBurp = 0.35f;
	constexpr float ChangeDuration = 0.7f;
	constexpr float HiccupStrength = 0.16f;
	const FVector2D BoarSpeeds(0.27, 0.33);

	constexpr float ReportInterval = 0.1f;

	/** Fastest progress that the server accepts */
	constexpr float MaxReport = 0.25f;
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

	PlayerMug = AddMesh(TEXT("PlayerMug"), TEXT("BeerMug"));
	PlayerBeer = AddMesh(TEXT("PlayerBeer"), TEXT("Beer"), PlayerMug);
	BoarMug = AddMesh(TEXT("BoarMug"), TEXT("BeerMug"));
	BoarBeer = AddMesh(TEXT("BoarBeer"), TEXT("Beer"), BoarMug);
	PlayerGrip = AddMesh(TEXT("PlayerGrip"), TEXT("PlayerGrip"));
	PlayerSleeve = AddMesh(TEXT("PlayerSleeve"), TEXT("PlayerSleeve"));

	for (UStaticMeshComponent* Part : { PlayerMug.Get(), PlayerBeer.Get(), BoarMug.Get(), BoarBeer.Get(), PlayerGrip.Get(), PlayerSleeve.Get() })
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
	DOREPLIFETIME(ADrinkingDuel, PlayerProgress);
	DOREPLIFETIME(ADrinkingDuel, bPlayerDrinking);
	DOREPLIFETIME(ADrinkingDuel, BoarProgress);
	DOREPLIFETIME(ADrinkingDuel, bBoarDrinking);
}

void ADrinkingDuel::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		SpawnBetSpot(TEXT("Beer duel bet"));
		StartSpot = AInteractiveSpot::SpawnOn(this, FourFacingFearDrinking::TrayLocation, FVector(54.0, 62.0, 24.0), FString());
		StartSpot->OnUsed.AddUObject(this, &ADrinkingDuel::HandleStart);
		RefreshPrompts();
	}
}

ADrinkingDuel* ADrinkingDuel::GetDuelOf(const APawn* Pawn)
{
	ADrinkingDuel* Duel = Pawn ? Find<ADrinkingDuel>(Pawn->GetWorld()) : nullptr;
	return Duel && Duel->IsPlaying() && Duel->Drinker.Get() == Pawn ? Duel : nullptr;
}

void ADrinkingDuel::RefreshPrompts()
{
	Super::RefreshPrompts();

	if (IsPlaying())
	{
		StartSpot->SetPrompt(FString());
	}
	else
	{
		StartSpot->SetPrompt(Bet > 0 ? FString::Printf(TEXT("Drink against the boar for %d"), Bet) : FString(TEXT("!Bet in the yellow circle first")));
	}
}

void ADrinkingDuel::HandleStart(AInteractiveSpot* Spot, APawn* Player)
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

	Drinker = Character;
	PlayerProgress = 0.0f;
	BoarProgress = 0.0f;
	bPlayerDrinking = false;
	bBoarDrinking = false;
	TimeToBoarChange = 0.3f;
	BoarSpeed = FMath::FRandRange(FourFacingFearDrinking::BoarSpeeds.X, FourFacingFearDrinking::BoarSpeeds.Y);

	// In front of the boar
	const FRotator Rotation(0.0, GetActorRotation().Yaw, 0.0);
	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->TeleportTo(GetActorTransform().TransformPosition(FourFacingFearDrinking::Seat), Rotation, false, true);
	PlayerController->ClientSetRotation(FRotator(-6.0, Rotation.Yaw, 0.0));
	PlayerController->ClientIgnoreMoveInput(true);

	SetState(EDrinkingState::Countdown);

	if (ABoar* Host = Find<ABoar>(GetWorld()))
	{
		const TCHAR* const Lines[] = { TEXT("Three mugs. No bathroom."), TEXT("I was raised on this. Literally."), TEXT("Pinky up, please. We are not animals.") };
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
	bDrinking = false;

	if (State == EDrinkingState::Countdown)
	{
		LocalProgress = 0.0f;
		Belly = 0.0f;
		BurpTime = 0.0f;
		ChangeTime = 0.0f;
		TimeToHiccup = 2.0f;
		HiccupAge = 100.0f;
		LimitTime = FMath::FRandRange(0.0f, 6.0f);
		HintAge = 100.0f;
		ShownBoarProgress = 0.0f;
		ShownPlayerProgress = 0.0f;
		ShownPlayerMugs = 0;
		ShownBoarMugs = 0;
		bHolding = false;
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Clink"), GetActorTransform().TransformPosition(FourFacingFearDrinking::TrayLocation));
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

float ADrinkingDuel::GetBellyLimit() const
{
	return GetMugIndex() == 2 ? 0.76f + 0.2f * FMath::Sin(LimitTime * 1.7f) : 1.0f;
}

FString ADrinkingDuel::GetHint() const
{
	if (HintAge > 2.2f)
	{
		return FString();
	}
	return GetMugIndex() == 1 ? TEXT("STRONG BEER: HICCUPS!") : TEXT("BOAR BEER: THE RED ZONE MOVES!");
}

void ADrinkingDuel::Report(bool bBurp)
{
	TimeToReport = FourFacingFearDrinking::ReportInterval;
	if (AFourFacingFearPlayerController* PlayerController = Drinker ? Drinker->GetController<AFourFacingFearPlayerController>() : nullptr)
	{
		PlayerController->ServerReportDrinking(LocalProgress, bDrinking, bBurp);
	}
}

void ADrinkingDuel::HandleReport(const APawn* Player, float NewProgress, bool bNewDrinking, bool bBurp)
{
	if (State != EDrinkingState::Drink || Player != Drinker.Get() || !FMath::IsFinite(NewProgress))
	{
		return;
	}

	PlayerProgress = FMath::Clamp(NewProgress, PlayerProgress, FMath::Min(static_cast<float>(NumMugs), PlayerProgress + FourFacingFearDrinking::MaxReport));
	bPlayerDrinking = bNewDrinking;
	if (bBurp)
	{
		MulticastBurp();
	}
	if (PlayerProgress >= NumMugs - 0.001f)
	{
		Finish(true);
	}
}

void ADrinkingDuel::MulticastBurp_Implementation()
{
	const FVector Location = GetActorTransform().TransformPosition(FourFacingFearDrinking::HighHand);
	AHouseAmbience::PlayWorldSound(this, AHouseAmbience::LoadSound(TEXT("S_Burp")), Location, 1.0f, FMath::FRandRange(0.95f, 1.25f));
}

void ADrinkingDuel::UpdateDrinking(float DeltaSeconds)
{
	using namespace FourFacingFearDrinking;

	if (State != EDrinkingState::Drink || !IsLocalDuel())
	{
		return;
	}
	if (LocalProgress >= NumMugs)
	{
		// Until the server agrees
		bDrinking = false;
		TimeToReport -= DeltaSeconds;
		if (TimeToReport <= 0.0f)
		{
			Report(false);
		}
		return;
	}

	const bool bWasDrinking = bDrinking;
	const int32 Mug = GetMugIndex();
	bool bBurp = false;
	LimitTime += DeltaSeconds;
	HiccupAge += DeltaSeconds;
	HintAge += DeltaSeconds;

	if (BurpTime > 0.0f)
	{
		BurpTime -= DeltaSeconds;
		bDrinking = false;
	}
	else if (ChangeTime > 0.0f)
	{
		// Takes the next mug
		ChangeTime -= DeltaSeconds;
		bDrinking = false;
		Belly = FMath::Max(0.0f, Belly - RestSpeed * DeltaSeconds);
	}
	else
	{
		bDrinking = bHolding;
		if (bDrinking)
		{
			LocalProgress = FMath::Min(static_cast<float>(NumMugs), LocalProgress + (DrinkSpeed + BellyBonus * Belly) * DeltaSeconds);
			Belly += FillSpeed * DeltaSeconds;
		}
		else
		{
			Belly = FMath::Max(0.0f, Belly - RestSpeed * DeltaSeconds);
		}

		if (Mug == 1)
		{
			TimeToHiccup -= DeltaSeconds;
			if (TimeToHiccup <= 0.0f)
			{
				TimeToHiccup = FMath::FRandRange(1.6f, 2.8f);
				HiccupAge = 0.0f;
				Belly += HiccupStrength;
				AHouseAmbience::PlayWorldSound(this, TEXT("S_Hiccup"), Drinker->GetPawnViewLocation(), 0.8f);
			}
		}

		if (Belly >= GetBellyLimit())
		{
			bBurp = true;
			bDrinking = false;
			BurpTime = BurpDuration;
			Belly = BellyAfterBurp;
		}

		if (FMath::FloorToInt32(LocalProgress) > Mug && LocalProgress < NumMugs)
		{
			bDrinking = false;
			ChangeTime = ChangeDuration;
			HintAge = 0.0f;
		}
	}

	TimeToReport -= DeltaSeconds;
	if (bBurp || TimeToReport <= 0.0f || bDrinking != bWasDrinking || LocalProgress >= NumMugs)
	{
		Report(bBurp);
	}
}

void ADrinkingDuel::UpdateBoar(float DeltaSeconds)
{
	TimeToBoarChange -= DeltaSeconds;
	if (bBoarDrinking)
	{
		const int32 Mug = FMath::FloorToInt32(BoarProgress);
		BoarProgress += BoarSpeed * DeltaSeconds;
		if (BoarProgress >= NumMugs)
		{
			BoarProgress = NumMugs;
			Finish(false);
			return;
		}
		if (FMath::FloorToInt32(BoarProgress) > Mug)
		{
			bBoarDrinking = false;
			TimeToBoarChange = FourFacingFearDrinking::ChangeDuration + 0.4f;
		}
	}

	// Breathes from time to time
	if (TimeToBoarChange <= 0.0f)
	{
		bBoarDrinking = !bBoarDrinking;
		TimeToBoarChange = bBoarDrinking ? FMath::FRandRange(1.0f, 2.2f) : FMath::FRandRange(0.5f, 1.1f);
	}
}

void ADrinkingDuel::Finish(bool bPlayerWins)
{
	bPlayerDrinking = false;
	bBoarDrinking = false;

	if (bPlayerWins)
	{
		TellResult(FString::Printf(TEXT("BOTTOMS UP! YOU WIN %d COINS!"), Bet), true);
	}
	else
	{
		TellResult(FString::Printf(TEXT("THE BOAR WAS THIRSTIER. YOU LOSE %d COINS."), Bet), false);
	}
	AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Drinker);
	if (PlayerInfo && bPlayerWins)
	{
		PlayerInfo->AddMoney(Bet * 2);
	}

	if (ABoar* Host = Find<ABoar>(GetWorld()))
	{
		const TCHAR* const WinLines[] = { TEXT("Mine was full of foam! FOAM!"), TEXT("Where do you even put it?!"), TEXT("I am driving tonight, that is why.") };
		const TCHAR* const LoseLines[] = { TEXT("Burp. Sorry. Not sorry."), TEXT("Next time I bring you a baby bottle."), TEXT("And that was my breakfast.") };
		Host->React(bPlayerWins ? EBoarEmote::Angry : EBoarEmote::Laugh, bPlayerWins ? WinLines[FMath::RandHelper(3)] : LoseLines[FMath::RandHelper(3)]);
	}

	SetState(EDrinkingState::Over);
	ClearChips();
}

void ADrinkingDuel::LeaveTable()
{
	if (AFourFacingFearPlayerController* PlayerController = IsValid(Drinker) ? Drinker->GetController<AFourFacingFearPlayerController>() : nullptr)
	{
		PlayerController->ClientIgnoreMoveInput(false);
	}

	Drinker = nullptr;
	bPlayerDrinking = false;
	bBoarDrinking = false;
	SetState(EDrinkingState::Idle);
}

void ADrinkingDuel::UpdateDuel(float DeltaSeconds)
{
	if (!IsPlaying())
	{
		return;
	}

	// The player has left the game, or the others came to save them
	if (!IsOwnerHere())
	{
		FinishBet(Bet);
		LeaveTable();
		return;
	}

	switch (State)
	{
	case EDrinkingState::Countdown:
		if (StateAge >= CountdownDuration)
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

	UpdateDrinking(DeltaSeconds);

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
	const bool bPlayerGulps = IsLocalDuel() ? bDrinking : bPlayerDrinking;
	PlayerGulpTime = bPlayerGulps ? PlayerGulpTime - DeltaSeconds : 0.12f;
	if (PlayerGulpTime <= 0.0f)
	{
		PlayerGulpTime = 0.36f;
		AHouseAmbience::PlayWorldSound(this, AHouseAmbience::LoadSound(TEXT("S_Gulp")), Table.TransformPosition(FourFacingFearDrinking::HighHand), 0.7f, FMath::FRandRange(0.95f, 1.15f));
	}

	BoarGulpTime = bBoarDrinking ? BoarGulpTime - DeltaSeconds : 0.12f;
	if (BoarGulpTime <= 0.0f && Boar)
	{
		BoarGulpTime = 0.5f;
		Boar->PlayVoice(TEXT("S_Gulp"), 0.8f);
	}

	// An empty mug flies over the shoulder. The boar burps every time
	const int32 PlayerMugs = FMath::FloorToInt32(IsLocalDuel() ? LocalProgress : PlayerProgress);
	if (PlayerMugs > ShownPlayerMugs)
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Plate"), Table.TransformPosition(FVector(-200.0, 40.0, 20.0)), 0.7f);
	}
	ShownPlayerMugs = PlayerMugs;

	const int32 BoarMugs = FMath::FloorToInt32(BoarProgress);
	if (BoarMugs > ShownBoarMugs)
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Plate"), Table.TransformPosition(FVector(190.0, -40.0, 20.0)), 0.7f);
		if (Boar)
		{
			Boar->PlayVoice(TEXT("S_Burp"));
		}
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
	const float Time = GetWorld()->GetTimeSeconds();

	// Up while drinking, down to breathe
	const bool bPlayerUp = State == EDrinkingState::Drink && (bLocal ? bDrinking : bPlayerDrinking);
	const bool bBoarUp = State == EDrinkingState::Drink && bBoarDrinking;
	PlayerRaise = FMath::FInterpTo(PlayerRaise, bPlayerUp ? 1.0f : 0.0f, DeltaSeconds, bLocal ? 14.0f : 9.0f);
	BoarRaise = FMath::FInterpTo(BoarRaise, bBoarUp ? 1.0f : 0.0f, DeltaSeconds, 8.0f);

	const float Progress = GetPlayerProgress();
	const float PlayerLevel = Progress >= NumMugs ? 0.0f : 1.0f - FMath::Frac(Progress);
	const float BoarLevel = ShownBoarProgress >= NumMugs - 0.01f ? 0.0f : 1.0f - FMath::Frac(ShownBoarProgress);

	// The mugs in the hands come from the tray
	const int32 PlayerTaken = bPlaying ? FMath::Min(NumMugs, FMath::FloorToInt32(Progress) + 1) : 0;
	const int32 BoarTaken = bPlaying ? FMath::Min(NumMugs, FMath::FloorToInt32(ShownBoarProgress) + 1) : 0;
	for (int32 Index = 0; Index < TrayMugs.Num(); ++Index)
	{
		TrayMugs[Index]->SetVisibility(Index / 2 >= (Index % 2 == 0 ? PlayerTaken : BoarTaken), true);
	}

	// Player: the lower the beer, the higher the bottom of the mug
	const double Raise = PlayerRaise;
	const FVector Shiver = BurpTime > 0.0f ? FVector(0.0, 0.0, 1.5 * FMath::Sin(Time * 55.0f)) : FVector::ZeroVector;
	const FVector Hand = FMath::Lerp(LowHand, HighHand, Raise) + Shiver;
	const FVector Forearm = FMath::Lerp(LowForearm, HighForearm, Raise).GetSafeNormal();
	const FVector Elbow = Hand + Forearm * ForearmLength;
	PlayerMug->SetRelativeLocationAndRotation(Hand - FVector(0.0, FMath::Lerp(LowHandle, HighHandle, Raise), 0.0), FRotator(-FMath::Lerp(35.0, 75.0, 1.0 - PlayerLevel) * Raise, 180.0, 0.0));
	PlayerGrip->SetRelativeLocationAndRotation(Elbow, FRotationMatrix::MakeFromZX(Hand - Elbow, FVector::ForwardVector).Rotator());
	PlayerSleeve->SetRelativeLocationAndRotation(Elbow, FRotationMatrix::MakeFromZX(PlayerShoulder - Elbow, FVector::ForwardVector).Rotator());
	PlayerMug->SetVisibility(bPlaying);
	PlayerGrip->SetVisibility(bPlaying);
	PlayerSleeve->SetVisibility(bPlaying);
	ShowBeer(PlayerBeer, PlayerLevel, bPlaying);

	if (Boar)
	{
		Boar->SetDrinking(bPlaying, BoarRaise);
		const bool bHoldsMug = bPlaying && Boar->IsHoldingMug();
		const FVector BoarHand = GetActorTransform().InverseTransformPosition(Boar->GetMugHand(BoarRaise));
		BoarMug->SetRelativeLocationAndRotation(BoarHand + FVector(0.0, LowHandle, 0.0), FRotator(-FMath::Lerp(40.0f, 80.0f, 1.0f - BoarLevel) * BoarRaise, 0.0f, 0.0f));
		BoarMug->SetVisibility(bHoldsMug);
		ShowBeer(BoarBeer, BoarLevel, bHoldsMug);
	}

	// The usual first person arms would be in the way
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const AFourFacingFearCharacter* LocalCharacter = PlayerController ? Cast<AFourFacingFearCharacter>(PlayerController->GetPawn()) : nullptr;
	const bool bHide = bPlaying && LocalCharacter && LocalCharacter == Drinker.Get();
	if (LocalCharacter && bHide != bHidesOwnArms)
	{
		bHidesOwnArms = bHide;
		LocalCharacter->GetFirstPersonMesh()->SetVisibility(!bHide);
	}
}

void ADrinkingDuel::AddSway(FMinimalViewInfo& OutView) const
{
	// A bit more after each mug, but never enough to hide the bar
	const float Time = GetWorld()->GetTimeSeconds();
	const float Strength = State == EDrinkingState::Countdown ? 0.0f : 1.0f + LocalProgress;
	const float Hiccup = FMath::Max(0.0f, 1.0f - HiccupAge / 0.25f);
	OutView.Rotation.Roll += 1.1f * Strength * FMath::Sin(Time * 1.3f);
	OutView.Rotation.Yaw += 0.7f * Strength * FMath::Sin(Time * 0.9f + 1.0f);
	OutView.Rotation.Pitch += 5.0f * PlayerRaise + 4.0f * Hiccup;
}
