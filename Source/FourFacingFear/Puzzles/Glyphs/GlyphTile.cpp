// Four Facing Fear

#include "GlyphTile.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Horror/HouseAmbience.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AGlyphTile::AGlyphTile()
{
	bReplicates = true;
	bAlwaysRelevant = true;

	Board = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Board"));
	Board->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Board);

	PrimaryActorTick.bCanEverTick = true;

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Board);
	Glow->SetUsingAbsoluteScale(true);
	Glow->SetRelativeLocation(FVector(500.0f, 0.0f, 0.0f));
	Glow->IntensityUnits = ELightUnits::Candelas;
	Glow->SetIntensity(0.0f);
	Glow->SetAttenuationRadius(120.0f);
	Glow->SetCastShadows(false);
	Glow->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Board->SetStaticMesh(CubeMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlatMaterial(TEXT("/Game/LevelPrototyping/Materials/M_FlatCol.M_FlatCol"));
	if (FlatMaterial.Succeeded())
	{
		FlatColorMaterial = FlatMaterial.Object;
	}
}

void AGlyphTile::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		Home = GetActorLocation();
		HomeYaw = GetActorRotation().Yaw;
	}
	else if (!Home.IsNearlyZero())
	{
		// The tile may be moving when a player joins
		SetActorLocationAndRotation(Home, FRotator(0.0f, HomeYaw, 0.0f));
	}
	BaseRotation = GetActorQuat();
	ShownHome = GetActorLocation();

	// The tiles never move together
	MotionTime = FMath::Abs(static_cast<float>(ShownHome.X * 0.37 + ShownHome.Y * 0.53 + ShownHome.Z * 0.71));

	const float BoardThickness = 4.0f;
	Board->SetWorldScale3D(FVector(BoardThickness, TileSize, TileSize) / 100.0f);

	BoardMaterial = Board->CreateDynamicMaterialInstance(0, FlatColorMaterial);
	CellMaterial = UMaterialInstanceDynamic::Create(FlatColorMaterial, this);
	if (CellMaterial)
	{
		CellMaterial->SetVectorParameterValue(TEXT("Base Color"), FLinearColor(0.9f, 0.85f, 0.7f));
	}

	// Leave a margin around the grid
	const float CellSize = TileSize / (GridSize + 1);
	const float Middle = (GridSize - 1) * 0.5f;

	for (int32 Row = 0; Row < GridSize; ++Row)
	{
		for (int32 Column = 0; Column < GridSize; ++Column)
		{
			UStaticMeshComponent* Cell = NewObject<UStaticMeshComponent>(this);
			Cell->SetMobility(EComponentMobility::Movable);
			Cell->SetStaticMesh(Board->GetStaticMesh());
			Cell->SetMaterial(0, CellMaterial);
			Cell->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
			Cell->SetCastShadow(false);
			Cell->SetupAttachment(Board);
			Cell->SetUsingAbsoluteScale(true);
			Cell->RegisterComponent();

			// Seen from the front, the first column is on the left, which is +Y
			const FVector Offset(BoardThickness * 0.5f, (Middle - Column) * CellSize, (Middle - Row) * CellSize);
			Cell->SetWorldLocation(GetActorLocation() + GetActorRotation().RotateVector(Offset));
			Cell->SetWorldScale3D(FVector(2.0f, CellSize * 0.95f, CellSize * 0.95f) / 100.0f);

			Cells.Add(Cell);
		}
	}

	RefreshVisuals();
}

void AGlyphTile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateGlow(DeltaSeconds);
	UpdateMotion(DeltaSeconds);
}

