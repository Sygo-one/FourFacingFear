// Four Facing Fear

#include "BoarTable.h"
#include "ArmWrestling.h"
#include "Attic.h"
#include "BlackjackTable.h"
#include "Boar.h"
#include "CaptivityComponent.h"
#include "DenSigns.h"
#include "DrinkingDuel.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerState.h"
#include "Interaction/InteractiveSpot.h"
#include "SpyScreen.h"
#include "TimerManager.h"

namespace FourFacingFearBoarTable
{
	/** The rest of the den, from the table */
	const FVector DoorstepLocation(-760.0, 0.0, 0.0);
	const FVector DoorLocation(-744.0, 0.0, 115.0);
	const FVector BlackjackLocation(40.0, -300.0, 0.0);
	const FVector ScreenLocation(-530.0, 400.0, 0.0);
	const FRotator ScreenRotation(0.0, -90.0, 0.0);
}

ABoarTable::ABoarTable()
{
	AddMesh(TEXT("Table"), TEXT("BoarTable"));
}

void ABoarTable::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		PaySpot = AInteractiveSpot::SpawnOn(this, FourFacingFearBoarTable::DoorLocation, FVector(24.0, 140.0, 225.0), FString());
		PaySpot->SetBoard(FourFacingFearBoarTable::DoorLocation + FVector(16.0, 0.0, 15.0), 0.0);
		PaySpot->OnUsed.AddUObject(this, &ABoarTable::HandlePay);
		RefreshPayPrompt();
		GetWorldTimerManager().SetTimer(PayTimerHandle, this, &ABoarTable::RefreshPayPrompt, 0.5f, true);

		const FTransform& Table = GetActorTransform();
		const FRotator Rotation = GetActorRotation();
		GetWorld()->SpawnActor<ADenSigns>(Table.TransformPosition(FourFacingFearBoarTable::DoorstepLocation), Rotation);
		GetWorld()->SpawnActor<AArmWrestling>(GetActorLocation(), Rotation);
		GetWorld()->SpawnActor<ADrinkingDuel>(GetActorLocation(), Rotation);
		GetWorld()->SpawnActor<ABlackjackTable>(Table.TransformPosition(FourFacingFearBoarTable::BlackjackLocation), Rotation);
		GetWorld()->SpawnActor<ASpyScreen>(Table.TransformPosition(FourFacingFearBoarTable::ScreenLocation), Rotation + FourFacingFearBoarTable::ScreenRotation);
	}
}

FVector ABoarTable::GetWayOut() const
{
	return GetActorTransform().TransformPosition(FourFacingFearBoarTable::DoorLocation);
}

void ABoarTable::RefreshPayPrompt()
{
	// Nobody can take the money of a boar under a piano
	const AAttic* Attic = Find<AAttic>(GetWorld());
	const bool bOpen = Attic && Attic->IsBoarStunned();
	PaySpot->SetPrompt(bOpen ? FString() : FString::Printf(TEXT("Pay %d {coin} and leave"), AFourFacingFearPlayerState::ReleasePrice));
	PaySpot->SetActorEnableCollision(!bOpen);
}

void ABoarTable::HandlePay(AInteractiveSpot* Spot, APawn* Player)
{
	AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Player);
	UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	if (!State || !Captivity || State->GetPlace() != EPlayerPlace::Den)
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
