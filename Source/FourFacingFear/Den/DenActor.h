// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "DenActor.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UPaintedTextComponent;
enum class EPaintedTextStyle : uint8;

/** Chips on a table. The value is shown with as few chips as possible */
USTRUCT()
struct FChipPile
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Tens;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Fifties;

	void Show(int32 Value) const;
};

/**
 *  Base of everything found in the den and its attic.
 *  Their meshes are created by Tools/SetupProject.bat, so they are loaded by name.
 */
UCLASS(Abstract)
class FOURFACINGFEAR_API ADenActor : public AActor
{
	GENERATED_BODY()

public:

	ADenActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Loads a mesh of the Den folder, or returns null with a warning */
	static UStaticMesh* LoadMesh(const FString& Name);
	static UMaterialInterface* LoadMaterial(const FString& Name);

	/** Finds the only actor of a class in the level, or null */
	template <typename T>
	static T* Find(const UWorld* World)
	{
		TActorIterator<T> It(World);
		return It ? *It : nullptr;
	}

	/** Chips of a player on this table (server only) */
	virtual int32 GetChipsOf(const APawn* Player) const { return 0; }

	/** True while someone uses it: the boar does not hear what happens in the attic (server only) */
	virtual bool IsNoisy() const { return false; }

protected:

	virtual void BeginPlay() override;

	/** Only in a constructor. The mesh itself is loaded later */
	UStaticMeshComponent* AddMesh(FName ComponentName, const FString& MeshName, USceneComponent* Parent = nullptr);
	UPaintedTextComponent* AddText(FName ComponentName, const FVector& Location, const FRotator& Rotation, float Size, EPaintedTextStyle Style);

	/** Only in a constructor. Empty until Show is called */
	FChipPile AddChipPile(const FString& PileName, const FVector& Location);

	/** Takes the money of a bet. Tells the player if they cannot pay (server only) */
	static bool Pay(const APawn* Player, int32 Amount);

	/** Tells something to a player who did something wrong (server only) */
	static void Warn(const APawn* Player, const FString& Text);

	void ApplyMeshes();

	/** An actor saved in a level keeps its old hierarchy when the class changes. Puts back the one of the class */
	void RestoreHierarchy();

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> DenRoot;

private:

	/** Name of the mesh of each component */
	TMap<FName, FString> MeshNames;
};