void AGlyphTile::UpdateMotion(float DeltaSeconds)
{
	MotionTime += DeltaSeconds;

	float TargetRoll = 0.0f;
	float TargetYaw = 0.0f;
	double Bob = 0.0;
	const bool bBlank = Glyph == 0;

	if (Twist == EGlyphTwist::Drunk && !bBlank)
	{
		TargetRoll = 32.0f * FMath::Sin(MotionTime * 1.9f) + 9.0f * FMath::Sin(MotionTime * 4.7f);
		Bob = 3.0 * FMath::Sin(MotionTime * 2.6f);
		if (FMath::FRand() < 0.025f * DeltaSeconds)
		{
			AHouseAmbience::PlayWorldSound(this, TEXT("S_Hiccup"), GetActorLocation(), 0.5f);
		}
	}
	else if (Twist == EGlyphTwist::UpsideDown)
	{
		TargetRoll = 180.0f;
	}
	else if (Twist == EGlyphTwist::Shy && !bBlank)
	{
		const bool bNewPeeking = FMath::Fmod(MotionTime, 5.0f) < 2.4f;
		if (bPeeking && !bNewPeeking && FMath::FRand() < 0.35f)
		{
			AHouseAmbience::PlayWorldSound(this, TEXT("S_Giggle"), GetActorLocation(), 0.35f);
		}
		bPeeking = bNewPeeking;
		TargetYaw = bPeeking ? 0.0f : 180.0f;
	}

	ShownRoll = FMath::FInterpTo(ShownRoll, TargetRoll, DeltaSeconds, 5.0f);
	ShownYaw = FMath::FInterpTo(ShownYaw, TargetYaw, DeltaSeconds, 9.0f);

	// The other machines may not know the place yet
	const FVector Target = Home.IsNearlyZero() ? ShownHome : FVector(Home);
	const double Distance = FVector::Dist(ShownHome, Target);
	ShownHome = FMath::VInterpTo(ShownHome, Target, DeltaSeconds, 5.0f);

	// Away from the wall while it turns or slides
	const double Forward = 20.0 * FMath::Abs(FMath::Sin(FMath::DegreesToRadians(ShownYaw))) + FMath::Min(Distance * 0.4, 18.0);
	const FQuat Rotation = BaseRotation * FRotator(0.0f, ShownYaw, ShownRoll).Quaternion();
	SetActorLocationAndRotation(ShownHome + BaseRotation.RotateVector(FVector(Forward, 0.0, Bob)), Rotation);
}

void AGlyphTile::UpdateGlow(float DeltaSeconds)
{
	// Quick flash that settles on a dim light
	const float Target = ShownState == EGlyphTileState::Normal ? 0.0f : 0.4f;
	GlowIntensity = FMath::FInterpTo(GlowIntensity, Target, DeltaSeconds, 5.0f);

	if (FMath::IsNearlyEqual(GlowIntensity, Target, 0.02f))
	{
		GlowIntensity = Target;
	}

	Glow->SetIntensity(GlowIntensity);
	Glow->SetVisibility(GlowIntensity > 0.0f);
}

void AGlyphTile::PlayFeedback()
{
	if (ShownState == EGlyphTileState::Correct)
	{
		GlowIntensity = 6.0f;
		Glow->SetLightColor(FLinearColor(0.1f, 1.0f, 0.25f));
		AHouseAmbience::PlayWorldSound(this, TEXT("S_Correct"), GetActorLocation(), 0.45f);
	}
	else if (ShownState == EGlyphTileState::Wrong)
	{
		// The house takes care of the sound
		GlowIntensity = 2.0f;
		Glow->SetLightColor(FLinearColor(1.0f, 0.05f, 0.02f));
	}
}

void AGlyphTile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGlyphTile, Glyph);
	DOREPLIFETIME(AGlyphTile, State);
	DOREPLIFETIME(AGlyphTile, bIsKey);
	DOREPLIFETIME(AGlyphTile, Twist);
	DOREPLIFETIME(AGlyphTile, Home);
	DOREPLIFETIME(AGlyphTile, HomeYaw);
}

void AGlyphTile::Interact_Implementation(APawn* InstigatorPawn)
{
	if (HasAuthority() && Glyph != 0)
	{
		OnPressed.Broadcast(this);
	}
}

void AGlyphTile::SetGlyph(int32 NewGlyph)
{
	if (HasAuthority())
	{
		Glyph = NewGlyph;
		State = EGlyphTileState::Normal;
		RefreshVisuals();
		ForceNetUpdate();
	}
}

void AGlyphTile::SetState(EGlyphTileState NewState)
{
	if (HasAuthority())
	{
		State = NewState;
		RefreshVisuals();
		ForceNetUpdate();
	}
}

void AGlyphTile::SetTwist(EGlyphTwist NewTwist)
{
	if (HasAuthority() && Twist != NewTwist)
	{
		Twist = NewTwist;
		ForceNetUpdate();
	}
}

void AGlyphTile::SetHome(const FVector& NewHome)
{
	if (HasAuthority())
	{
		Home = NewHome;
		ForceNetUpdate();
	}
}

void AGlyphTile::RefreshVisuals()
{
	if (HasActorBegunPlay() && ShownState != State)
	{
		ShownState = State;
		PlayFeedback();
	}

	// Replication can call this before BeginPlay, which refreshes again
	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		Cells[Index]->SetVisibility((Glyph & (1 << Index)) != 0);
	}

	if (BoardMaterial)
	{
		FLinearColor Color(0.02f, 0.02f, 0.025f);
		if (State == EGlyphTileState::Correct)
		{
			Color = FLinearColor(0.0f, 0.5f, 0.06f);
		}
		else if (State == EGlyphTileState::Wrong)
		{
			Color = FLinearColor(0.4f, 0.0f, 0.0f);
		}

		BoardMaterial->SetVectorParameterValue(TEXT("Base Color"), Color);
	}
}
