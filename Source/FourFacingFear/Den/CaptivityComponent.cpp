// Four Facing Fear

#include "CaptivityComponent.h"
#include "Attic.h"
#include "Boar.h"
#include "BoarDen.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FourFacingFear.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearGameState.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "Puzzles/Cellar/CellarPuzzle.h"
#include "Puzzles/PuzzleBase.h"
#include "Puzzles/Salon/SalonPuzzle.h"
#include "Puzzles/Studio/StudioPuzzle.h"
#include "RescueHatch.h"
#include "TimerManager.h"
#include "World/Manor.h"

namespace FourFacingFearCaptivity
{
	const FLinearColor BadNews(1.0f, 0.25f, 0.2f);
	const FLinearColor GoodNews(0.35f, 1.0f, 0.4f);
	const FLinearColor Hint(1.0f, 0.8f, 0.45f);
}

UCaptivityComponent::UCaptivityComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f;
}

UCaptivityComponent* UCaptivityComponent::Get(const UWorld* World)
{
	const AGameModeBase* GameMode = World ? World->GetAuthGameMode() : nullptr;
	return GameMode ? GameMode->FindComponentByClass<UCaptivityComponent>() : nullptr;
}

TArray<AFourFacingFearCharacter*> UCaptivityComponent::GetPlayers(EPlayerPlace Place) const
{
	TArray<AFourFacingFearCharacter*> Players;
	for (TActorIterator<AFourFacingFearCharacter> It(GetWorld()); It; ++It)
	{
		const AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(*It);
		if (State && State->GetPlace() == Place)
		{
			Players.Add(*It);
		}
	}
	return Players;
}

bool UCaptivityComponent::IsAnyoneHeld() const
{
	return !GetPlayers(EPlayerPlace::Den).IsEmpty();
}

AFourFacingFearCharacter* UCaptivityComponent::PickVictim()
{
	TArray<AFourFacingFearCharacter*> Players = GetPlayers(EPlayerPlace::House);
	if (Players.Num() > 1)
	{
		Players.Remove(LastVictim.Get());
	}
	if (Players.IsEmpty() || !ADenActor::Find<ABoarDen>(GetWorld()))
	{
		return nullptr;
	}

	LastVictim = Players[FMath::RandHelper(Players.Num())];
	return LastVictim.Get();
}

void UCaptivityComponent::MovePlayer(AFourFacingFearCharacter* Character, const FTransform& Destination, EPlayerPlace NewPlace, const FString& Message, const FLinearColor& Color)
{
	AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Character);
	AFourFacingFearPlayerController* PlayerController = Character ? Character->GetController<AFourFacingFearPlayerController>() : nullptr;
	if (!State || !PlayerController)
	{
		return;
	}

	if (State->GetPlace() == EPlayerPlace::House)
	{
		HomeTransforms.Add(State, GetHome(Character));
	}
	Character->StopHiding(false);
	State->SetPlace(NewPlace);

	const float FadeDuration = 0.25f;
	PlayerController->ClientSetCameraFade(true, FColor::Black, FVector2D(0.0, 1.0), FadeDuration, false, true);

	const TWeakObjectPtr<AFourFacingFearCharacter> WeakCharacter = Character;
	const TWeakObjectPtr<AFourFacingFearPlayerController> WeakController = PlayerController;
	FTimerHandle MoveTimerHandle;
	GetWorld()->GetTimerManager().SetTimer(MoveTimerHandle, FTimerDelegate::CreateWeakLambda(this, [WeakCharacter, WeakController, Destination, Message, Color]()
	{
		AFourFacingFearCharacter* MovedCharacter = WeakCharacter.Get();
		AFourFacingFearPlayerController* MovedController = WeakController.Get();
		if (!MovedCharacter || !MovedController)
		{
			return;
		}

		const FRotator Rotation = Destination.Rotator();
		MovedCharacter->StopStunt();
		MovedCharacter->GetCharacterMovement()->StopMovementImmediately();

		// Try to find a free spot first
		if (!MovedCharacter->TeleportTo(Destination.GetLocation(), Rotation))
		{
			MovedCharacter->TeleportTo(Destination.GetLocation(), Rotation, false, true);
		}
		MovedController->ClientSetRotation(Rotation);
		MovedController->ClientSetCameraFade(true, FColor::Black, FVector2D(1.0, 0.0), 1.5f);
		MovedController->ClientShowMessage(Message, Color);
	}), FadeDuration + 0.35f, false);
}

