// Four Facing Fear

#include "StudioPuzzle.h"
#include "Camera/CameraTypes.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Den/CaptivityComponent.h"
#include "Den/DenActor.h"
#include "Engine/CollisionProfile.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "FourFacingFearCharacter.h"
#include "FourFacingFearGameMode.h"
#include "FourFacingFearPlayerController.h"
#include "FourFacingFearPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Horror/HouseAmbience.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "StudioSpot.h"

namespace FourFacingFearStudio
{
	struct FPart
	{
		const TCHAR* Mesh;
		FVector Location;
		double Yaw;
	};

	/** Made with RawMesh/Sculpt/studio_layout.py */
	const FPart Layout[] = {
		{ TEXT("ManorFloor"), FVector(-500.0, -250.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(-500.0, -250.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(-500.0, 250.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(-500.0, 250.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(0.0, -250.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(0.0, -250.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(0.0, 250.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(0.0, 250.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(500.0, -250.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(500.0, -250.0, 0.0), 0.0 },
		{ TEXT("ManorFloor"), FVector(500.0, 250.0, 0.0), 0.0 },
		{ TEXT("ManorCeiling"), FVector(500.0, 250.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(-750.0, -250.0, 0.0), 90.0 },
		{ TEXT("ManorWall"), FVector(-750.0, 250.0, 0.0), 90.0 },
		{ TEXT("ManorWall"), FVector(750.0, -250.0, 0.0), 90.0 },
		{ TEXT("ManorWall"), FVector(750.0, 250.0, 0.0), 90.0 },
		{ TEXT("ManorWall"), FVector(-500.0, -500.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(-500.0, 500.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(0.0, -500.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(0.0, 500.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(500.0, -500.0, 0.0), 0.0 },
		{ TEXT("ManorWall"), FVector(500.0, 500.0, 0.0), 0.0 },
		{ TEXT("Chandelier"), FVector(-350.0, 0.0, 300.0), 0.0 },
		{ TEXT("Rug"), FVector(-370.0, 0.0, 0.2), 90.0 },
		{ TEXT("StudioBackdrop"), FVector(600.0, 0.0, 0.0), 180.0 },
		{ TEXT("StudioCamera"), FVector(-130.0, 0.0, 150.0), 0.0 },
		{ TEXT("StudioLamp"), FVector(170.0, -340.0, 0.0), 50.0 },
		{ TEXT("StudioLamp"), FVector(170.0, 340.0, 0.0), -50.0 },
		{ TEXT("StudioRack"), FVector(-300.0, -458.0, 0.0), 90.0 },
		{ TEXT("StudioCrate"), FVector(-300.0, 425.0, 0.0), -90.0 },
		{ TEXT("Armchair"), FVector(-660.0, -400.0, 0.0), 40.0 },
		{ TEXT("CandleTable"), FVector(-670.0, 400.0, 0.0), 0.0 },
		{ TEXT("CellarWardrobe"), FVector(20.0, -462.0, 0.0), 90.0 },
		{ TEXT("CellarGramophone"), FVector(30.0, 440.0, 0.0), -90.0 },
		{ TEXT("CellarDummy"), FVector(690.0, -420.0, 0.0), 170.0 },
		{ TEXT("CellarCoffin"), FVector(690.0, 380.0, 0.0), 20.0 },
		{ TEXT("CellarClock"), FVector(-60.0, 470.0, 0.0), -90.0 },
	};

	const FVector Frames[] = {
		FVector(-737.0, -250.0, 196.0),
		FVector(-737.0, -125.0, 196.0),
		FVector(-737.0, 0.0, 196.0),
		FVector(-737.0, 125.0, 196.0),
		FVector(-737.0, 250.0, 196.0),
		FVector(-733.0, -250.0, 118.0),
		FVector(-733.0, -125.0, 118.0),
		FVector(-733.0, 0.0, 118.0),
		FVector(-733.0, 125.0, 118.0),
		FVector(-733.0, 250.0, 118.0),
	};

	struct FRoundRules
	{
		const TCHAR* Name;
		const TCHAR* Hint;

		/** Players and dummies on the picture, without the monster */
		int32 NumFigures;
		int32 NumProps;
	};
	const FRoundRules Rules[] = {
		{ TEXT("THE PORTRAIT"), TEXT("The photographer sees the model in the camera. Same places, same poses!"), 3, 0 },
		{ TEXT("THE WEDDING"), TEXT("Now with accessories."), 4, 3 },
		{ TEXT("THE HOLIDAYS"), TEXT("Keep an eye on the dummies. They cheat in the dark."), 4, 3 },
		{ TEXT("THE FUNERAL"), TEXT("The camera sees more than you do."), 4, 4 },
		{ TEXT("THE WHOLE FAMILY"), TEXT("Self-timer! Everybody in the picture. Leave the seat in the middle FREE."), 4, 4 },
	};
	static_assert(UE_ARRAY_COUNT(Rules) == AStudioPuzzle::NumRounds, "One line for each picture");

	constexpr int32 CheatRound = 2;
	constexpr int32 HauntedRound = 3;
	constexpr int32 LastRound = AStudioPuzzle::NumRounds - 1;

	/** Names of the accessories in the texts */
	const TCHAR* const PropNames[] = { TEXT(""), TEXT("hat"), TEXT("veil"), TEXT("moustache"), TEXT("duck"), TEXT("glasses"), TEXT("buoy") };
	static_assert(UE_ARRAY_COUNT(PropNames) == static_cast<int32>(EStudioProp::Count), "One name for each accessory");

	constexpr double StageX = 430.0;
	constexpr double PlaceSpacing = 108.0;

	/** The camera, in the space of the puzzle */
	const FVector Lens(-122.0, 0.0, 150.0);
	const FRotator LensRotation(-2.0, 0.0, 0.0);
	constexpr float LensAngle = 58.0f;

	/** The model is built under the floor, where nobody goes */
	const FVector ModelOffset(0.0, 0.0, -700.0);

	constexpr float ChandelierIntensity = 8.0f;
	constexpr float StageIntensity = 75.0f;
	constexpr float FlashIntensity = 260.0f;

	/** Times in seconds */
	constexpr float FirstDelay = 2.5f;
	constexpr float DevelopDuration = 7.0f;
	constexpr float DarkDuration = 2.2f;
	constexpr int32 SelfTimer = 15;
	constexpr int32 MonsterEntrance = 5;
	constexpr float ThreatDuration = 10.0f;

	/** When the result of a picture is known */
	constexpr float ResultTime = 3.0f;

	constexpr int32 MaxPhotos = UE_ARRAY_COUNT(Frames);

	const FLinearColor Hint(1.0f, 0.8f, 0.45f);
	const FLinearColor GoodNews(0.35f, 1.0f, 0.4f);

	FVector GetPlaceLocation(int32 Place)
	{
		return FVector(StageX, (Place - (AStudioPuzzle::NumPlaces - 1) * 0.5) * PlaceSpacing, 0.0);
	}

	/** On the crate */
	FVector GetPileLocation(int32 Index)
	{
		return FVector(-430.0 + 78.0 * Index, 430.0, 16.0);
	}

	/** On the table of the accessories. They start after None */
	FVector GetRackLocation(int32 Prop)
	{
		return FVector(-435.0 + 54.0 * (Prop - 1), -455.0, 87.0);
	}

	bool IsFigure(const FStudioPlace& Place)
	{
		return Place.Kind == EStudioKind::Dummy || Place.Kind == EStudioKind::Player;
	}
}

AStudioPuzzle::AStudioPuzzle()
{
	PrimaryActorTick.bCanEverTick = true;

	CameraCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("CameraCapture"));
	CameraCapture->SetupAttachment(PuzzleRoot);
	CameraCapture->bCaptureEveryFrame = false;
	CameraCapture->bCaptureOnMovement = false;
	CameraCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	CameraCapture->FOVAngle = FourFacingFearStudio::LensAngle;

	Model.SetNum(NumPlaces);
	Places.SetNum(NumPlaces);
}

void AStudioPuzzle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AStudioPuzzle, Phase);
	DOREPLIFETIME(AStudioPuzzle, Round);
	DOREPLIFETIME(AStudioPuzzle, Model);
	DOREPLIFETIME(AStudioPuzzle, Places);
	DOREPLIFETIME(AStudioPuzzle, Carries);
	DOREPLIFETIME(AStudioPuzzle, Photographer);
	DOREPLIFETIME(AStudioPuzzle, bShooting);
	DOREPLIFETIME(AStudioPuzzle, DummiesLeft);
	DOREPLIFETIME(AStudioPuzzle, SecondsLeft);
	DOREPLIFETIME(AStudioPuzzle, MonsterPlace);
}

// ---------------------------------------------------------------------------------------------- room

UStaticMeshComponent* AStudioPuzzle::AddMesh(const FString& MeshName, const FVector& Location, double Yaw, bool bSolid)
{
	// Same name on every machine: the server cannot correct the place of a player who stands on something unknown
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Part%d"), Parts.Num()));
	Component->SetNetAddressable();
	Component->SetupAttachment(PuzzleRoot);
	Component->SetRelativeLocationAndRotation(Location, FRotator(0.0, Yaw, 0.0));
	Component->SetStaticMesh(ADenActor::LoadMesh(MeshName));
	Component->SetCollisionProfileName(bSolid ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	Component->RegisterComponent();
	Parts.Add(Component);
	return Component;
}

UPointLightComponent* AStudioPuzzle::AddLight(const FVector& Location, const FLinearColor& Color, float Radius)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(PuzzleRoot);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetRelativeLocation(Location);
	Light->IntensityUnits = ELightUnits::Candelas;
	Light->SetIntensity(0.0f);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(Color);
	Light->RegisterComponent();
	Parts.Add(Light);
	return Light;
}

void AStudioPuzzle::Build()
{
	using namespace FourFacingFearStudio;

	for (const FPart& Part : Layout)
	{
		UStaticMeshComponent* Component = AddMesh(Part.Mesh, Part.Location, Part.Yaw, true);
		if (FCString::Strcmp(Part.Mesh, TEXT("Chandelier")) == 0)
		{
			// Its only light would draw its arms on the ceiling
			Component->SetCastShadow(false);
		}
	}

	// The stage, then the same one for the model
	for (const FVector& Offset : { FVector::ZeroVector, ModelOffset })
	{
		Canvases.Add(AddMesh(TEXT("StudioCanvas"), Offset + FVector(596.0, 0.0, 148.0), 180.0, false));
		for (int32 Place = 0; Place < NumPlaces; ++Place)
		{
			AddMesh(TEXT("StudioMark"), Offset + GetPlaceLocation(Place), 0.0, false);
		}
	}
	AddMesh(TEXT("StudioBackdrop"), ModelOffset + FVector(600.0, 0.0, 0.0), 180.0, false);

	// Nobody goes behind the backdrop: curtains on both sides, and an invisible wall
	for (const double Side : { -1.0, 1.0 })
	{
		AddMesh(TEXT("StudioCurtain"), FVector(606.0, Side * 412.0, 0.0), 180.0, false);
		AddMesh(TEXT("StudioCurtain"), ModelOffset + FVector(606.0, Side * 412.0, 0.0), 180.0, false);
	}
	UBoxComponent* Barrier = NewObject<UBoxComponent>(this, TEXT("Barrier"));
	Barrier->SetNetAddressable();
	Barrier->SetupAttachment(PuzzleRoot);
	Barrier->SetRelativeLocation(FVector(604.0, 0.0, 160.0));
	Barrier->SetBoxExtent(FVector(12.0, 495.0, 160.0));
	Barrier->SetCollisionProfileName(TEXT("InvisibleWall"));
	Barrier->RegisterComponent();
	Parts.Add(Barrier);
	for (const double Y : { -250.0, 250.0 })
	{
		AddMesh(TEXT("ManorFloor"), ModelOffset + FVector(500.0, Y, 0.0), 0.0, false);
		AddMesh(TEXT("ManorFloor"), ModelOffset + FVector(0.0, Y, 0.0), 0.0, false);
	}

	for (int32 Prop = 1; Prop < static_cast<int32>(EStudioProp::Count); ++Prop)
	{
		// The buoy lies on its side
		const EStudioProp Kind = static_cast<EStudioProp>(Prop);
		const FVector Lift(0.0, 0.0, Kind == EStudioProp::Buoy ? 7.0 : (Kind == EStudioProp::Glasses || Kind == EStudioProp::Moustache ? 5.0 : 0.0));
		AddMesh(UStudioFigure::GetPropMesh(Kind), GetRackLocation(Prop) + Lift, 90.0, false);
	}

	for (const FVector& Frame : Frames)
	{
		AddMesh(TEXT("StudioFrame"), Frame, 0.0, false);
		UStaticMeshComponent* Photo = AddMesh(TEXT("StudioPhoto"), Frame + FVector(2.5, 0.0, 0.0), 0.0, false);
		Photo->SetVisibility(false);
		WallPhotos.Add(Photo);
	}

	// Lamps
	const FLinearColor Warm(1.0f, 0.68f, 0.38f);
	RoomLights.Add(AddLight(FVector(-350.0, 0.0, 212.0), Warm, 1300.0f));
	RoomLights[0]->SetSourceRadius(20.0f);
	for (const double Side : { -1.0, 1.0 })
	{
		const FVector Location(188.0, Side * 322.0, 212.0);
		USpotLightComponent* Light = NewObject<USpotLightComponent>(this);
		Light->SetupAttachment(PuzzleRoot);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetRelativeLocationAndRotation(Location, (FVector(480.0, 0.0, 105.0) - Location).Rotation());
		Light->IntensityUnits = ELightUnits::Candelas;
		Light->SetIntensity(0.0f);
		Light->SetAttenuationRadius(1100.0f);
		Light->SetInnerConeAngle(30.0f);
		Light->SetOuterConeAngle(46.0f);
		Light->SetSourceRadius(12.0f);
		Light->SetLightColor(FLinearColor(1.0f, 0.82f, 0.6f));
		Light->RegisterComponent();
		StageLights.Add(Light);
		Parts.Add(Light);
	}
	FlashLight = AddLight(Lens + FVector(8.0, 26.0, 62.0), FLinearColor(1.0f, 0.97f, 0.92f), 2500.0f);
	ModelFlashLight = AddLight(ModelOffset + Lens + FVector(8.0, 26.0, 62.0), FLinearColor(1.0f, 0.97f, 0.92f), 2500.0f);
	FlashLight->SetVisibility(false);
	ModelFlashLight->SetVisibility(false);

	// Figures
	for (int32 Place = 0; Place < NumPlaces; ++Place)
	{
		Figures.Add(UStudioFigure::Create(PuzzleRoot, GetPlaceLocation(Place), 180.0));
		ModelFigures.Add(UStudioFigure::Create(PuzzleRoot, ModelOffset + GetPlaceLocation(Place), 180.0));
	}
	for (int32 Index = 0; Index < 4; ++Index)
	{
		PileFigures.Add(UStudioFigure::Create(PuzzleRoot, GetPileLocation(Index), -90.0));
		CarriedFigures.Add(UStudioFigure::Create(PuzzleRoot, FVector::ZeroVector, 0.0));

		UStaticMeshComponent* Prop = NewObject<UStaticMeshComponent>(this);
		Prop->SetupAttachment(PuzzleRoot);
		Prop->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Prop->SetVisibility(false);
		Prop->RegisterComponent();
		CarriedProps.Add(Prop);
	}
	PhotographerFigure = UStudioFigure::Create(PuzzleRoot, FVector(-186.0, 0.0, 0.0), 0.0);
	Monster = UStudioMonster::Create(PuzzleRoot);
	ModelMonster = UStudioMonster::Create(PuzzleRoot);
	ModelMonster->SetRelativeLocationAndRotation(ModelOffset + GetPlaceLocation(MonsterSeat), FRotator(0.0, 180.0, 0.0));
	ModelMonster->Smile();

	ModelPicture = MakePicture();
}

void AStudioPuzzle::BeginPlay()
{
	Super::BeginPlay();

	Build();
	OnRep_Model();

	if (HasAuthority())
	{
		using namespace FourFacingFearStudio;

		for (int32 Place = 0; Place < NumPlaces; ++Place)
		{
			AStudioSpot::SpawnOn(this, EStudioSpot::Place, Place, GetPlaceLocation(Place) + FVector(0.0, 0.0, 95.0), FVector(80.0, 92.0, 190.0));
		}
		for (int32 Prop = 1; Prop < static_cast<int32>(EStudioProp::Count); ++Prop)
		{
			AStudioSpot::SpawnOn(this, EStudioSpot::Prop, Prop, GetRackLocation(Prop) + FVector(0.0, 0.0, 16.0), FVector(50.0, 44.0, 40.0));
		}
		AStudioSpot::SpawnOn(this, EStudioSpot::Pile, 0, FVector(-313.0, 430.0, 110.0), FVector(320.0, 110.0, 190.0));
		AStudioSpot::SpawnOn(this, EStudioSpot::Camera, 0, FVector(-165.0, 0.0, 140.0), FVector(100.0, 70.0, 80.0));
	}
}

FTransform AStudioPuzzle::GetArrival(int32 Index) const
{
	const FVector Location(-600.0 + 70.0 * (Index / 2), Index % 2 == 0 ? -90.0 : 90.0, 100.0);
	return FTransform(FRotator::ZeroRotator, Location) * GetActorTransform();
}

FTransform AStudioPuzzle::GetHatchPlace() const
{
	return FTransform(FRotator(0.0, 0.0, 0.0), FVector(-625.0, 240.0, 0.0)) * GetActorTransform();
}

bool AStudioPuzzle::Contains(const FVector& Location) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(Location);
	return FMath::Abs(Local.X) < 900.0 && FMath::Abs(Local.Y) < 650.0 && Local.Z > -150.0 && Local.Z < 500.0;
}

const TCHAR* AStudioPuzzle::GetRoundName(int32 RoundIndex) const
{
	return FourFacingFearStudio::Rules[FMath::Clamp(RoundIndex, 0, NumRounds - 1)].Name;
}

// ---------------------------------------------------------------------------------------------- players

AStudioPuzzle* AStudioPuzzle::GetUsedBy(const AFourFacingFearCharacter* Player)
{
	// Everybody who uses the studio is replaced by a figure
	AStudioPuzzle* Studio = Player && Player->IsHiding() ? ADenActor::Find<AStudioPuzzle>(Player->GetWorld()) : nullptr;
	return Studio && (Studio->IsShooting(Player) || Studio->FindPlaceOf(Player) != INDEX_NONE) ? Studio : nullptr;
}

int32 AStudioPuzzle::FindPlaceOf(const AFourFacingFearCharacter* Player) const
{
	return Places.IndexOfByPredicate([Player](const FStudioPlace& Place) { return Place.Kind == EStudioKind::Player && Place.Player == Player; });
}

const FStudioCarry* AStudioPuzzle::FindCarry(const AFourFacingFearCharacter* Player) const
{
	return Carries.FindByPredicate([Player](const FStudioCarry& Carry) { return Carry.Player == Player; });
}

FStudioCarry* AStudioPuzzle::FindCarry(const AFourFacingFearCharacter* Player)
{
	return Carries.FindByPredicate([Player](const FStudioCarry& Carry) { return Carry.Player == Player; });
}

void AStudioPuzzle::SetCarry(AFourFacingFearCharacter* Player, bool bDummy, EStudioProp Prop)
{
	Carries.RemoveAll([Player](const FStudioCarry& Carry) { return Carry.Player == Player; });
	if (bDummy || Prop != EStudioProp::None)
	{
		FStudioCarry& Carry = Carries.AddDefaulted_GetRef();
		Carry.Player = Player;
		Carry.bDummy = bDummy;
		Carry.Prop = Prop;
	}
}

int32 AStudioPuzzle::GetPlayerIndex(const AFourFacingFearCharacter* Player)
{
	const AGameStateBase* GameState = Player ? Player->GetWorld()->GetGameState() : nullptr;
	return GameState ? FMath::Max(0, GameState->PlayerArray.IndexOfByKey(Player->GetPlayerState())) : 0;
}

FString AStudioPuzzle::Describe(EStudioSpot Kind, int32 Index, const AFourFacingFearCharacter* Player, bool bGrab) const
{
	using namespace FourFacingFearStudio;

	const bool bCountdown = Phase == EStudioPhase::Countdown;
	if (!Player || (Phase != EStudioPhase::Posing && !bCountdown))
	{
		return FString();
	}

	const FStudioCarry* Carry = FindCarry(Player);
	const bool bHasDummy = Carry && Carry->bDummy;
	const EStudioProp Prop = Carry ? Carry->Prop : EStudioProp::None;
	const auto GetPropName = [](EStudioProp Named) { return PropNames[static_cast<int32>(Named)]; };

	switch (Kind)
	{
	case EStudioSpot::Prop:
	{
		const EStudioProp Wanted = static_cast<EStudioProp>(Index);
		if (!bGrab)
		{
			return FString();
		}
		if (bHasDummy)
		{
			return TEXT("!You have a dummy in your arms");
		}
		return Prop == Wanted ? FString::Printf(TEXT("Put the %s back"), GetPropName(Wanted)) : FString::Printf(TEXT("Take the %s"), GetPropName(Wanted));
	}

	case EStudioSpot::Pile:
		if (!bGrab)
		{
			return FString();
		}
		if (bHasDummy)
		{
			return TEXT("Put the dummy back");
		}
		if (DummiesLeft <= 0)
		{
			return TEXT("!No dummy left: the players must pose");
		}
		return Prop != EStudioProp::None ? TEXT("!Your hands are full") : TEXT("Take a dummy");

	case EStudioSpot::Camera:
		if (bGrab || bCountdown)
		{
			return FString();
		}
		if (Photographer != Player)
		{
			const APlayerState* PhotographerState = Photographer ? Photographer->GetPlayerState() : nullptr;
			return FString::Printf(TEXT("!%s is the photographer"), PhotographerState ? *PhotographerState->GetPlayerName() : TEXT("Someone else"));
		}
		return TEXT("Look through the camera");

	default:
		break;
	}

	// The marks of the stage
	const FStudioPlace& Place = Places[Index];
	if (Place.Kind == EStudioKind::Monster)
	{
		return FString();
	}
	if (Place.Kind == EStudioKind::None)
	{
		if (bGrab || bHasDummy)
		{
			return bGrab && bHasDummy ? TEXT("Put the dummy here") : TEXT("");
		}
		if (Photographer == Player && Round != LastRound)
		{
			return TEXT("!You are the photographer: put a dummy or a friend here");
		}
		return TEXT("Pose here");
	}

	if (bGrab)
	{
		if (bHasDummy)
		{
			return FString();
		}
		if (Prop != EStudioProp::None)
		{
			return FString::Printf(TEXT("Put the %s on"), GetPropName(Prop));
		}

		// Undresses first
		if (Place.Prop != EStudioProp::None)
		{
			return FString::Printf(TEXT("Take the %s"), GetPropName(Place.Prop));
		}
		return Place.Kind == EStudioKind::Dummy ? TEXT("Take the dummy") : TEXT("");
	}
	return Place.Kind == EStudioKind::Dummy ? TEXT("Change its pose") : TEXT("");
}

void AStudioPuzzle::Use(EStudioSpot Kind, int32 Index, AFourFacingFearCharacter* Player, bool bGrab)
{
	// The text tells whether it is possible
	const FString Text = Describe(Kind, Index, Player, bGrab);
	if (!HasAuthority() || !Player || Player->IsHiding() || Text.IsEmpty() || Text.StartsWith(TEXT("!")))
	{
		return;
	}

	const FStudioCarry* CarryPtr = FindCarry(Player);
	const FStudioCarry Carry = CarryPtr ? *CarryPtr : FStudioCarry();
	const FVector SoundLocation = Player->GetActorLocation();
	const TCHAR* SoundName = TEXT("S_Pop");

	switch (Kind)
	{
	case EStudioSpot::Prop:
		// Taking another one puts the first one back
		SetCarry(Player, false, Carry.Prop == static_cast<EStudioProp>(Index) ? EStudioProp::None : static_cast<EStudioProp>(Index));
		break;

	case EStudioSpot::Pile:
		SetCarry(Player, !Carry.bDummy, EStudioProp::None);
		SoundName = TEXT("S_Wood");
		break;

	case EStudioSpot::Camera:
		SetCarry(Player, false, EStudioProp::None);
		bShooting = true;
		Player->StartHiding(GetActorTransform().TransformPosition(FVector(-190.0, 0.0, 98.0)), GetActorTransform().TransformPosition(FVector(-245.0, 0.0, 100.0)));
		break;

	default:
	{
		FStudioPlace& Place = Places[Index];
		SoundName = TEXT("S_Wood");
		if (Place.Kind == EStudioKind::None)
		{
			Place = FStudioPlace();
			Place.Kind = Carry.bDummy ? EStudioKind::Dummy : EStudioKind::Player;
			Place.Prop = Carry.Prop;
			SetCarry(Player, false, EStudioProp::None);
			if (Place.Kind == EStudioKind::Player)
			{
				const FVector Location = FourFacingFearStudio::GetPlaceLocation(Index);
				Place.Player = Player;
				Player->StartHiding(GetActorTransform().TransformPosition(Location + FVector(0.0, 0.0, 98.0)), GetActorTransform().TransformPosition(Location + FVector(-95.0, 0.0, 100.0)));
				if (AFourFacingFearPlayerController* PlayerController = Player->GetController<AFourFacingFearPlayerController>())
				{
					// The view of the player turns around the figure, starting from the front
					PlayerController->ClientSetRotation(FRotator(-8.0, GetActorRotation().Yaw, 0.0));
				}
			}
		}
		else if (bGrab && Carry.Prop != EStudioProp::None)
		{
			// Swaps if the figure already wears something
			SetCarry(Player, false, Place.Prop);
			Place.Prop = Carry.Prop;
			SoundName = TEXT("S_Squeak");
		}
		else if (bGrab && Place.Prop != EStudioProp::None)
		{
			SetCarry(Player, false, Place.Prop);
			Place.Prop = EStudioProp::None;
			SoundName = TEXT("S_Pop");
		}
		else if (bGrab)
		{
			Place = FStudioPlace();
			SetCarry(Player, true, EStudioProp::None);
		}
		else
		{
			Place.Pose = static_cast<EStudioPose>((static_cast<int32>(Place.Pose) + 1) % static_cast<int32>(EStudioPose::Count));
		}
		break;
	}
	}

	MulticastSound(SoundName);
	ForceNetUpdate();
}

void AStudioPuzzle::PressKey(AFourFacingFearCharacter* Player, bool bLeave)
{
	const bool bActive = Phase == EStudioPhase::Posing || Phase == EStudioPhase::Countdown;
	if (!HasAuthority() || !bActive)
	{
		return;
	}

	if (IsShooting(Player))
	{
		if (bLeave)
		{
			StopShooting();
		}
		else
		{
			Shoot();
		}
		return;
	}

	const int32 Index = FindPlaceOf(Player);
	if (Index == INDEX_NONE)
	{
		return;
	}
	if (bLeave)
	{
		FreePlace(Index, true);
	}
	else
	{
		Places[Index].Pose = static_cast<EStudioPose>((static_cast<int32>(Places[Index].Pose) + 1) % static_cast<int32>(EStudioPose::Count));
	}
	MulticastSound(TEXT("S_Wood"));
	ForceNetUpdate();
}

void AStudioPuzzle::FreePlace(int32 Place, bool bPlayerLeaves)
{
	const FStudioPlace Old = Places[Place];
	Places[Place] = FStudioPlace();
	if (bPlayerLeaves && Old.Kind == EStudioKind::Player && IsValid(Old.Player))
	{
		// Keeps the accessory
		SetCarry(Old.Player, false, Old.Prop);
		Old.Player->StopHiding();
	}
}

void AStudioPuzzle::StopShooting()
{
	if (bShooting)
	{
		bShooting = false;
		if (IsValid(Photographer))
		{
			Photographer->StopHiding();
		}
	}
}

void AStudioPuzzle::GetView(const AFourFacingFearCharacter* Player, FMinimalViewInfo& OutView) const
{
	using namespace FourFacingFearStudio;

	if (IsShooting(Player))
	{
		OutView.Location = GetActorTransform().TransformPosition(Lens);
		OutView.Rotation = (GetActorQuat() * LensRotation.Quaternion()).Rotator();
		OutView.FOV = LensAngle;

		// The scene is on the left of the screen: the view is wider, and its center moves
		int32 ScreenX = 0;
		int32 ScreenY = 0;
		if (const APlayerController* PlayerController = Player->GetController<APlayerController>())
		{
			PlayerController->GetViewportSize(ScreenX, ScreenY);
		}
		if (ScreenX > 0 && ScreenY > 0)
		{
			FBox2D Scene;
			FBox2D ModelBox;
			GetViewfinder(FVector2D(ScreenX, ScreenY), Scene, ModelBox);
			const double HalfAngle = FMath::Atan(FMath::Tan(FMath::DegreesToRadians(LensAngle * 0.5)) * ScreenX / Scene.GetSize().X);
			OutView.FOV = static_cast<float>(FMath::RadiansToDegrees(HalfAngle) * 2.0);
			OutView.AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
			OutView.OffCenterProjectionOffset = FVector2D(1.0 - 2.0 * Scene.GetCenter().X / ScreenX, 2.0 * Scene.GetCenter().Y / ScreenY - 1.0);
		}
		return;
	}

	const int32 Index = FindPlaceOf(Player);
	if (Index != INDEX_NONE)
	{
		// Turns around the figure, but never behind the backdrop
		const FRotator Control = Player->GetControlRotation();
		const double BaseYaw = GetActorRotation().Yaw;
		const FRotator View(FMath::ClampAngle(Control.Pitch, -40.0, 12.0), BaseYaw + FMath::Clamp(FMath::FindDeltaAngleDegrees(BaseYaw, Control.Yaw), -65.0, 65.0), 0.0);
		const FVector Focus = GetActorTransform().TransformPosition(GetPlaceLocation(Index) + FVector(0.0, 0.0, 108.0));
		OutView.Location = Focus - View.Vector() * 285.0;
		OutView.Rotation = View;
		OutView.FOV = 75.0f;
	}
}

void AStudioPuzzle::GetViewfinder(const FVector2D& ScreenSize, FBox2D& OutScene, FBox2D& OutModel)
{
	const double Margin = ScreenSize.Y * 0.037;
	const double ModelWidth = ScreenSize.X * 0.24;

	// The paper around the model is a bit wider than its picture. There is a line of text above and below the scene
	const double PaperBorder = ModelWidth * 0.035;
	const double MaxWidth = ScreenSize.X - Margin * 3.0 - ModelWidth - PaperBorder * 2.0;
	const FVector2D SceneSize = FVector2D(1.0, 1.0 / PhotoRatio) * FMath::Min(MaxWidth, ScreenSize.Y * 0.81 * PhotoRatio);

	// Both of them in the middle of the screen
	const double Total = SceneSize.X + Margin + ModelWidth + PaperBorder * 2.0;
	const FVector2D SceneCorner((ScreenSize.X - Total) * 0.5, (ScreenSize.Y - SceneSize.Y) * 0.5);
	const FVector2D ModelCorner(SceneCorner.X + SceneSize.X + Margin + PaperBorder, SceneCorner.Y + PaperBorder);
	OutScene = FBox2D(SceneCorner, SceneCorner + SceneSize);
	OutModel = FBox2D(ModelCorner, ModelCorner + FVector2D(ModelWidth, ModelWidth / PhotoRatio));
}

// ---------------------------------------------------------------------------------------------- rules

void AStudioPuzzle::Open()
{
	if (HasAuthority() && Phase == EStudioPhase::Closed)
	{
		// Time for the screens to fade
		Phase = EStudioPhase::Developing;
		PhaseTime = FourFacingFearStudio::FirstDelay;
		bLastPhotoGood = false;
		Round = INDEX_NONE;
		ForceNetUpdate();
	}
}

void AStudioPuzzle::TellEveryone(const FString& Text, const FLinearColor& Color) const
{
	if (const UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld()))
	{
		for (const AFourFacingFearCharacter* Player : Captivity->GetPlayers(EPlayerPlace::House))
		{
			if (AFourFacingFearPlayerController* PlayerController = Player->GetController<AFourFacingFearPlayerController>())
			{
				PlayerController->ClientShowMessage(Text, Color);
			}
		}
	}
}

void AStudioPuzzle::ReleaseEveryone()
{
	StopShooting();
	for (int32 Place = 0; Place < NumPlaces; ++Place)
	{
		FreePlace(Place, true);
	}
	Carries.Reset();
}

void AStudioPuzzle::StartRound(int32 NewRound)
{
	using namespace FourFacingFearStudio;

	ReleaseEveryone();
	Round = NewRound;
	Phase = EStudioPhase::Posing;
	SecondsLeft = 0;
	MonsterPlace = INDEX_NONE;
	bMonsterSeated = false;
	CheatTime = FMath::FRandRange(14.0f, 20.0f);
	MonsterTime = FMath::FRandRange(10.0f, 14.0f);
	Photographer = nullptr;
	PickPhotographer();
	MakeModel();
	OnRep_Model();
	ForceNetUpdate();

	const AFourFacingFearPlayerState* PlayerInfo = AFourFacingFearPlayerState::Get(Photographer);
	TellEveryone(FString::Printf(TEXT("%s: %s TAKES THE PICTURE!"), Rules[Round].Name, PlayerInfo ? *PlayerInfo->GetPlayerName().ToUpper() : TEXT("SOMEONE")), Hint);
	MulticastHint(Rules[Round].Hint);
}

void AStudioPuzzle::PickPhotographer()
{
	const UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	TArray<AFourFacingFearCharacter*> Players = Captivity ? Captivity->GetPlayers(EPlayerPlace::House) : TArray<AFourFacingFearCharacter*>();
	Players.Sort([](const AFourFacingFearCharacter& First, const AFourFacingFearCharacter& Second) { return GetPlayerIndex(&First) < GetPlayerIndex(&Second); });
	Photographer = Players.IsEmpty() ? nullptr : Players[Round % Players.Num()];
}

void AStudioPuzzle::MakeModel()
{
	using namespace FourFacingFearStudio;

	const FRoundRules& Rule = Rules[Round];
	const auto Shuffle = [](TArray<int32>& Values)
	{
		for (int32 Index = Values.Num() - 1; Index > 0; --Index)
		{
			Values.Swap(Index, FMath::RandRange(0, Index));
		}
	};

	TArray<int32> Free;
	for (int32 Place = 0; Place < NumPlaces; ++Place)
	{
		if (Round != LastRound || Place != MonsterSeat)
		{
			Free.Add(Place);
		}
	}
	TArray<int32> Poses;
	for (int32 Pose = 0; Pose < static_cast<int32>(EStudioPose::Count); ++Pose)
	{
		Poses.Add(Pose);
	}
	TArray<int32> Props;
	for (int32 Prop = 1; Prop < static_cast<int32>(EStudioProp::Count); ++Prop)
	{
		Props.Add(Prop);
	}
	Shuffle(Free);
	Shuffle(Poses);
	Shuffle(Props);

	// Never twice the same pose or the same accessory on a picture
	Model.Reset();
	Model.SetNum(NumPlaces);
	for (int32 Index = 0; Index < Rule.NumFigures; ++Index)
	{
		FStudioPlace& Place = Model[Free[Index]];
		Place.Kind = EStudioKind::Dummy;
		Place.Pose = static_cast<EStudioPose>(Poses[Index]);
		Place.Prop = Index < Rule.NumProps ? static_cast<EStudioProp>(Props[Index]) : EStudioProp::None;
	}
	if (Round == LastRound)
	{
		Model[MonsterSeat].Kind = EStudioKind::Monster;
	}
}

int32 AStudioPuzzle::GetAllowedDummies() const
{
	const UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	if (!Captivity || Round < 0)
	{
		return 0;
	}

	// Every player who does not hold the camera must pose
	const int32 NumPlayers = Captivity->GetPlayers(EPlayerPlace::House).Num();
	const int32 NumPosers = Round == FourFacingFearStudio::LastRound ? NumPlayers : NumPlayers - 1;
	return FMath::Max(0, FourFacingFearStudio::Rules[Round].NumFigures - NumPosers);
}

int32 AStudioPuzzle::CountDummies() const
{
	int32 NumDummies = 0;
	for (const FStudioPlace& Place : Places)
	{
		NumDummies += Place.Kind == EStudioKind::Dummy ? 1 : 0;
	}
	for (const FStudioCarry& Carry : Carries)
	{
		NumDummies += Carry.bDummy ? 1 : 0;
	}
	return NumDummies;
}

void AStudioPuzzle::Shoot()
{
	using namespace FourFacingFearStudio;

	if (Phase != EStudioPhase::Posing)
	{
		return;
	}
	if (Round != LastRound)
	{
		TakePhoto();
		return;
	}

	// The photographer has to run
	Phase = EStudioPhase::Countdown;
	CountdownTime = SelfTimer;
	SecondsLeft = SelfTimer;
	bMonsterSeated = false;
	StopShooting();
	OnRep_SecondsLeft();
	TellEveryone(TEXT("SELF-TIMER! EVERYBODY IN THE PICTURE!"), Hint);
	ForceNetUpdate();
}

void AStudioPuzzle::TakePhoto()
{
	using namespace FourFacingFearStudio;

	int32 Errors = 0;
	for (int32 Index = 0; Index < NumPlaces; ++Index)
	{
		const FStudioPlace& Wanted = Model[Index];
		const FStudioPlace& Found = Places[Index];
		const bool bMonster = Wanted.Kind == EStudioKind::Monster || Found.Kind == EStudioKind::Monster;
		const bool bSame = bMonster ? Wanted.Kind == Found.Kind
			: IsFigure(Wanted) == IsFigure(Found) && (!IsFigure(Wanted) || (Wanted.Pose == Found.Pose && Wanted.Prop == Found.Prop));
		Errors |= bSame ? 0 : 1 << Index;
	}

	const int32 BombPlace = Round == HauntedRound ? MonsterPlace : INDEX_NONE;
	bLastPhotoGood = Errors == 0 && BombPlace == INDEX_NONE;
	Phase = EStudioPhase::Developing;
	PhaseTime = DevelopDuration;
	SecondsLeft = 0;
	MulticastPhoto(Places, Errors, BombPlace, Round);
	ForceNetUpdate();
}

void AStudioPuzzle::FinishPhoto()
{
	using namespace FourFacingFearStudio;

	if (Round == INDEX_NONE)
	{
		StartRound(0);
		return;
	}

	if (!bLastPhotoGood)
	{
		// Everybody stays in place to fix the mistakes, except the monster
		if (Round == LastRound)
		{
			Places[MonsterSeat] = Places[MonsterSeat].Kind == EStudioKind::Monster ? FStudioPlace() : Places[MonsterSeat];
		}
		Phase = EStudioPhase::Posing;
		MonsterPlace = INDEX_NONE;
		MonsterTime = FMath::FRandRange(6.0f, 9.0f);
		ForceNetUpdate();
		Fail();
		return;
	}

	if (Round < LastRound)
	{
		StartRound(Round + 1);
		return;
	}

	ReleaseEveryone();
	Phase = EStudioPhase::Done;
	Photographer = nullptr;
	Solve();
	ForceNetUpdate();
}

void AStudioPuzzle::Skip()
{
	if (HasAuthority() && Phase != EStudioPhase::Closed && Phase != EStudioPhase::Done && Round != INDEX_NONE)
	{
		bLastPhotoGood = true;
		FinishPhoto();
	}
}

void AStudioPuzzle::CheckPlayers()
{
	const auto IsHere = [this](const AFourFacingFearCharacter* Player)
	{
		const AFourFacingFearPlayerState* PlayerInfo = IsValid(Player) ? AFourFacingFearPlayerState::Get(Player) : nullptr;
		return PlayerInfo && PlayerInfo->GetPlace() == EPlayerPlace::House;
	};

	// Taken by the boar, or gone from the game
	for (int32 Index = 0; Index < NumPlaces; ++Index)
	{
		if (Places[Index].Kind == EStudioKind::Player && (!IsHere(Places[Index].Player) || !Places[Index].Player->IsHiding()))
		{
			FreePlace(Index, false);
		}
	}
	Carries.RemoveAll([&IsHere](const FStudioCarry& Carry) { return !IsHere(Carry.Player); });

	if (bShooting && (!IsHere(Photographer) || !Photographer->IsHiding()))
	{
		bShooting = false;
	}
	if (Phase == EStudioPhase::Posing && !IsHere(Photographer))
	{
		PickPhotographer();
	}
	DummiesLeft = Phase == EStudioPhase::Posing || Phase == EStudioPhase::Countdown ? FMath::Clamp(GetAllowedDummies() - CountDummies(), 0, 4) : 0;
}

void AStudioPuzzle::UpdateCheats(float DeltaSeconds)
{
	if (Round != FourFacingFearStudio::CheatRound || Phase != EStudioPhase::Posing)
	{
		return;
	}

	CheatTime -= DeltaSeconds;
	if (CheatTime > 0.0f)
	{
		return;
	}
	CheatTime = FMath::FRandRange(16.0f, 24.0f);

	TArray<int32> Dummies;
	for (int32 Index = 0; Index < NumPlaces; ++Index)
	{
		if (Places[Index].Kind == EStudioKind::Dummy)
		{
			Dummies.Add(Index);
		}
	}
	if (Dummies.IsEmpty())
	{
		return;
	}

	// Another pose, or another accessory
	FStudioPlace& Cheater = Places[Dummies[FMath::RandHelper(Dummies.Num())]];
	if (FMath::RandBool())
	{
		const int32 NumPoses = static_cast<int32>(EStudioPose::Count);
		Cheater.Pose = static_cast<EStudioPose>((static_cast<int32>(Cheater.Pose) + FMath::RandRange(1, NumPoses - 1)) % NumPoses);
	}
	else
	{
		const int32 NumProps = static_cast<int32>(EStudioProp::Count);
		Cheater.Prop = static_cast<EStudioProp>((static_cast<int32>(Cheater.Prop) + FMath::RandRange(1, NumProps - 1)) % NumProps);
	}
	MulticastSound(TEXT("S_Giggle"), 0.9f);
	ForceNetUpdate();
}

void AStudioPuzzle::UpdateMonster(float DeltaSeconds)
{
	using namespace FourFacingFearStudio;

	if (Round != HauntedRound || Phase != EStudioPhase::Posing)
	{
		return;
	}

	MonsterTime -= DeltaSeconds;
	if (MonsterPlace == INDEX_NONE)
	{
		if (MonsterTime > 0.0f)
		{
			return;
		}

		// Prefers the players
		TArray<int32> Choices;
		for (int32 Index = 0; Index < NumPlaces; ++Index)
		{
			if (IsFigure(Places[Index]))
			{
				Choices.Add(Index);
				if (Places[Index].Kind == EStudioKind::Player)
				{
					Choices.Add(Index);
					Choices.Add(Index);
				}
			}
		}
		if (Choices.IsEmpty())
		{
			MonsterTime = 3.0f;
			return;
		}
		MonsterPlace = Choices[FMath::RandHelper(Choices.Num())];
		MonsterTime = ThreatDuration;
		BreathTime = 1.0f;
		OnRep_MonsterPlace();
		ForceNetUpdate();
		return;
	}

	FStudioPlace& Victim = Places[MonsterPlace];
	if (!IsFigure(Victim))
	{
		// They left in time
		MonsterPlace = INDEX_NONE;
		MonsterTime = FMath::FRandRange(8.0f, 12.0f);
		ForceNetUpdate();
		return;
	}

	// The one who poses only hears it
	BreathTime -= DeltaSeconds;
	if (BreathTime <= 0.0f && Victim.Kind == EStudioKind::Player && IsValid(Victim.Player))
	{
		BreathTime = 3.2f;
		if (AFourFacingFearPlayerController* PlayerController = Victim.Player->GetController<AFourFacingFearPlayerController>())
		{
			PlayerController->ClientPlaySoundByName(TEXT("S_Breath"), 0.6f);
		}
	}

	if (MonsterTime <= 0.0f)
	{
		if (Victim.Kind == EStudioKind::Player)
		{
			AFourFacingFearCharacter* Caught = Victim.Player;
			if (AHouseAmbience* Ambience = AHouseAmbience::Get(GetWorld()))
			{
				Ambience->Catch(Caught);
			}
		}
		else
		{
			// Dummies taste bad: it breaks the pose instead
			Victim.Pose = static_cast<EStudioPose>((static_cast<int32>(Victim.Pose) + 1) % static_cast<int32>(EStudioPose::Count));
			MulticastSound(TEXT("S_Burp"), 0.6f);
		}
		MonsterPlace = INDEX_NONE;
		MonsterTime = FMath::FRandRange(12.0f, 16.0f);
		ForceNetUpdate();
	}
}

void AStudioPuzzle::UpdateCountdown(float DeltaSeconds)
{
	using namespace FourFacingFearStudio;

	if (Phase != EStudioPhase::Countdown)
	{
		return;
	}

	CountdownTime -= DeltaSeconds;
	if (CountdownTime <= 0.0f)
	{
		TakePhoto();
		return;
	}

	const int32 NewSeconds = FMath::CeilToInt32(CountdownTime);
	if (NewSeconds != SecondsLeft)
	{
		SecondsLeft = NewSeconds;
		OnRep_SecondsLeft();
		ForceNetUpdate();
	}

	// In the dark, it takes its seat
	if (SecondsLeft <= MonsterEntrance && !bMonsterSeated)
	{
		bMonsterSeated = true;
		const FStudioPlace Seated = Places[MonsterSeat];
		MulticastSound(TEXT("S_CreatureGrowl"), 0.9f);
		if (Seated.Kind == EStudioKind::Player)
		{
			// Somebody is in its seat
			if (AHouseAmbience* Ambience = AHouseAmbience::Get(GetWorld()))
			{
				Ambience->Catch(Seated.Player);
			}
			return;
		}
		Places[MonsterSeat] = FStudioPlace();
		Places[MonsterSeat].Kind = EStudioKind::Monster;
		ForceNetUpdate();
	}
}

void AStudioPuzzle::UpdateEnd(float DeltaSeconds)
{
	UCaptivityComponent* Captivity = UCaptivityComponent::Get(GetWorld());
	if (Phase != EStudioPhase::Done || bLeft || !Captivity)
	{
		return;
	}

	// Nobody leaves without the others
	const bool bTogether = !Captivity->IsAnyoneHeld() && Captivity->GetPlayers(EPlayerPlace::Attic).IsEmpty();
	EndTime = bTogether ? EndTime + DeltaSeconds : 0.0f;
	if (!bTogether && Captivity->IsAnyoneHeld() && !Captivity->GetPlayers(EPlayerPlace::House).IsEmpty())
	{
		Captivity->StartRescue();
	}
	if (EndTime >= 2.0f)
	{
		// The door of the studio leads to the living room
		if (Captivity->GoToSalon())
		{
			bLeft = true;
			return;
		}
		if (AFourFacingFearGameMode* GameMode = GetWorld()->GetAuthGameMode<AFourFacingFearGameMode>())
		{
			GameMode->NotifyEscaped();
		}
	}
}

// ---------------------------------------------------------------------------------------------- every machine

bool AStudioPuzzle::IsLocalPlayerHere() const
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	return Pawn && Contains(Pawn->GetActorLocation()) && AFourFacingFearPlayerState::GetLocalPlace(GetWorld()) == EPlayerPlace::House;
}

void AStudioPuzzle::GoDark(float Duration)
{
	DarkTime = FMath::Max(DarkTime, Duration);
	if (AHouseAmbience* Ambience = AHouseAmbience::Get(GetWorld()); Ambience && IsLocalPlayerHere())
	{
		Ambience->StartLocalBlackout(Duration);
	}
}

void AStudioPuzzle::MulticastSound_Implementation(const FString& SoundName, float DarkDuration)
{
	const bool bDark = DarkDuration > 0.0f;
	if (bDark)
	{
		GoDark(DarkDuration);
	}
	const FVector Location = GetActorTransform().TransformPosition(FVector(FourFacingFearStudio::StageX, 0.0, 120.0));
	AHouseAmbience::PlayWorldSound(this, *SoundName, Location, bDark ? 1.0f : 0.6f);
}

void AStudioPuzzle::MulticastHint_Implementation(const FString& Text)
{
	AFourFacingFearPlayerController* PlayerController = Cast<AFourFacingFearPlayerController>(GetWorld()->GetFirstPlayerController());
	if (PlayerController && IsLocalPlayerHere())
	{
		PlayerController->ShowSubtitle(Text);
	}
}

void AStudioPuzzle::MulticastPhoto_Implementation(const TArray<FStudioPlace>& Shot, int32 Errors, int32 BombPlace, int32 PhotoRound)
{
	// Drawn by the next Tick, once every figure is ready
	PendingShot = Shot;
	PendingPhoto = FStudioPhoto();
	PendingPhoto.Errors = Errors;
	PendingPhoto.BombPlace = BombPlace;
	PendingPhoto.Round = PhotoRound;
	PendingPhoto.bGood = Errors == 0 && BombPlace == INDEX_NONE;
	bPhotoPending = true;
}

void AStudioPuzzle::OnRep_Model()
{
	if (Canvases.IsEmpty())
	{
		return;
	}

	const int32 Shown = FMath::Clamp(Round, 0, NumRounds - 1);
	for (UStaticMeshComponent* Canvas : Canvases)
	{
		Canvas->SetMaterial(0, ADenActor::LoadMaterial(FString::Printf(TEXT("Backdrop%d"), Shown + 1)));
	}
	for (int32 Index = 0; Index < ModelFigures.Num() && Index < Model.Num(); ++Index)
	{
		ModelFigures[Index]->Set(Model[Index].Kind, Model[Index].Pose, Model[Index].Prop, FPlayerLook(), true);
	}
	ModelMonster->Show(Model.IsValidIndex(MonsterSeat) && Model[MonsterSeat].Kind == EStudioKind::Monster);
	ModelDelay = 0.5f;
	NumModelDraws = 0;
}

void AStudioPuzzle::OnRep_SecondsLeft()
{
	if (SecondsLeft > 0 && HasActorBegunPlay())
	{
		const FVector Location = GetActorTransform().TransformPosition(FourFacingFearStudio::Lens);
		AHouseAmbience::PlayWorldSound(this, SecondsLeft <= 3 ? TEXT("S_Blip") : TEXT("S_Tick"), Location, 1.0f);
	}
}

void AStudioPuzzle::OnRep_MonsterPlace()
{
	MonsterAge = 0.0f;
}

UTextureRenderTarget2D* AStudioPuzzle::MakePicture()
{
	return UKismetRenderingLibrary::CreateRenderTarget2D(this, 768, 512, RTF_RGBA16f);
}

void AStudioPuzzle::Capture(UTextureRenderTarget2D* Target, bool bModel)
{
	using namespace FourFacingFearStudio;

	UPointLightComponent* Light = bModel ? ModelFlashLight : FlashLight;
	Light->SetIntensity(FlashIntensity);
	Light->SetVisibility(true);

	CameraCapture->SetRelativeLocationAndRotation(Lens + (bModel ? ModelOffset : FVector::ZeroVector), LensRotation);
	CameraCapture->TextureTarget = Target;
	CameraCapture->CaptureScene();

	if (bModel)
	{
		Light->SetVisibility(false);
	}
}

void AStudioPuzzle::UpdatePictures(float DeltaSeconds)
{
	using namespace FourFacingFearStudio;

	// What the photographer has to copy
	if (ModelDelay > 0.0f && Phase != EStudioPhase::Closed)
	{
		ModelDelay -= DeltaSeconds;
		if (ModelDelay <= 0.0f)
		{
			Capture(ModelPicture, true);
			ModelDelay = ++NumModelDraws < 2 ? 1.5f : -1.0f;
		}
	}

	const float OldAge = PhotoAge;
	PhotoAge += DeltaSeconds;
	if (!bPhotoPending)
	{
		PlayPhotoSounds(OldAge);
		return;
	}
	bPhotoPending = false;

	for (int32 Index = 0; Index < Figures.Num() && Index < PendingShot.Num(); ++Index)
	{
		const FStudioPlace& Place = PendingShot[Index];
		Figures[Index]->Set(Place.Kind, Place.Pose, Place.Prop, FPlayerLook::Of(Place.Player), true);
	}

	// The camera sees the monster even when nobody does. It comes closer at each picture
	const bool bSeated = PendingShot.IsValidIndex(MonsterSeat) && PendingShot[MonsterSeat].Kind == EStudioKind::Monster;
	bool bInPicture = true;
	if (bSeated)
	{
		Monster->SetRelativeLocationAndRotation(GetPlaceLocation(MonsterSeat), FRotator(0.0, 180.0, 0.0));
		Monster->Smile();
	}
	else if (PendingPhoto.BombPlace != INDEX_NONE)
	{
		Monster->SetRelativeLocationAndRotation(GetPlaceLocation(PendingPhoto.BombPlace) + FVector(52.0, 26.0, 0.0), FRotator(0.0, 186.0, 0.0));
		Monster->Threaten(0.8f);
	}
	else if (PendingPhoto.Round >= 1 && PendingPhoto.Round < HauntedRound)
	{
		// Peeks from the side of the backdrop
		const double Side = PendingPhoto.Round == 1 ? 1.0 : -1.0;
		Monster->SetRelativeLocationAndRotation(FVector(PendingPhoto.Round == 1 ? 640.0 : 560.0, Side * 338.0, 0.0), FRotator(0.0, 180.0 + Side * 22.0, 0.0));
		Monster->Threaten(0.15f);
	}
	else
	{
		bInPicture = false;
	}
	Monster->Show(bInPicture);

	PendingPhoto.Texture = MakePicture();
	Capture(PendingPhoto.Texture, false);
	Monster->Show(bSeated);
	FlashTime = 0.12f;
	PhotoAge = 0.0f;

	// The oldest one leaves the wall
	if (Photos.Num() >= MaxPhotos)
	{
		Photos.RemoveAt(0);
	}
	Photos.Add(PendingPhoto);
	UStaticMeshComponent* WallPhoto = WallPhotos[NumPhotos % WallPhotos.Num()];
	++NumPhotos;
	if (UMaterialInstanceDynamic* Material = WallPhoto->CreateDynamicMaterialInstance(0, ADenActor::LoadMaterial(TEXT("Photo"))))
	{
		Material->SetTextureParameterValue(TEXT("Photo"), PendingPhoto.Texture);
	}
	WallPhoto->SetVisibility(true);

	AHouseAmbience::PlayWorldSound(this, TEXT("S_Flash"), GetActorTransform().TransformPosition(Lens));
}

void AStudioPuzzle::PlayPhotoSounds(float OldAge)
{
	using namespace FourFacingFearStudio;

	if (OldAge > DevelopDuration || Photos.IsEmpty())
	{
		return;
	}
	const auto IsTime = [this, OldAge](float Time) { return OldAge < Time && PhotoAge >= Time; };

	if (IsTime(0.12f))
	{
		GoDark(DarkDuration);
	}

	// Somebody walks in the dark, from the backdrop to the camera
	for (int32 Step = 0; Step < 3; ++Step)
	{
		if (IsTime(0.7f + 0.45f * Step))
		{
			const FVector Location(420.0 - 230.0 * Step, 150.0 - 110.0 * Step, 20.0);
			AHouseAmbience::PlayWorldSound(this, TEXT("S_CreatureStep"), GetActorTransform().TransformPosition(Location), 0.8f);
		}
	}
	if (IsTime(0.5f))
	{
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Photo"), GetActorTransform().TransformPosition(Lens), 0.8f);
	}
	if (IsTime(ResultTime))
	{
		AHouseAmbience::PlayWorldSound(this, Photos.Last().bGood ? TEXT("S_Tada") : TEXT("S_Honk"), GetActorTransform().TransformPosition(Lens), 0.8f);
	}
}

FVector2D AStudioPuzzle::GetPlaceOnPhoto(int32 Place, bool bMonster) const
{
	using namespace FourFacingFearStudio;

	const FVector Target = GetPlaceLocation(Place) + (bMonster ? FVector(52.0, 26.0, 165.0) : FVector(0.0, 0.0, 95.0));
	const FVector Local = LensRotation.UnrotateVector(Target - Lens);
	const double HalfWidth = FMath::Tan(FMath::DegreesToRadians(LensAngle * 0.5)) * Local.X;
	return FVector2D(0.5 + 0.5 * Local.Y / HalfWidth, 0.5 - 0.5 * Local.Z * PhotoRatio / HalfWidth);
}

void AStudioPuzzle::UpdateLights(float DeltaSeconds)
{
	using namespace FourFacingFearStudio;

	DarkTime = FMath::Max(0.0f, DarkTime - DeltaSeconds);
	ShownLamp = DarkTime > 0.0f ? 0.0f : FMath::FInterpConstantTo(ShownLamp, 1.0f, DeltaSeconds, 3.0f);

	const float Flicker = 0.94f + 0.06f * FMath::PerlinNoise1D(GetWorld()->GetTimeSeconds() * 3.0f);
	RoomLights[0]->SetIntensity(ChandelierIntensity * LampMultiplier * ShownLamp);
	for (USpotLightComponent* Light : StageLights)
	{
		// They have their own batteries: weaker when the house gets angry, but never off for long
		Light->SetIntensity(StageIntensity * Flicker * ShownLamp * FMath::Lerp(0.22f, 1.0f, FMath::Clamp(LampMultiplier, 0.0f, 1.0f)));
	}

	if (FlashTime > 0.0f)
	{
		FlashTime -= DeltaSeconds;
		if (FlashTime <= 0.0f)
		{
			FlashLight->SetVisibility(false);
		}
	}
}

void AStudioPuzzle::UpdateFigures(float DeltaSeconds)
{
	// The picture has the last word while everybody looks at it
	const bool bFrozen = PhotoAge < 0.5f;
	for (int32 Index = 0; Index < Figures.Num() && Index < Places.Num(); ++Index)
	{
		if (!bFrozen)
		{
			const FStudioPlace& Place = Places[Index];
			Figures[Index]->Set(Place.Kind, Place.Pose, Place.Prop, FPlayerLook::Of(Place.Player), DarkTime > 0.0f);
		}
		Figures[Index]->Animate(DeltaSeconds);
	}

	for (int32 Index = 0; Index < PileFigures.Num(); ++Index)
	{
		PileFigures[Index]->Set(Index < DummiesLeft ? EStudioKind::Dummy : EStudioKind::None, EStudioPose::Stand, EStudioProp::None, FPlayerLook(), true);
	}
	PhotographerFigure->Set(bShooting ? EStudioKind::Player : EStudioKind::None, EStudioPose::Stand, EStudioProp::None, FPlayerLook::Of(Photographer), true);
}

void AStudioPuzzle::UpdateCarried()
{
	for (int32 Index = 0; Index < CarriedFigures.Num(); ++Index)
	{
		const FStudioCarry* Carry = Carries.IsValidIndex(Index) && IsValid(Carries[Index].Player) ? &Carries[Index] : nullptr;
		const bool bDummy = Carry && Carry->bDummy;
		const bool bProp = Carry && Carry->Prop != EStudioProp::None;
		CarriedFigures[Index]->Set(bDummy ? EStudioKind::Dummy : EStudioKind::None, EStudioPose::ArmsUp, EStudioProp::None, FPlayerLook(), true);
		CarriedProps[Index]->SetVisibility(bProp);
		if (!Carry)
		{
			continue;
		}

		// In front of the eyes of its owner, or at the height of their hands for the others
		const AFourFacingFearCharacter* Player = Carry->Player;
		const FRotator View(Player->IsLocallyControlled() ? Player->GetControlRotation().Pitch : 0.0, Player->GetActorRotation().Yaw, 0.0);
		const FVector Eyes = Player->GetPawnViewLocation();
		const FRotationMatrix Axes(View);
		if (bDummy)
		{
			// Under the arm, feet first
			const FVector Side = FRotationMatrix(FRotator(0.0, View.Yaw, 0.0)).GetScaledAxis(EAxis::Y);
			const FVector Forward = FRotator(0.0, View.Yaw, 0.0).Vector();
			CarriedFigures[Index]->SetWorldLocationAndRotation(Player->GetActorLocation() + Side * 38.0 + Forward * 125.0 - FVector(0.0, 0.0, 12.0), FRotationMatrix::MakeFromZX(-Forward, FVector::UpVector).Rotator());
		}
		if (bProp)
		{
			const FString MeshName = UStudioFigure::GetPropMesh(Carry->Prop);
			CarriedProps[Index]->SetStaticMesh(ADenActor::LoadMesh(MeshName));
			CarriedProps[Index]->SetWorldLocationAndRotation(Eyes + Axes.GetScaledAxis(EAxis::X) * 58.0 + Axes.GetScaledAxis(EAxis::Y) * 26.0 - Axes.GetScaledAxis(EAxis::Z) * 27.0, FRotator(0.0, View.Yaw + 200.0, 0.0));
			CarriedProps[Index]->SetWorldScale3D(FVector(0.6));
		}
	}
}

void AStudioPuzzle::UpdateMonsterFigure(float DeltaSeconds)
{
	using namespace FourFacingFearStudio;

	MonsterAge += DeltaSeconds;
	if (PhotoAge < 0.2f)
	{
		return;
	}

	if (Places.IsValidIndex(MonsterSeat) && Places[MonsterSeat].Kind == EStudioKind::Monster)
	{
		Monster->SetRelativeLocationAndRotation(GetPlaceLocation(MonsterSeat), FRotator(0.0, 180.0, 0.0));
		Monster->Smile();
		Monster->Show(true);
		return;
	}

	// Only in the viewfinder
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const bool bSeen = MonsterPlace != INDEX_NONE && Phase == EStudioPhase::Posing && PlayerController && IsShooting(Cast<AFourFacingFearCharacter>(PlayerController->GetPawn()));
	Monster->Show(bSeen);
	if (bSeen)
	{
		const float Threat = FMath::Clamp(MonsterAge / ThreatDuration, 0.0f, 1.0f);
		const double Sway = 3.0 * FMath::Sin(MonsterAge * 1.7);
		Monster->SetRelativeLocationAndRotation(GetPlaceLocation(MonsterPlace) + FVector(FMath::Lerp(115.0, 48.0, static_cast<double>(Threat)), 26.0 + Sway, 0.0), FRotator(0.0, 186.0, 0.0));
		Monster->Threaten(Threat);
	}
}

void AStudioPuzzle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Phase == EStudioPhase::Closed || Figures.IsEmpty())
	{
		return;
	}

	if (HasAuthority())
	{
		CheckPlayers();
		if (Phase == EStudioPhase::Developing)
		{
			PhaseTime -= DeltaSeconds;
			if (PhaseTime <= 0.0f)
			{
				FinishPhoto();
			}
		}
		UpdateCheats(DeltaSeconds);
		UpdateMonster(DeltaSeconds);
		UpdateCountdown(DeltaSeconds);
		UpdateEnd(DeltaSeconds);
	}

	UpdateLights(DeltaSeconds);
	UpdateFigures(DeltaSeconds);
	UpdateCarried();
	UpdateMonsterFigure(DeltaSeconds);
	UpdatePictures(DeltaSeconds);
}
