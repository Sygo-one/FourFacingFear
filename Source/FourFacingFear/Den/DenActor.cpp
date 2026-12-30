// Four Facing Fear

#include "DenActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "FourFacingFear.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"

namespace FourFacingFearChips
{
	constexpr int32 ChipsPerColumn = 6;
	constexpr double ColumnWidth = 9.0;
	constexpr double ChipHeight = 1.2;

	void ShowColumns(UInstancedStaticMeshComponent& Chips, int32 NumChips, double Side)
	{
		Chips.ClearInstances();
		for (int32 Index = 0; Index < NumChips; ++Index)
		{
			// Never perfectly aligned
			const int32 Column = Index / ChipsPerColumn;
			const FVector Location(Side * ColumnWidth * 0.5 + 0.3 * ((Index * 7) % 3 - 1), Column * -ColumnWidth, (Index % ChipsPerColumn) * ChipHeight);
			Chips.AddInstance(FTransform(FRotator(0.0, Index * 37.0, 0.0), Location));
		}
	}
}

void FChipPile::Show(int32 Value) const
{
	if (Tens && Fifties)
	{
		FourFacingFearChips::ShowColumns(*Fifties, Value / 50, -1.0);
		FourFacingFearChips::ShowColumns(*Tens, Value % 50 / 10, 1.0);
	}
}

ADenActor::ADenActor()
{
	bReplicates = true;
	bAlwaysRelevant = true;

	DenRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DenRoot"));
	SetRootComponent(DenRoot);
}

UStaticMesh* ADenActor::LoadMesh(const FString& Name)
{
	const FString Path = FString::Printf(TEXT("/Game/Den/SM_%s.SM_%s"), *Name, *Name);
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Mesh)
	{
		UE_LOG(LogFourFacingFear, Warning, TEXT("Missing mesh: %s. Run Tools/SetupProject.bat"), *Path);
	}
	return Mesh;
}

UMaterialInterface* ADenActor::LoadMaterial(const FString& Name)
{
	const FString Path = FString::Printf(TEXT("/Game/Den/M_%s.M_%s"), *Name, *Name);
	return LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
}

UStaticMeshComponent* ADenActor::AddMesh(FName ComponentName, const FString& MeshName, USceneComponent* Parent)
{
	UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(ComponentName);
	Component->SetupAttachment(Parent ? Parent : DenRoot.Get());
	MeshNames.Add(ComponentName, MeshName);
	return Component;
}

UTextRenderComponent* ADenActor::AddText(FName ComponentName, const FVector& Location, const FRotator& Rotation, float Size)
{
	UTextRenderComponent* Text = CreateDefaultSubobject<UTextRenderComponent>(ComponentName);
	Text->SetupAttachment(DenRoot);
	Text->SetRelativeLocationAndRotation(Location, Rotation);
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	Text->SetWorldSize(Size);
	return Text;
}

FChipPile ADenActor::AddChipPile(const FString& PileName, const FVector& Location)
{
	FChipPile Pile;
	Pile.Tens = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*(PileName + TEXT("Tens")));
	Pile.Fifties = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*(PileName + TEXT("Fifties")));
	MeshNames.Add(Pile.Tens->GetFName(), TEXT("Chip10"));
	MeshNames.Add(Pile.Fifties->GetFName(), TEXT("Chip50"));

	for (UInstancedStaticMeshComponent* Chips : { Pile.Tens.Get(), Pile.Fifties.Get() })
	{
		Chips->SetupAttachment(DenRoot);
		Chips->SetRelativeLocation(Location);
		Chips->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	}
	return Pile;
}

void ADenActor::Warn(const APawn* Player, const FString& Text)
{
	if (AFourFacingFearPlayerController* PlayerController = Player ? Player->GetController<AFourFacingFearPlayerController>() : nullptr)
	{
		PlayerController->ClientShowMessage(Text, FLinearColor(1.0f, 0.6f, 0.2f));
	}
}

bool ADenActor::Pay(const APawn* Player, int32 Amount)
{
	AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Player);
	if (!PlayerInfo)
	{
		return false;
	}

	if (PlayerInfo->GetMoney() < Amount)
	{
		// Nobody is broke before they have lost
		bool bHasChips = false;
		for (TActorIterator<ADenActor> It(Player->GetWorld()); It; ++It)
		{
			bHasChips |= It->GetChipsOf(Player) > 0;
		}

		if (PlayerInfo->GetMoney() >= 10)
		{
			Warn(Player, FString::Printf(TEXT("YOU DO NOT HAVE %d {coin}."), Amount));
		}
		else
		{
			Warn(Player, bHasChips ? TEXT("ALL YOUR MONEY IS ALREADY IN PLAY.") : TEXT("YOU ARE BROKE. GO WASH THE DISHES."));
		}
		return false;
	}

	PlayerInfo->AddMoney(-Amount);
	return true;
}

void ADenActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	RestoreHierarchy();
	ApplyMeshes();
}

void ADenActor::BeginPlay()
{
	Super::BeginPlay();

	RestoreHierarchy();
	ApplyMeshes();
}

void ADenActor::RestoreHierarchy()
{
	UObject* ClassDefault = GetClass()->GetDefaultObject();

	TInlineComponentArray<USceneComponent*> Components(this);
	for (USceneComponent* Component : Components)
	{
		const USceneComponent* Default = Cast<USceneComponent>(ClassDefault->GetDefaultSubobjectByName(Component->GetFName()));
		const USceneComponent* DefaultParent = Default ? Default->GetAttachParent() : nullptr;
		USceneComponent* NewParent = DefaultParent ? Cast<USceneComponent>(GetDefaultSubobjectByName(DefaultParent->GetFName())) : nullptr;
		if (NewParent && NewParent != Component->GetAttachParent())
		{
			UE_LOG(LogFourFacingFear, Log, TEXT("%s: %s attached to %s again"), *GetName(), *Component->GetName(), *NewParent->GetName());
			Component->AttachToComponent(NewParent, FAttachmentTransformRules::KeepRelativeTransform);
			Component->SetRelativeLocationAndRotation(Default->GetRelativeLocation(), Default->GetRelativeRotation());
		}
	}
}

void ADenActor::ApplyMeshes()
{
	TInlineComponentArray<UStaticMeshComponent*> Components(this);
	for (UStaticMeshComponent* Component : Components)
	{
		const FString* MeshName = MeshNames.Find(Component->GetFName());
		if (MeshName && !Component->GetStaticMesh())
		{
			Component->SetStaticMesh(LoadMesh(*MeshName));
		}
	}
}