FTransform UCaptivityComponent::GetHome(const AFourFacingFearCharacter* Character) const
{
	const ACellarPuzzle* Cellar = ADenActor::Find<ACellarPuzzle>(GetWorld());
	if (Cellar && Cellar->Contains(Character->GetActorLocation()))
	{
		// Nobody wakes up in the arms of the creature
		return Cellar->GetArrival(FMath::RandHelper(4));
	}
	const AStudioPuzzle* Studio = ADenActor::Find<AStudioPuzzle>(GetWorld());
	if (Studio && Studio->Contains(Character->GetActorLocation()))
	{
		return Studio->GetArrival(FMath::RandHelper(4));
	}
	const ASalonPuzzle* Salon = ADenActor::Find<ASalonPuzzle>(GetWorld());
	if (Salon && Salon->Contains(Character->GetActorLocation()))
	{
		return Salon->GetArrival(FMath::RandHelper(4));
	}
	return FTransform(FRotator(0.0, Character->GetControlRotation().Yaw, 0.0), Character->GetActorLocation());
}

void UCaptivityComponent::GoToCellar()
{
	ACellarPuzzle* Cellar = ADenActor::Find<ACellarPuzzle>(GetWorld());
	if (!Cellar || Cellar->IsOpen())
	{
		return;
	}

	Cellar->Open();
	int32 Index = 0;
	for (AFourFacingFearCharacter* Character : GetPlayers(EPlayerPlace::House))
	{
		MovePlayer(Character, Cellar->GetArrival(Index++), EPlayerPlace::House, TEXT("THE CELLAR. SPLIT UP, AND USE YOUR RADIOS."), FourFacingFearCaptivity::Hint);
	}
}

void UCaptivityComponent::JoinCellar(AFourFacingFearCharacter* Character, const FString& Message)
{
	const ACellarPuzzle* Cellar = ADenActor::Find<ACellarPuzzle>(GetWorld());
	const AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Character);
	if (Cellar && State && State->GetPlace() == EPlayerPlace::House)
	{
		MovePlayer(Character, Cellar->GetArrival(FMath::RandHelper(4)), EPlayerPlace::House, Message, FourFacingFearCaptivity::Hint);
	}
}

void UCaptivityComponent::GoToStudio()
{
	AStudioPuzzle* Studio = ADenActor::Find<AStudioPuzzle>(GetWorld());
	if (!Studio || Studio->IsOpen())
	{
		return;
	}

	Studio->Open();
	int32 Index = 0;
	for (AFourFacingFearCharacter* Character : GetPlayers(EPlayerPlace::House))
	{
		MovePlayer(Character, Studio->GetArrival(Index++), EPlayerPlace::House, TEXT("THE PHOTO STUDIO. SMILE!"), FourFacingFearCaptivity::Hint);
	}
}

void UCaptivityComponent::JoinStudio(AFourFacingFearCharacter* Character, const FString& Message)
{
	const AStudioPuzzle* Studio = ADenActor::Find<AStudioPuzzle>(GetWorld());
	const AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Character);
	if (Studio && State && State->GetPlace() == EPlayerPlace::House)
	{
		MovePlayer(Character, Studio->GetArrival(FMath::RandHelper(4)), EPlayerPlace::House, Message, FourFacingFearCaptivity::Hint);
	}
}

bool UCaptivityComponent::GoToSalon()
{
	ASalonPuzzle* Salon = ADenActor::Find<ASalonPuzzle>(GetWorld());
	if (!Salon)
	{
		return false;
	}
	if (!Salon->IsOpen())
	{
		Salon->Open();
		int32 Index = 0;
		for (AFourFacingFearCharacter* Character : GetPlayers(EPlayerPlace::House))
		{
			MovePlayer(Character, Salon->GetArrival(Index++), EPlayerPlace::House, TEXT("MOMO'S LIVING ROOM. BRING WHAT IS ASKED TO THE DOORMAT."), FourFacingFearCaptivity::Hint);
		}
	}
	return true;
}

