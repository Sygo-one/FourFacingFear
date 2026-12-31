// Four Facing Fear

#include "LookStage.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Den/DenActor.h"
#include "Engine/CollisionProfile.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "FourFacingFearGameState.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Horror/HouseAmbience.h"
#include "Kismet/GameplayStatics.h"
#include "Puzzles/Studio/StudioFigure.h"
#include "Settings/FourFacingFearSettings.h"
#include "Sound/SoundWave.h"
#include "UI/PaintedTextComponent.h"
#include "Voice/ProximityVoiceComponent.h"

namespace FourFacingFearLookStage
{
	/** Nothing of the house can be seen or heard from there */
	const FVector StageLocation(0.0, 0.0, -50000.0);

	/** The camera leaves room for the menu under the feet of the players */
	const FVector CameraLocation(520.0, 0.0, 115.0);
	const FVector CameraTarget(0.0, 0.0, 86.0);
	constexpr float FieldOfView = 70.0f;

	constexpr double Spacing = 82.0;
	constexpr double FallHeight = 320.0;
	constexpr double Gravity = 980.0;
	constexpr double NameHeight = 226.0;
	constexpr float NameSize = 9.0f;
	constexpr float PoseDuration = 1.1f;
	const EStudioPose HappyPoses[] = { EStudioPose::ArmsUp, EStudioPose::Disco, EStudioPose::Flamingo };

	void PlayNoise(const UObject* WorldContext, const TCHAR* Name, float Volume)
	{
		if (USoundWave* Sound = AHouseAmbience::LoadSound(Name))
		{
			UGameplayStatics::PlaySound2D(WorldContext, Sound, Volume);
		}
	}
}

ALookStage::ALookStage()
{
	using namespace FourFacingFearLookStage;

	PrimaryActorTick.bCanEverTick = true;

	Theater = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Theater"));
	SetRootComponent(Theater);
	Theater->SetMobility(EComponentMobility::Movable);
	Theater->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Theater);
	Camera->SetRelativeLocationAndRotation(CameraLocation, (CameraTarget - CameraLocation).Rotation());
	Camera->SetFieldOfView(FieldOfView);

	// The players keep the same size in a narrow window
	Camera->bOverrideAspectRatioAxisConstraint = true;
	Camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainYFOV);

	FPostProcessSettings& Settings = Camera->PostProcessSettings;
	Settings.bOverride_AutoExposureMethod = true;
	Settings.AutoExposureMethod = AEM_Histogram;
	Settings.bOverride_AutoExposureMinBrightness = true;
	Settings.AutoExposureMinBrightness = 1.0f;
	Settings.bOverride_AutoExposureMaxBrightness = true;
	Settings.AutoExposureMaxBrightness = 1.0f;
	Settings.bOverride_VignetteIntensity = true;
	Settings.VignetteIntensity = 0.6f;
	Settings.bOverride_FilmGrainIntensity = true;
	Settings.FilmGrainIntensity = 0.1f;
	Settings.bOverride_ColorSaturation = true;
	Settings.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.0);

	AddLight(TEXT("KeyLight"), FVector(420.0, -190.0, 330.0), FVector(0.0, 0.0, 105.0), FLinearColor(1.0f, 0.86f, 0.68f), 110.0f);
	AddLight(TEXT("FillLight"), FVector(400.0, 270.0, 260.0), FVector(0.0, 0.0, 105.0), FLinearColor(1.0f, 0.72f, 0.5f), 38.0f);
	AddLight(TEXT("BackLight"), FVector(-45.0, 0.0, 390.0), FVector(0.0, 0.0, 120.0), FLinearColor(0.5f, 0.62f, 1.0f), 24.0f);
}

USpotLightComponent* ALookStage::AddLight(FName LightName, const FVector& Location, const FVector& Target, const FLinearColor& Color, float Intensity)
{
	USpotLightComponent* Light = CreateDefaultSubobject<USpotLightComponent>(LightName);
	Light->SetupAttachment(Theater);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetRelativeLocationAndRotation(Location, (Target - Location).Rotation());
	Light->IntensityUnits = ELightUnits::Candelas;
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(1200.0f);
	Light->SetInnerConeAngle(28.0f);
	Light->SetOuterConeAngle(52.0f);
	Light->SetSourceRadius(10.0f);
	Light->SetLightColor(Color);
	return Light;
}

ALookStage* ALookStage::Open(APlayerController& NewViewer)
{
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parameters.ObjectFlags |= RF_Transient;

	ALookStage* Stage = NewViewer.GetWorld()->SpawnActor<ALookStage>(FourFacingFearLookStage::StageLocation, FRotator::ZeroRotator, Parameters);
	if (Stage)
	{
		Stage->Viewer = &NewViewer;
		NewViewer.SetViewTarget(Stage);
	}
	return Stage;
}

void ALookStage::Close()
{
	if (IsValid(Viewer))
	{
		AActor* NewTarget = Viewer->GetPawn();
		Viewer->SetViewTarget(NewTarget ? NewTarget : Viewer.Get());
	}
	Destroy();
}

void ALookStage::BeginPlay()
{
	Super::BeginPlay();

	Theater->SetStaticMesh(ADenActor::LoadMesh(TEXT("LobbyStage")));
}

void ALookStage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// The engine looks through the eyes of the pawn as soon as there is one
	if (IsValid(Viewer) && Viewer->GetViewTarget() != this)
	{
		Viewer->SetViewTarget(this);
	}
	UpdatePerformers(DeltaSeconds);
}

