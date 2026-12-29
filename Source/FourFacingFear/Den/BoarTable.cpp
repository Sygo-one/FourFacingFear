// Four Facing Fear

#include "BoarTable.h"
#include "ArmWrestling.h"
#include "Boar.h"
#include "CaptivityComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace FourFacingFearBoarTable
{
	/** Same places as in the mesh of the table */
	const FVector BoxLocation(-8.0, 108.0, 92.0);
	const FVector TrayLocation(-12.0, -108.0, 87.0);
	const FVector CardsLocation(-12.0, -70.0, 87.0);
}

ABoarTable::ABoarTable()
{
	PrimaryActorTick.bCanEverTick = true;

	AddMesh(TEXT("Table"), TEXT("BoarTable"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Coin = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Coin"));
	Coin->SetupAttachment(DenRoot);
	Coin->SetStaticMesh(CylinderMesh.Object);
	Coin->SetRelativeLocation(FourFacingFearBoarTable::TrayLocation);
	Coin->SetRelativeScale3D(FVector(0.09, 0.09, 0.008));
	Coin->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	Sign = AddText(TEXT("Sign"), FourFacingFearBoarTable::TrayLocation + FVector(20.0, 0.0, 42.0), FRotator(0.0, 180.0, 0.0), 7.0f);
}

void ABoarTable::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABoarTable, TeammateName);
}

void ABoarTable::BeginPlay()
{
	Super::BeginPlay();

	Coin->SetMaterial(0, LoadMaterial(TEXT("Gold")));
	OnRep_TeammateName();

	if (HasAuthority())
	{
		PaySpot = AInteractiveSpot::SpawnOn(this, FourFacingFearBoarTable::BoxLocation, FVector(34.0, 46.0, 24.0),
			FString::Printf(TEXT("Pay %d and leave"), AFourFacingFearPlayerState::ReleasePrice));
		PaySpot->OnUsed.AddUObject(this, &ABoarTable::HandlePay);

		PickSpot = AInteractiveSpot::SpawnOn(this, FourFacingFearBoarTable::CardsLocation, FVector(40.0, 28.0, 14.0), FString());
		PickSpot->OnUsed.AddUObject(this, &ABoarTable::HandlePickTeammate);

		FlipSpot = AInteractiveSpot::SpawnOn(this, FourFacingFearBoarTable::TrayLocation, FVector(40.0, 44.0, 14.0), FString());
		FlipSpot->OnUsed.AddUObject(this, &ABoarTable::HandleFlip);

		GetWorld()->SpawnActor<AArmWrestling>(GetActorLocation(), GetActorRotation());

		Refresh();
		GetWorldTimerManager().SetTimer(RefreshTimerHandle, this, &ABoarTable::Refresh, 0.5f, true);
	}
}

TArray<AFourFacingFearPlayerState*> ABoarTable::GetTeammates() const
{
	TArray<AFourFacingFearPlayerState*> Teammates;
	if (const AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		for (APlayerState* PlayerState : GameState->PlayerArray)
		{
			AFourFacingFearPlayerState* State = Cast<AFourFacingFearPlayerState>(PlayerState);
			if (State && State->GetPawn() && State->GetPlace() != EPlayerPlace::Den)
			{
				Teammates.Add(State);
			}
		}
	}
	return Teammates;
}

void ABoarTable::Refresh()
{
	if (bFlipping)
	{
		return;
	}

	const TArray<AFourFacingFearPlayerState*> Teammates = GetTeammates();
	if (!Teammates.Contains(Teammate.Get()))
	{
		Teammate = Teammates.IsEmpty() ? nullptr : Teammates[0];
	}

	const FString NewName = Teammate.IsValid() ? Teammate->GetPlayerName() : FString();
	if (NewName != TeammateName)
	{
		TeammateName = NewName;
		OnRep_TeammateName();
	}

	PickSpot->SetPrompt(Teammates.Num() > 1 ? TEXT("Bet another teammate") : TEXT(""));
	FlipSpot->SetPrompt(Teammate.IsValid()
		? FString::Printf(TEXT("Double or nothing: you leave, or %s joins you"), *NewName)
		: FString(TEXT("Nobody left to bet: you are all here")));
}

void ABoarTable::HandlePay(AInteractiveSpot* Spot, APawn* Player)
{
	AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Player);
	UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	if (!State || !Captivity || State->GetPlace() != EPlayerPlace::Den || (bFlipping && Flipper == Player))
	{
		return;
	}

	ABoar* Boar = Find<ABoar>(GetWorld());
	const int32 MissingMoney = AFourFacingFearPlayerState::ReleasePrice - State->GetMoney();

	if (MissingMoney > 0)
	{
		if (Boar)
		{
			Boar->React(EBoarEmote::Grunt, FString::Printf(TEXT("You are %d short. Back to work."), MissingMoney));
		}
		return;
	}

	State->AddMoney(-AFourFacingFearPlayerState::ReleasePrice);
	Captivity->ReleasePlayer(Cast<AFourFacingFearCharacter>(Player), TEXT("YOU PAID. THE BOAR LETS YOU GO."));

	if (Boar)
	{
		Boar->React(EBoarEmote::Grunt, TEXT("A deal is a deal. Come back soon!"));
	}
}

