// Four Facing Fear

#include "RescueHatch.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DenActor.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Horror/HouseAmbience.h"
#include "Kismet/GameplayStatics.h"
#include "Settings/FourFacingFearSettings.h"
#include "Sound/SoundWave.h"
#include "UI/PaintedTextComponent.h"

namespace FourFacingFearHatch
{
	const FVector ArmLocations[] = { FVector(8.0, -30.0, 0.0), FVector(-14.0, 12.0, 0.0), FVector(18.0, 36.0, 0.0) };
	constexpr double ArmScale = 1.8;
	constexpr double SignHeight = 186.0;
	constexpr float MusicVolume = 0.35f;
}

ARescueHatch::ARescueHatch()
{
	PrimaryActorTick.bCanEverTick = true;

	Prompt = TEXT("Jump in and save them");
	Size = FVector(126.0, 126.0, 170.0);
	OnRep_Size();

	HatchMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HatchMesh"));
	HatchMesh->SetupAttachment(Box);

	for (int32 Index = 0; Index < NumArms; ++Index)
	{
		UStaticMeshComponent* Arm = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Arm%d"), Index));
		Arm->SetupAttachment(Box);
		Arm->SetRelativeLocation(FourFacingFearHatch::ArmLocations[Index]);
		Arm->SetRelativeScale3D(FVector(FourFacingFearHatch::ArmScale));
		Arm->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Arm->SetVisibility(false);
		Arms.Add(Arm);
	}

	// The lamps of the den, from below
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Box);
	Glow->SetRelativeLocation(FVector(0.0, 0.0, 40.0));
	Glow->IntensityUnits = ELightUnits::Candelas;
	Glow->SetIntensity(5.0f);
	Glow->SetAttenuationRadius(700.0f);
	Glow->SetLightColor(FLinearColor(1.0f, 0.3f, 0.08f));
	Glow->SetCastShadows(false);
}

FString ARescueHatch::GetCaptives(const UWorld* World)
{
	FString Names;
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	if (!GameState)
	{
		return Names;
	}
	for (const APlayerState* PlayerState : GameState->PlayerArray)
	{
		const AFourFacingFearPlayerState* State = Cast<AFourFacingFearPlayerState>(PlayerState);
		if (State && State->GetPlace() == EPlayerPlace::Den)
		{
			Names += (Names.IsEmpty() ? TEXT("") : TEXT(" & ")) + State->GetPlayerName().Left(14).ToUpper();
		}
	}
	return Names;
}

ARescueHatch* ARescueHatch::FindClosest(const UWorld* World, const FVector& Location)
{
	ARescueHatch* Closest = nullptr;
	double ClosestDistance = MAX_dbl;
	for (TActorIterator<ARescueHatch> It(World); It; ++It)
	{
		const double Distance = FVector::Dist(It->GetActorLocation(), Location);
		if (Distance < ClosestDistance)
		{
			ClosestDistance = Distance;
			Closest = *It;
		}
	}
	return Closest;
}

void ARescueHatch::BeginPlay()
{
	Super::BeginPlay();

	HatchMesh->SetStaticMesh(ADenActor::LoadMesh(TEXT("RescueHatch")));
	for (UStaticMeshComponent* Arm : Arms)
	{
		Arm->SetStaticMesh(ADenActor::LoadMesh(TEXT("FigureForearm")));
	}

	Sign = NewObject<UPaintedTextComponent>(this);
	Sign->SetupAttachment(Box);
	Sign->SetStyle(15.0f);
	Sign->RegisterComponent();

	AHouseAmbience::PlayWorldSound(this, TEXT("S_DoorOpen"), GetActorLocation());
	if (USoundWave* Sound = AHouseAmbience::LoadSound(TEXT("S_DenMusic")))
	{
		// Through the floor
		Sound->bLooping = true;
		Music = UGameplayStatics::SpawnSoundAttached(Sound, Box, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, false, FourFacingFearHatch::MusicVolume, 1.0f, 0.0f, AHouseAmbience::GetAttenuation(GetWorld()), nullptr, false);
		if (Music)
		{
			Music->SetLowPassFilterEnabled(true);
			Music->SetLowPassFilterFrequency(750.0f);
			UFourFacingFearSettings::AddMusic(Music, FourFacingFearHatch::MusicVolume);
		}
	}
}

void ARescueHatch::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Music)
	{
		Music->Stop();
	}

	Super::EndPlay(EndPlayReason);
}

void ARescueHatch::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Time = GetWorld()->GetTimeSeconds();
	Glow->SetIntensity(4.5f + 1.8f * FMath::Sin(Time * 3.0f));

	UpdateArms();
	UpdateSign();

	// Someone knocks to be heard
	TimeToNextKnock -= DeltaSeconds;
	if (TimeToNextKnock <= 0.0f)
	{
		TimeToNextKnock = FMath::FRandRange(5.0f, 8.0f);
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Knock"), GetActorLocation(), 0.6f);
	}
}

void ARescueHatch::UpdateArms()
{
	TArray<const APlayerState*> Captives;
	if (const AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		for (const APlayerState* PlayerState : GameState->PlayerArray)
		{
			const AFourFacingFearPlayerState* State = Cast<AFourFacingFearPlayerState>(PlayerState);
			if (State && State->GetPlace() == EPlayerPlace::Den)
			{
				Captives.Add(State);
			}
		}
	}

	const float Time = GetWorld()->GetTimeSeconds();
	for (int32 Index = 0; Index < Arms.Num(); ++Index)
	{
		UStaticMeshComponent* Arm = Arms[Index];
		const AFourFacingFearPlayerState* State = Captives.IsValidIndex(Index) ? Cast<AFourFacingFearPlayerState>(Captives[Index]) : nullptr;
		if (State && !Arm->IsVisible())
		{
			const FPlayerLook& Look = State->GetLook();
			Arm->SetMaterialByName(TEXT("Shirt"), Look.GetShirtMaterial());
			Arm->SetMaterialByName(TEXT("White"), Look.GetSkinMaterial());
		}
		Arm->SetVisibility(State != nullptr);

		// The mesh hangs from the elbow: upside down, the hand is at the top
		const float Wave = FMath::Sin(Time * 6.5f + 2.0f * Index);
		Arm->SetRelativeRotation(FRotator(8.0f * FMath::Sin(Time * 2.3f + Index), 0.0f, 180.0f + 27.0f * Wave));
		Arm->SetRelativeLocation(FourFacingFearHatch::ArmLocations[Index] + FVector(0.0, 0.0, 5.0 * FMath::Sin(Time * 3.1f + Index)));
	}
}

void ARescueHatch::UpdateSign()
{
	const FString Names = GetCaptives(GetWorld());
	Sign->SetText(Names.IsEmpty() ? FString() : FString::Printf(TEXT("SAVE %s!<br>the boar has them"), *Names));

	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!PlayerController)
	{
		return;
	}
	FVector View;
	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(View, ViewRotation);
	const FVector Place = GetActorLocation() + FVector(0.0, 0.0, FourFacingFearHatch::SignHeight + 3.0 * FMath::Sin(GetWorld()->GetTimeSeconds() * 2.0f));
	Sign->SetWorldLocationAndRotation(Place, FRotator(0.0, (View - Place).Rotation().Yaw, 0.0));
}