void ALookStage::UpdatePerformers(float DeltaSeconds)
{
	using namespace FourFacingFearLookStage;

	// The main menu has no player of the game
	TArray<const AFourFacingFearPlayerState*> Players;
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	const bool bLobby = GameState && GameState->IsA<AFourFacingFearGameState>();
	if (bLobby)
	{
		for (const APlayerState* PlayerState : GameState->PlayerArray)
		{
			const AFourFacingFearPlayerState* PlayerInfo = Cast<AFourFacingFearPlayerState>(PlayerState);
			if (PlayerInfo && PlayerInfo->HasLook())
			{
				Players.Add(PlayerInfo);
			}
		}
	}
	else
	{
		Players.Add(nullptr);
	}

	// Somebody left
	for (int32 Index = Performers.Num() - 1; Index >= 0; --Index)
	{
		const bool bGone = !Players.ContainsByPredicate([this, Index](const AFourFacingFearPlayerState* PlayerInfo) { return PlayerInfo == Performers[Index].Player.Get(); });
		if (bGone)
		{
			Performers[Index].Figure->Hide();
			Performers[Index].Name->DestroyComponent();
			Performers.RemoveAt(Index);
			PlayNoise(this, TEXT("S_SlideDown"), 0.4f);
		}
	}

	const UFourFacingFearSettings* GameSettings = GetGameInstance()->GetSubsystem<UFourFacingFearSettings>();
	for (int32 Index = 0; Index < Players.Num(); ++Index)
	{
		const AFourFacingFearPlayerState* PlayerInfo = Players[Index];
		const FPlayerLook& Look = PlayerInfo ? PlayerInfo->GetLook() : GameSettings->GetLook();
		const double Side = (Index - (Players.Num() - 1) * 0.5) * Spacing;

		FLookActor* Actor = Performers.FindByPredicate([PlayerInfo](const FLookActor& Other) { return Other.Player.Get() == PlayerInfo; });
		if (!Actor)
		{
			Actor = &Performers.AddDefaulted_GetRef();
			Actor->Player = PlayerInfo;
			Actor->Look = Look;
			Actor->Side = Side;
			Actor->Height = bLobby ? FallHeight : 0.0;
			Actor->Figure = UStudioFigure::Create(Theater, FVector::ZeroVector, 0.0);
			Actor->Name = NewObject<UPaintedTextComponent>(this);
			Actor->Name->SetupAttachment(Theater);
			Actor->Name->SetStyle(NameSize);
			Actor->Name->RegisterComponent();
		}

		Actor->Side = FMath::FInterpTo(Actor->Side, Side, static_cast<double>(DeltaSeconds), 5.0);
		FString PlayerName;
		if (PlayerInfo)
		{
			PlayerName = PlayerInfo->GetPlayerName().Left(16);
			if (Viewer && PlayerInfo == Viewer->PlayerState.Get())
			{
				PlayerName += TEXT("<br>YOU");
			}
		}
		UpdateActor(*Actor, Index, Look, PlayerName, DeltaSeconds);
	}
}

void ALookStage::UpdateActor(FLookActor& Actor, int32 Index, const FPlayerLook& Look, const FString& PlayerName, float DeltaSeconds)
{
	using namespace FourFacingFearLookStage;

	if (Actor.Look != Look)
	{
		// Never the same pose twice in a row
		Actor.Look = Look;
		Actor.Pose = (Actor.Pose + FMath::RandRange(1, 2)) % static_cast<int32>(UE_ARRAY_COUNT(HappyPoses));
		Actor.PoseTime = PoseDuration;
		PlayNoise(this, TEXT("S_Wood"), 0.45f);
	}

	if (Actor.Height > 0.0)
	{
		Actor.FallSpeed += Gravity * DeltaSeconds;
		Actor.Height -= Actor.FallSpeed * DeltaSeconds;
		if (Actor.Height <= 0.0)
		{
			Actor.Height = 0.0;
			Actor.PoseTime = PoseDuration;
			PlayNoise(this, TEXT("S_Boing"), 0.5f);
		}
	}

	Actor.PoseTime = FMath::Max(0.0f, Actor.PoseTime - DeltaSeconds);
	const EStudioPose ShownPose = Actor.Height > 0.0 ? EStudioPose::ArmsUp : (Actor.PoseTime > 0.0f ? HappyPoses[Actor.Pose] : EStudioPose::Stand);
	Actor.Figure->Set(EStudioKind::Player, ShownPose, EStudioProp::None, Look, false);
	Actor.Figure->Animate(DeltaSeconds);

	const APlayerState* PlayerState = Actor.Player.Get();
	Actor.Figure->Talk(DeltaSeconds, PlayerState && UProximityVoiceComponent::IsTalking(*PlayerState));

	// They hang from a thread: they never stand completely still
	const double Time = GetWorld()->GetTimeSeconds() + Index * 1.7;
	Actor.Figure->SetRelativeLocationAndRotation(FVector(0.0, Actor.Side, Actor.Height), FRotator(0.0, 7.0 * FMath::Sin(Time * 0.9), 1.0 * FMath::Sin(Time * 1.3)));

	if (Actor.ShownName != PlayerName)
	{
		Actor.ShownName = PlayerName;
		Actor.Name->SetText(PlayerName);
	}
	Actor.Name->SetRelativeLocation(FVector(0.0, Actor.Side, NameHeight + Actor.Height));
}
