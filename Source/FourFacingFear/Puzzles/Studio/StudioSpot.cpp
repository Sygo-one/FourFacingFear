// Four Facing Fear

#include "StudioSpot.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "StudioPuzzle.h"

AStudioSpot::AStudioSpot()
{
	bReplicates = true;
	bAlwaysRelevant = true;

	// Only stops the interaction trace
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionObjectType(ECC_WorldDynamic);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetRootComponent(Box);
	OnRep_Size();
}

void AStudioSpot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AStudioSpot, Size);
	DOREPLIFETIME(AStudioSpot, Kind);
	DOREPLIFETIME(AStudioSpot, Index);
}

AStudioSpot* AStudioSpot::SpawnOn(AStudioPuzzle* Studio, EStudioSpot SpotKind, int32 SpotIndex, const FVector& Location, const FVector& SpotSize)
{
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = Studio;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FVector WorldLocation = Studio->GetActorTransform().TransformPosition(Location);
	AStudioSpot* Spot = Studio->GetWorld()->SpawnActor<AStudioSpot>(WorldLocation, Studio->GetActorRotation(), SpawnParameters);
	if (Spot)
	{
		Spot->Size = SpotSize;
		Spot->Kind = SpotKind;
		Spot->Index = SpotIndex;
		Spot->OnRep_Size();
	}
	return Spot;
}

void AStudioSpot::OnRep_Size()
{
	Box->SetBoxExtent(Size * 0.5);
}

bool AStudioSpot::IsOnFigure() const
{
	const AStudioPuzzle* Studio = Cast<AStudioPuzzle>(GetOwner());
	return Studio && Kind == EStudioSpot::Place && Studio->IsPlaceTaken(Index);
}

void AStudioSpot::Interact_Implementation(APawn* InstigatorPawn)
{
	AStudioPuzzle* Studio = Cast<AStudioPuzzle>(GetOwner());
	AFourFacingFearCharacter* Player = Cast<AFourFacingFearCharacter>(InstigatorPawn);
	if (!Studio || !Player)
	{
		return;
	}

	// The objects first. Nothing else can be done at the same time, except on a figure
	const FString Grab = Studio->Describe(Kind, Index, Player, true);
	const bool bGrabs = !Grab.IsEmpty() && !Grab.StartsWith(TEXT("!"));
	if (bGrabs || !IsOnFigure())
	{
		Studio->Use(Kind, Index, Player, bGrabs);
	}
}

void AStudioSpot::UseAction(EActionKey Key, APawn* InstigatorPawn)
{
	AStudioPuzzle* Studio = Cast<AStudioPuzzle>(GetOwner());
	if (Studio && Key == EActionKey::Primary && IsOnFigure())
	{
		Studio->Use(Kind, Index, Cast<AFourFacingFearCharacter>(InstigatorPawn), false);
	}
}

FString AStudioSpot::Describe(bool bGrab) const
{
	const AStudioPuzzle* Studio = Cast<AStudioPuzzle>(GetOwner());
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const AFourFacingFearCharacter* Player = PlayerController ? Cast<AFourFacingFearCharacter>(PlayerController->GetPawn()) : nullptr;
	return Studio && Player ? Studio->Describe(Kind, Index, Player, bGrab) : FString();
}

FString AStudioSpot::GetPrompt() const
{
	const FString Grab = Describe(true);
	if (!Grab.IsEmpty() && !Grab.StartsWith(TEXT("!")))
	{
		return Grab;
	}

	const FString Other = IsOnFigure() ? FString() : Describe(false);
	const FString& Text = Other.IsEmpty() ? Grab : Other;
	return Text.StartsWith(TEXT("!")) ? Text.RightChop(1) : Text;
}

FString AStudioSpot::GetActionPrompt(EActionKey Key) const
{
	return Key == EActionKey::Primary && IsOnFigure() ? Describe(false) : FString();
}

bool AStudioSpot::IsUsable() const
{
	const FString Grab = Describe(true);
	const FString Other = Describe(false);
	return (!Grab.IsEmpty() && !Grab.StartsWith(TEXT("!"))) || (!Other.IsEmpty() && !Other.StartsWith(TEXT("!")));
}

FVector AStudioSpot::GetMarkerOffset() const
{
	// Under the face of the figures
	return Kind == EStudioSpot::Place ? FVector(0.0, 0.0, 15.0) : FVector::ZeroVector;
}