void UCaptivityComponent::JoinOthers(AFourFacingFearCharacter* Character)
{
	const AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Character);
	if (!State || State->GetPlace() != EPlayerPlace::House)
	{
		return;
	}
	const FString Message = TEXT("WELCOME BACK. THE OTHERS ARE HERE.");

	// Everybody else is looking for the captives
	const AAttic* Attic = ADenActor::Find<AAttic>(GetWorld());
	const int32 NumRescuers = GetPlayers(EPlayerPlace::Attic).Num();
	if (Attic && !bEscaping && NumRescuers > 0 && GetPlayers(EPlayerPlace::House).Num() <= 1)
	{
		MovePlayer(Character, Attic->GetArrival(NumRescuers), EPlayerPlace::Attic, Message, FourFacingFearCaptivity::Hint);
		return;
	}

	// The last puzzle that has been opened. Nothing to do during the first one
	const ASalonPuzzle* Salon = ADenActor::Find<ASalonPuzzle>(GetWorld());
	const AStudioPuzzle* Studio = ADenActor::Find<AStudioPuzzle>(GetWorld());
	const ACellarPuzzle* Cellar = ADenActor::Find<ACellarPuzzle>(GetWorld());
	const int32 Place = FMath::RandHelper(4);
	if (Salon && Salon->IsOpen())
	{
		MovePlayer(Character, Salon->GetArrival(Place), EPlayerPlace::House, Message, FourFacingFearCaptivity::Hint);
	}
	else if (Studio && Studio->IsOpen())
	{
		MovePlayer(Character, Studio->GetArrival(Place), EPlayerPlace::House, Message, FourFacingFearCaptivity::Hint);
	}
	else if (Cellar && Cellar->IsOpen())
	{
		MovePlayer(Character, Cellar->GetArrival(Place), EPlayerPlace::House, Message, FourFacingFearCaptivity::Hint);
	}
}

void UCaptivityComponent::SkipPuzzle()
{
	ASalonPuzzle* Salon = ADenActor::Find<ASalonPuzzle>(GetWorld());
	if (Salon && Salon->IsOpen())
	{
		// One thing at a time
		Salon->Skip();
		return;
	}

	AStudioPuzzle* Studio = ADenActor::Find<AStudioPuzzle>(GetWorld());
	if (Studio && Studio->IsOpen())
	{
		// One picture at a time
		Studio->Skip();
		return;
	}

	ACellarPuzzle* Cellar = ADenActor::Find<ACellarPuzzle>(GetWorld());
	if (Cellar && Cellar->IsOpen())
	{
		if (!Cellar->IsSolved())
		{
			Cellar->Skip();
		}
		GoToStudio();
		return;
	}

	for (TActorIterator<APuzzleBase> It(GetWorld()); It; ++It)
	{
		if (*It != Cellar && *It != Studio && *It != Salon)
		{
			It->Skip();
		}
	}

	// The ones who are held will come back in the house, and join the others from there
	GoToCellar();
}

void UCaptivityComponent::TakePlayer(AFourFacingFearCharacter* Character, const FString& Message)
{
	const ABoarDen* Den = ADenActor::Find<ABoarDen>(GetWorld());
	AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Character);
	if (!Den || !State || State->GetPlace() == EPlayerPlace::Den || bEscaping)
	{
		return;
	}

	if (State->GetMoney() < AFourFacingFearPlayerState::StartMoney)
	{
		State->AddMoney(AFourFacingFearPlayerState::StartMoney - State->GetMoney());
	}

	const int32 Index = GetPlayers(EPlayerPlace::Den).Num();
	MovePlayer(Character, Den->GetArrival(Index), EPlayerPlace::Den, Message, FourFacingFearCaptivity::BadNews);

	// The rules of the house, once the first message is over
	FTimerHandle WelcomeTimerHandle;
	GetWorld()->GetTimerManager().SetTimer(WelcomeTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (ABoar* Boar = ADenActor::Find<ABoar>(GetWorld()))
		{
			Boar->React(EBoarEmote::Laugh, FString::Printf(TEXT("Win %d {coin}, and the door behind you is yours. Pick a game!"), AFourFacingFearPlayerState::ReleasePrice));
		}
	}), 4.5f, false);

	for (AFourFacingFearCharacter* Other : GetPlayers(EPlayerPlace::House))
	{
		if (AFourFacingFearPlayerController* PlayerController = Other->GetController<AFourFacingFearPlayerController>())
		{
			PlayerController->ClientShowMessage(FString::Printf(TEXT("%s IS GONE."), *State->GetPlayerName()), FourFacingFearCaptivity::BadNews);
		}
	}
}

