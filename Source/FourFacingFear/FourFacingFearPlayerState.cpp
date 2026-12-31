// Four Facing Fear

#include "FourFacingFearPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

void AFourFacingFearPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFourFacingFearPlayerState, Place);
	DOREPLIFETIME(AFourFacingFearPlayerState, Money);
	DOREPLIFETIME(AFourFacingFearPlayerState, bOnRadio);
	DOREPLIFETIME(AFourFacingFearPlayerState, Look);
	DOREPLIFETIME(AFourFacingFearPlayerState, bHasLook);
}

AFourFacingFearPlayerState* AFourFacingFearPlayerState::Get(const APawn* Pawn)
{
	return Pawn ? Pawn->GetPlayerState<AFourFacingFearPlayerState>() : nullptr;
}

EPlayerPlace AFourFacingFearPlayerState::GetLocalPlace(const UWorld* World)
{
	const APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
	const AFourFacingFearPlayerState* State = PlayerController ? PlayerController->GetPlayerState<AFourFacingFearPlayerState>() : nullptr;
	return State ? State->Place : EPlayerPlace::House;
}

void AFourFacingFearPlayerState::SetPlace(EPlayerPlace NewPlace)
{
	if (HasAuthority())
	{
		Place = NewPlace;
		ForceNetUpdate();
	}
}

void AFourFacingFearPlayerState::SetOnRadio(bool bNewOnRadio)
{
	if (HasAuthority() && bOnRadio != bNewOnRadio)
	{
		bOnRadio = bNewOnRadio;
		ForceNetUpdate();
	}
}

void AFourFacingFearPlayerState::SetLook(const FPlayerLook& NewLook)
{
	if (HasAuthority())
	{
		Look = NewLook;
		bHasLook = true;
		ForceNetUpdate();
	}
}

void AFourFacingFearPlayerState::AddMoney(int32 Amount)
{
	if (HasAuthority() && Amount != 0)
	{
		const int32 OldMoney = Money;
		Money = FMath::Max(0, Money + Amount);
		OnRep_Money(OldMoney);

		// Player states are not updated often on their own
		ForceNetUpdate();
	}
}

void AFourFacingFearPlayerState::OnRep_Money(int32 OldMoney)
{
	LastChange = Money - OldMoney;
	LastChangeTime = GetWorld()->GetTimeSeconds();
}
