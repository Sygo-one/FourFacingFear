// Four Facing Fear

#include "DenSink.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/Pawn.h"
#include "Horror/HouseAmbience.h"
#include "Interaction/InteractiveSpot.h"

namespace FourFacingFearSink
{
	const FVector PlateLocation(0.0, -32.0, 98.0);

	/** Middle of the sponge on the plate, and how far it goes on each side */
	const FVector SpongeLocation(-1.0, -31.0, 102.0);
	constexpr double SpongeRange = 8.0;

	/** The arm goes away after this long without scrubbing, in seconds */
	constexpr float ArmDuration = 1.2f;

	/** Shape of the forearm: the wrist is bent by this angle when the hand is flat. The elbow is relative to the sponge */
	constexpr double WristAngle = 38.0;
	constexpr double ElbowBack = 35.8;
	constexpr double ElbowUp = 24.9;

	/** The forearm comes from the right, so that the sponge can be seen */
	constexpr double ArmYaw = 50.0;

	/** Length of the mesh of the sleeve, and how thin it is made */
	constexpr double SleeveLength = 56.0;
	constexpr double SleeveWidth = 0.78;
}

ADenSink::ADenSink()
{
	PrimaryActorTick.bCanEverTick = true;

	AddMesh(TEXT("Sink"), TEXT("DenSink"));
	Plate = AddMesh(TEXT("Plate"), TEXT("Plate"));
	Plate->SetRelativeLocation(FourFacingFearSink::PlateLocation);
	Plate->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	Forearm = AddMesh(TEXT("Forearm"), TEXT("PlayerScrub"));
	Sleeve = AddMesh(TEXT("Sleeve"), TEXT("PlayerSleeve"));
	for (UStaticMeshComponent* Part : { Forearm.Get(), Sleeve.Get() })
	{
		Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Part->SetVisibility(false);
	}
}

void ADenSink::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		ScrubSpot = AInteractiveSpot::SpawnOn(this, FourFacingFearSink::PlateLocation, FVector(62.0, 62.0, 26.0), FString());
		ScrubSpot->SetAlternating();
		ScrubSpot->SetBoard(FVector(34.0, -32.0, 112.0), 180.0);
		ScrubSpot->OnUsed.AddUObject(this, &ADenSink::HandleScrub);
		RefreshPrompt();
	}
}

void ADenSink::RefreshPrompt()
{
	ScrubSpot->SetPrompt(FString::Printf(TEXT("Wash a plate for %d (%d / %d)"), PlatePrice, NumScrubs, ScrubsPerPlate));
}

void ADenSink::HandleScrub(AInteractiveSpot* Spot, APawn* Player)
{
	AFourFacingFearPlayerState* State = AFourFacingFearPlayerState::Get(Player);
	if (!State)
	{
		return;
	}

	if (State->GetMoney() >= MaxMoney)
	{
		if (AFourFacingFearPlayerController* PlayerController = Player->GetController<AFourFacingFearPlayerController>())
		{
			PlayerController->ClientShowMessage(TEXT("THE DISHES ARE FOR THE POOR. GO PLAY!"), FLinearColor(1.0f, 0.6f, 0.2f));
		}
		return;
	}

	++NumScrubs;
	const bool bFinished = NumScrubs >= ScrubsPerPlate;
	if (bFinished)
	{
		NumScrubs = 0;
		State->AddMoney(PlatePrice);
	}

	RefreshPrompt();
	MulticastScrub(Player, bFinished);
}

void ADenSink::MulticastScrub_Implementation(APawn* Player, bool bFinished)
{
	Washer = Player;
	SpongeTarget = -SpongeTarget;
	ScrubTime = 0.0f;
	AHouseAmbience::PlayWorldSound(this, bFinished ? TEXT("S_Plate") : TEXT("S_Scrub"), Plate->GetComponentLocation(), bFinished ? 0.8f : 0.5f);
}

void ADenSink::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ScrubTime += DeltaSeconds;
	const float Shake = FMath::Max(0.0f, 1.0f - ScrubTime / 0.35f);
	Plate->SetRelativeLocation(FourFacingFearSink::PlateLocation + FVector(FMath::Sin(ScrubTime * 45.0f) * 3.0f * Shake, 0.0, 0.0));
	Plate->SetRelativeRotation(FRotator(12.0f, ScrubTime < 0.35f ? ScrubTime * 200.0f : 70.0f, 0.0f));

	UpdateArm(DeltaSeconds);
}

void ADenSink::UpdateArm(float DeltaSeconds)
{
	const APawn* Player = Washer.Get();
	const bool bVisible = Player && ScrubTime < FourFacingFearSink::ArmDuration;
	Forearm->SetVisibility(bVisible);
	Sleeve->SetVisibility(bVisible);

	// The usual first person arms would be in the way
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const AFourFacingFearCharacter* LocalCharacter = PlayerController ? Cast<AFourFacingFearCharacter>(PlayerController->GetPawn()) : nullptr;
	const bool bHide = bVisible && LocalCharacter && LocalCharacter == Player;
	if (LocalCharacter && bHide != bHidesOwnArms)
	{
		bHidesOwnArms = bHide;
		LocalCharacter->GetFirstPersonMesh()->SetVisibility(!bHide);
	}

	if (!bVisible)
	{
		return;
	}
	const FPlayerLook Look = FPlayerLook::Of(Player);
	Look.PaintArm(Forearm, TEXT("PlayerScrub"));
	Look.PaintArm(Sleeve, TEXT("PlayerSleeve"));

	SpongePlace = FMath::FInterpTo(SpongePlace, SpongeTarget, DeltaSeconds, 16.0f);
	const FVector Sponge = FourFacingFearSink::SpongeLocation + FVector(1.5 * SpongePlace, FourFacingFearSink::SpongeRange * SpongePlace, 0.0);

	// Right shoulder of the player, under the camera
	const FRotator View(0.0, Player->GetViewRotation().Yaw, 0.0);
	const FVector Shoulder = GetActorTransform().InverseTransformPosition(Player->GetPawnViewLocation() + View.RotateVector(FVector(-10.0, 28.0, -34.0)));

	const double Yaw = (Sponge - Shoulder).Rotation().Yaw - FourFacingFearSink::ArmYaw;
	const FVector Front = FRotator(0.0, Yaw, 0.0).Vector();
	const FVector Elbow = Sponge - Front * FourFacingFearSink::ElbowBack + FVector(0.0, 0.0, FourFacingFearSink::ElbowUp);
	const FVector Along = FRotator(-FourFacingFearSink::WristAngle, Yaw, 0.0).Vector();
	Forearm->SetRelativeLocationAndRotation(Elbow, FRotationMatrix::MakeFromZX(Along, FVector::UpVector).Rotator());

	const FVector ToShoulder = Shoulder - Elbow;
	Sleeve->SetRelativeLocationAndRotation(Elbow, FRotationMatrix::MakeFromZX(ToShoulder, FVector::UpVector).Rotator());
	Sleeve->SetRelativeScale3D(FVector(FourFacingFearSink::SleeveWidth, FourFacingFearSink::SleeveWidth, ToShoulder.Size() / FourFacingFearSink::SleeveLength));
}