void UCaptivityComponent::SendHome(AFourFacingFearCharacter* Character, const FString& Message)
{
	const AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Character);
	if (!State || State->GetPlace() == EPlayerPlace::House)
	{
		return;
	}

	const FTransform* Home = HomeTransforms.Find(TWeakObjectPtr<AFourFacingFearPlayerState>(const_cast<AFourFacingFearPlayerState*>(State)));
	if (Home)
	{
		// Copied, the map may change
		const FTransform Destination = *Home;
		MovePlayer(Character, Destination, EPlayerPlace::House, Message, FourFacingFearCaptivity::GoodNews);
	}
}

void UCaptivityComponent::ReleasePlayer(AFourFacingFearCharacter* Character, const FString& Message)
{
	SendHome(Character, Message);
}

void UCaptivityComponent::StartRescue()
{
	AAttic* Attic = ADenActor::Find<AAttic>(GetWorld());
	if (bEscaping || !IsAnyoneHeld())
	{
		return;
	}
	if (!Attic)
	{
		UE_LOG(LogFourFacingFear, Error, TEXT("There is no attic: everybody goes home."));
		SendEveryoneHome();
		return;
	}

	// Someone may already be up there
	int32 Index = GetPlayers(EPlayerPlace::Attic).Num();
	if (Index == 0)
	{
		Attic->Open();
	}

	for (AFourFacingFearCharacter* Character : GetPlayers(EPlayerPlace::House))
	{
		MovePlayer(Character, Attic->GetArrival(Index++), EPlayerPlace::Attic, TEXT("THE BOAR IS UNDER YOUR FEET. PUSH THE PIANO ABOVE HIM."), FourFacingFearCaptivity::Hint);
	}
	for (AFourFacingFearCharacter* Character : GetPlayers(EPlayerPlace::Den))
	{
		if (AFourFacingFearPlayerController* PlayerController = Character->GetController<AFourFacingFearPlayerController>())
		{
			PlayerController->ClientShowMessage(TEXT("YOUR FRIENDS ARE IN THE CEILING! PLAY, SO THAT HE DOES NOT HEAR THEM."), FourFacingFearCaptivity::GoodNews);
		}
	}
}

void UCaptivityComponent::HandleBoarStunned()
{
	bEscaping = true;
	GetWorld()->GetTimerManager().SetTimer(EscapeTimerHandle, this, &UCaptivityComponent::SendEveryoneHome, AAttic::StunDuration, false);
}

void UCaptivityComponent::LeaveWithRope(AFourFacingFearCharacter* Character, float Delay)
{
	FTimerHandle ClimbTimerHandle;
	GetWorld()->GetTimerManager().SetTimer(ClimbTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this, WeakCharacter = TWeakObjectPtr<AFourFacingFearCharacter>(Character)]()
	{
		if (WeakCharacter.IsValid())
		{
			SendHome(WeakCharacter.Get(), TEXT("YOU ARE OUT!"));
		}
	}), Delay, false);
}

void UCaptivityComponent::SendEveryoneHome()
{
	for (const EPlayerPlace Place : { EPlayerPlace::Den, EPlayerPlace::Attic })
	{
		for (AFourFacingFearCharacter* Character : GetPlayers(Place))
		{
			SendHome(Character, TEXT("TOGETHER AGAIN."));
		}
	}

	bEscaping = false;
	GetWorld()->GetTimerManager().ClearTimer(EscapeTimerHandle);

	// Once the screens are black
	if (AAttic* Attic = ADenActor::Find<AAttic>(GetWorld()))
	{
		FTimerHandle CloseTimerHandle;
		GetWorld()->GetTimerManager().SetTimer(CloseTimerHandle, Attic, &AAttic::Close, 1.0f, false);
	}
}

bool UCaptivityComponent::IsHouseStuck(const TArray<AFourFacingFearCharacter*>& Players) const
{
	if (Players.Num() == 1)
	{
		return true;
	}

	for (TActorIterator<APuzzleBase> It(GetWorld()); It; ++It)
	{
		if (!It->IsSolved() && !It->CanBeSolvedBy(Players))
		{
			return true;
		}
	}
	return false;
}

