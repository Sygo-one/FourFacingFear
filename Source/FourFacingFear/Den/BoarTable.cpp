// Four Facing Fear

#include "BoarTable.h"
#include "ArmWrestling.h"
#include "BlackjackTable.h"
#include "Boar.h"
#include "CaptivityComponent.h"
#include "DrinkingDuel.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerState.h"
#include "Interaction/InteractiveSpot.h"
#include "SpyScreen.h"

namespace FourFacingFearBoarTable
{
	/** Same place as in the mesh of the table */
	const FVector BoxLocation(-8.0, 108.0, 92.0);

	/** The rest of the den, from the table */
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
		PaySpot = AInteractiveSpot::SpawnOn(this, FourFacingFearBoarTable::BoxLocation, FVector(34.0, 46.0, 24.0),
			FString::Printf(TEXT("Pay %d and leave"), AFourFacingFearPlayerState::ReleasePrice));
		PaySpot->OnUsed.AddUObject(this, &ABoarTable::HandlePay);

		const FTransform& Table = GetActorTransform();
		const FRotator Rotation = GetActorRotation();
		GetWorld()->SpawnActor<AArmWrestling>(GetActorLocation(), Rotation);
		GetWorld()->SpawnActor<ADrinkingDuel>(GetActorLocation(), Rotation);
		GetWorld()->SpawnActor<ABlackjackTable>(Table.TransformPosition(FourFacingFearBoarTable::BlackjackLocation), Rotation);
		GetWorld()->SpawnActor<ASpyScreen>(Table.TransformPosition(FourFacingFearBoarTable::ScreenLocation), Rotation + FourFacingFearBoarTable::ScreenRotation);
	}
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