void ABoarTable::HandlePickTeammate(AInteractiveSpot* Spot, APawn* Player)
{
	const TArray<AFourFacingFearPlayerState*> Teammates = GetTeammates();
	if (!bFlipping && !Teammates.IsEmpty())
	{
		Teammate = Teammates[(Teammates.IndexOfByKey(Teammate.Get()) + 1) % Teammates.Num()];
		Refresh();
	}
}

void ABoarTable::HandleFlip(AInteractiveSpot* Spot, APawn* Player)
{
	Refresh();

	const AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Player);
	if (bFlipping || !Teammate.IsValid() || !State || State->GetPlace() != EPlayerPlace::Den)
	{
		return;
	}

	bFlipping = true;
	Flipper = Player;
	PickSpot->SetPrompt(FString());
	FlipSpot->SetPrompt(FString());

	MulticastFlip(FMath::RandBool());
	GetWorldTimerManager().SetTimer(FlipTimerHandle, this, &ABoarTable::FinishFlip, FlipDuration + 1.2f, false);
}

void ABoarTable::MulticastFlip_Implementation(bool bNewWin)
{
	bWin = bNewWin;
	FlipTime = 0.0f;
	bResultShown = false;
	SetSign(TEXT("..."), FColor::White);
	AHouseAmbience::PlayWorldSound(this, TEXT("S_Coin"), Coin->GetComponentLocation());
}

void ABoarTable::FinishFlip()
{
	bFlipping = false;

	AFourFacingFearCharacter* Player = Cast<AFourFacingFearCharacter>(Flipper.Get());
	const AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Player);
	UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	ABoar* Boar = Find<ABoar>(GetWorld());

	// The rescuers may have arrived in the meantime
	if (State && Captivity && State->GetPlace() == EPlayerPlace::Den)
	{
		if (bWin)
		{
			Captivity->ReleasePlayer(Player, TEXT("LUCKY YOU. THE BOAR LETS YOU GO."));
			if (Boar)
			{
				Boar->React(EBoarEmote::Angry, TEXT("WHAT?! Best of three!"));
			}
		}
		else if (Teammate.IsValid() && Teammate->GetPlace() != EPlayerPlace::Den)
		{
			AFourFacingFearCharacter* Victim = Cast<AFourFacingFearCharacter>(Teammate->GetPawn());
			Captivity->TakePlayer(Victim, FString::Printf(TEXT("%s BET YOU ON A COIN FLIP. AND LOST."), *State->GetPlayerName()));
			if (Boar)
			{
				Boar->React(EBoarEmote::Laugh, FString::Printf(TEXT("%s! Come in, there is room for everyone!"), *Teammate->GetPlayerName()));
			}
		}
	}

	Flipper = nullptr;
	Refresh();
}

void ABoarTable::OnRep_TeammateName()
{
	// Never hides the result of a flip
	if (bResultShown)
	{
		SetSign(TeammateName.IsEmpty() ? FString(TEXT("DOUBLE OR NOTHING")) : FString::Printf(TEXT("DOUBLE OR NOTHING<br>YOUR BET: %s"), *TeammateName), FColor(255, 190, 90));
	}
}

void ABoarTable::SetSign(const FString& Text, const FColor& Color)
{
	Sign->SetText(FText::FromString(Text));
	Sign->SetTextRenderColor(Color);
}

void ABoarTable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (FlipTime > FlipDuration + 2.5f)
	{
		return;
	}
	FlipTime += DeltaSeconds;
	if (FlipTime > FlipDuration + 2.5f)
	{
		OnRep_TeammateName();
	}

	const float Alpha = FMath::Clamp(FlipTime / FlipDuration, 0.0f, 1.0f);
	const float Height = 85.0f * 4.0f * Alpha * (1.0f - Alpha);
	Coin->SetRelativeLocation(FourFacingFearBoarTable::TrayLocation + FVector(0.0, 0.0, Height));
	Coin->SetRelativeRotation(FRotator(360.0f * 9.0f * Alpha, 0.0f, 0.0f));

	if (Alpha >= 1.0f && !bResultShown)
	{
		bResultShown = true;
		SetSign(bWin ? TEXT("FREE!") : TEXT("TRAPPED!"), bWin ? FColor(60, 255, 80) : FColor(255, 50, 35));
		AHouseAmbience::PlayWorldSound(this, bWin ? TEXT("S_Win") : TEXT("S_Lose"), Coin->GetComponentLocation(), 0.7f);
	}
}