FTransform UCaptivityComponent::GetHatchPlace(const AFourFacingFearCharacter* Character) const
{
	const FVector Location = Character->GetActorLocation();
	const ACellarPuzzle* Cellar = ADenActor::Find<ACellarPuzzle>(GetWorld());
	if (Cellar && Cellar->Contains(Location))
	{
		return Cellar->GetHatchPlace();
	}
	const AStudioPuzzle* Studio = ADenActor::Find<AStudioPuzzle>(GetWorld());
	if (Studio && Studio->Contains(Location))
	{
		return Studio->GetHatchPlace();
	}
	const ASalonPuzzle* Salon = ADenActor::Find<ASalonPuzzle>(GetWorld());
	if (Salon && Salon->Contains(Location))
	{
		return Salon->GetHatchPlace();
	}
	if (const AManor* Manor = ADenActor::Find<AManor>(GetWorld()))
	{
		return Manor->GetHatchPlace(Location);
	}
	return FTransform(Location - FVector(0.0, 0.0, Character->GetDefaultHalfHeight()));
}

void UCaptivityComponent::UpdateHatches(float DeltaTime)
{
	const TArray<AFourFacingFearCharacter*> Players = GetPlayers(EPlayerPlace::House);
	const bool bRescueStarted = !GetPlayers(EPlayerPlace::Attic).IsEmpty();
	const bool bNeeded = !Players.IsEmpty() && !bEscaping && IsAnyoneHeld() && (bRescueStarted || IsHouseStuck(Players));

	StuckDuration = bNeeded ? StuckDuration + DeltaTime : 0.0f;

	if (!bNeeded)
	{
		for (ARescueHatch* Hatch : Hatches)
		{
			if (IsValid(Hatch))
			{
				Hatch->Destroy();
			}
		}
		Hatches.Reset();
		return;
	}
	if (StuckDuration < HatchDelay)
	{
		return;
	}

	// One in each place where somebody is
	const bool bFirst = Hatches.IsEmpty();
	for (const AFourFacingFearCharacter* Character : Players)
	{
		const FTransform Place = GetHatchPlace(Character);
		const bool bOpened = Hatches.ContainsByPredicate([&Place](const ARescueHatch* Hatch) { return IsValid(Hatch) && FVector::Dist(Hatch->GetActorLocation(), Place.GetLocation()) < 300.0; });
		if (bOpened)
		{
			continue;
		}

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ARescueHatch* Hatch = GetWorld()->SpawnActor<ARescueHatch>(Place.GetLocation(), Place.Rotator(), SpawnParameters))
		{
			Hatch->OnUsed.AddUObject(this, &UCaptivityComponent::HandleHatchUsed);
			Hatches.Add(Hatch);
		}
	}

	if (bFirst && !Hatches.IsEmpty())
	{
		const FString Message = FString::Printf(TEXT("A TRAPDOOR HAS OPENED. GO SAVE %s!"), *ARescueHatch::GetCaptives(GetWorld()));
		for (const AFourFacingFearCharacter* Character : Players)
		{
			if (AFourFacingFearPlayerController* PlayerController = Character->GetController<AFourFacingFearPlayerController>())
			{
				PlayerController->ClientShowMessage(Message, FourFacingFearCaptivity::Hint);
			}
		}
	}
}

void UCaptivityComponent::HandleHatchUsed(AInteractiveSpot* Spot, APawn* Player)
{
	StartRescue();
}

void UCaptivityComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const AFourFacingFearGameState* EscapeState = GetWorld()->GetGameState<AFourFacingFearGameState>();
	if (!EscapeState || !EscapeState->IsRunInProgress())
	{
		return;
	}

	// The captives left on their own while the others were looking for them
	if (!bEscaping && !IsAnyoneHeld() && !GetPlayers(EPlayerPlace::Attic).IsEmpty())
	{
		SendEveryoneHome();
	}

	// The last one has climbed the rope
	if (bEscaping && !IsAnyoneHeld() && GetPlayers(EPlayerPlace::Attic).IsEmpty())
	{
		SendEveryoneHome();
	}

	UpdateHatches(DeltaTime);
}
