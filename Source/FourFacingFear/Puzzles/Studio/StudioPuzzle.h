// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Puzzles/PuzzleBase.h"
#include "StudioFigure.h"
#include "StudioPuzzle.generated.h"

class AFourFacingFearCharacter;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneCaptureComponent2D;
class USpotLightComponent;
class UStaticMeshComponent;
class UTextureRenderTarget2D;
enum class EStudioSpot : uint8;
struct FMinimalViewInfo;

/** Who stands on a mark of the studio, and how */
USTRUCT()
struct FStudioPlace
{
	GENERATED_BODY()

	UPROPERTY()
	EStudioKind Kind = EStudioKind::None;

	UPROPERTY()
	EStudioPose Pose = EStudioPose::Stand;

	UPROPERTY()
	EStudioProp Prop = EStudioProp::None;

	/** Only for the players */
	UPROPERTY()
	TObjectPtr<AFourFacingFearCharacter> Player;
};

/** What a player has in their hands: a dummy or an accessory */
USTRUCT()
struct FStudioCarry
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<AFourFacingFearCharacter> Player;

	UPROPERTY()
	bool bDummy = false;

	UPROPERTY()
	EStudioProp Prop = EStudioProp::None;
};

/** A picture taken during this game, on this machine */
USTRUCT()
struct FStudioPhoto
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> Texture;

	/** One bit for each place that is wrong */
	int32 Errors = 0;

	/** Place in front of the monster that spoiled the picture, or -1 */
	int32 BombPlace = INDEX_NONE;

	int32 Round = 0;
	bool bGood = false;
};

UENUM()
enum class EStudioPhase : uint8
{
	/** Nobody is here yet */
	Closed,
	Posing,

	/** Self-timer */
	Countdown,

	/** Everybody looks at the picture */
	Developing,
	Done
};

/**
 *  Family pictures. Only the photographer sees the model, through the camera. The others take places, poses
 *  and accessories, and put dummies where players are missing. The photographer changes at each picture.
 *  Each picture brings one surprise: accessories, dummies that cheat in the dark, a monster that only the camera
 *  sees, and a self-timer with a seat kept for the monster.
 *  The pictures are real ones, taken by each machine.
 *
 *  The pivot is on the floor, in the middle of the studio. The stage is on the +X side.
 */
UCLASS()
class FOURFACINGFEAR_API AStudioPuzzle : public APuzzleBase
{
	GENERATED_BODY()

public:

	AStudioPuzzle();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static constexpr int32 NumPlaces = 5;
	static constexpr int32 NumRounds = 5;

	/** Seat of the monster on the last picture */
	static constexpr int32 MonsterSeat = 2;

	/** Goes to the next picture without taking this one */
	virtual void Skip() override;

	/** The players are on their way (server only) */
	void Open();
	bool IsOpen() const { return Phase != EStudioPhase::Closed; }

	FTransform GetArrival(int32 Index) const;
	bool Contains(const FVector& Location) const;

	/** Where the trapdoor to the captives opens: next to the photos */
	FTransform GetHatchPlace() const;

	/** True if there is a figure on a mark */
	bool IsPlaceTaken(int32 Place) const { return Places.IsValidIndex(Place) && Places[Place].Kind != EStudioKind::None; }

	/** What a player can do with a part of the studio. Starts with ! if it is only an explanation */
	FString Describe(EStudioSpot Kind, int32 Index, const AFourFacingFearCharacter* Player, bool bGrab) const;

	/** Does it (server only) */
	void Use(EStudioSpot Kind, int32 Index, AFourFacingFearCharacter* Player, bool bGrab);

	/** Studio where a player poses or takes a picture right now, or null */
	static AStudioPuzzle* GetUsedBy(const AFourFacingFearCharacter* Player);
	bool IsShooting(const AFourFacingFearCharacter* Player) const { return bShooting && Player && Photographer == Player; }
	int32 FindPlaceOf(const AFourFacingFearCharacter* Player) const;

	/** Key pressed by a player who poses or takes a picture (server only) */
	void PressKey(AFourFacingFearCharacter* Player, bool bLeave);

	/** Camera of a player who poses or takes a picture */
	void GetView(const AFourFacingFearCharacter* Player, FMinimalViewInfo& OutView) const;

	/** Dims the lamps, from 0 (off) to 1. Local to this machine */
	void SetLampMultiplier(float Multiplier) { LampMultiplier = Multiplier; }

	/** For the screen */
	EStudioPhase GetPhase() const { return Phase; }
	int32 GetRound() const { return Round; }
	const TCHAR* GetRoundName(int32 RoundIndex) const;
	int32 GetSecondsLeft() const { return SecondsLeft; }
	const AFourFacingFearCharacter* GetPhotographer() const { return Photographer; }
	UTextureRenderTarget2D* GetModelPicture() const { return ModelPicture; }
	const TArray<FStudioPhoto>& GetPhotos() const { return Photos; }

	/** Seconds since the last picture was taken */
	float GetPhotoAge() const { return PhotoAge; }

	/** Where a place is on a picture, from 0 to 1. Higher for the monster behind it */
	FVector2D GetPlaceOnPhoto(int32 Place, bool bMonster) const;

	static constexpr double PhotoRatio = 1.5;

	/** Where the photographer sees the scene on the screen, then the model next to it. In pixels */
	static void GetViewfinder(const FVector2D& ScreenSize, FBox2D& OutScene, FBox2D& OutModel);

protected:

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnRep_Model();

	UFUNCTION()
	void OnRep_SecondsLeft();

	UFUNCTION()
	void OnRep_MonsterPlace();

	/** Everything below, up to the next comment, is for the server */
	void StartRound(int32 NewRound);
	void MakeModel();
	void PickPhotographer();
	void ReleaseEveryone();
	void FreePlace(int32 Place, bool bPlayerLeaves);
	void StopShooting();
	void Shoot();
	void TakePhoto();
	void FinishPhoto();
	void CheckPlayers();
	void UpdateCheats(float DeltaSeconds);
	void UpdateMonster(float DeltaSeconds);
	void UpdateCountdown(float DeltaSeconds);
	void UpdateEnd(float DeltaSeconds);
	int32 CountDummies() const;
	int32 GetAllowedDummies() const;
	FStudioCarry* FindCarry(const AFourFacingFearCharacter* Player);
	void SetCarry(AFourFacingFearCharacter* Player, bool bDummy, EStudioProp Prop);
	void TellEveryone(const FString& Text, const FLinearColor& Color) const;

	/** The errors are bits. The places are sent with the picture: the replicated ones could be late */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPhoto(const TArray<FStudioPlace>& Shot, int32 Errors, int32 BombPlace, int32 PhotoRound);

	/** From the stage. The lights can go out for a moment, in seconds */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastSound(const FString& SoundName, float DarkDuration = 0.0f);

	/** At the bottom of the screen of the players who are here */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastHint(const FString& Text);

	/** Parts of the room, on every machine */
	void Build();
	UStaticMeshComponent* AddMesh(const FString& MeshName, const FVector& Location, double Yaw, bool bSolid);
	UPointLightComponent* AddLight(const FVector& Location, const FLinearColor& Color, float Radius);
	bool IsLocalPlayerHere() const;
	void GoDark(float Duration);
	void UpdateLights(float DeltaSeconds);
	void UpdateFigures(float DeltaSeconds);
	void UpdateCarried();
	void UpdateMonsterFigure(float DeltaSeconds);
	void UpdatePictures(float DeltaSeconds);
	void PlayPhotoSounds(float OldAge);

	/** Draws what the camera sees, or the model, which is under the floor */
	void Capture(UTextureRenderTarget2D* Target, bool bModel);
	UTextureRenderTarget2D* MakePicture();
	const FStudioCarry* FindCarry(const AFourFacingFearCharacter* Player) const;
	static int32 GetPlayerIndex(const AFourFacingFearCharacter* Player);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneCaptureComponent2D> CameraCapture;

	UPROPERTY(Replicated)
	EStudioPhase Phase = EStudioPhase::Closed;

	UPROPERTY(Replicated)
	int32 Round = 0;

	/** What the picture must look like */
	UPROPERTY(ReplicatedUsing=OnRep_Model)
	TArray<FStudioPlace> Model;

	UPROPERTY(Replicated)
	TArray<FStudioPlace> Places;

	UPROPERTY(Replicated)
	TArray<FStudioCarry> Carries;

	UPROPERTY(Replicated)
	TObjectPtr<AFourFacingFearCharacter> Photographer;

	/** The photographer looks through the camera */
	UPROPERTY(Replicated)
	bool bShooting = false;

	UPROPERTY(Replicated)
	int32 DummiesLeft = 0;

	/** Of the self-timer */
	UPROPERTY(ReplicatedUsing=OnRep_SecondsLeft)
	int32 SecondsLeft = 0;

	/** Place that the invisible monster is behind, or -1 */
	UPROPERTY(ReplicatedUsing=OnRep_MonsterPlace)
	int32 MonsterPlace = INDEX_NONE;

private:

	/** Server only */
	float PhaseTime = 0.0f;
	float CheatTime = 0.0f;
	float MonsterTime = 0.0f;
	float BreathTime = 0.0f;
	float CountdownTime = 0.0f;
	float EndTime = 0.0f;
	bool bLastPhotoGood = false;
	bool bMonsterSeated = false;

	/** Everybody is in the living room now */
	bool bLeft = false;

	/** On each machine */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Parts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> RoomLights;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USpotLightComponent>> StageLights;

	/** On the camera, and on the camera of the model */
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> FlashLight;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> ModelFlashLight;

	/** In the studio, then under the floor */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Canvases;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStudioFigure>> Figures;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStudioFigure>> ModelFigures;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStudioFigure>> PileFigures;

	/** The body of the photographer, under the cloth of the camera */
	UPROPERTY(Transient)
	TObjectPtr<UStudioFigure> PhotographerFigure;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStudioFigure>> CarriedFigures;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> CarriedProps;

	UPROPERTY(Transient)
	TObjectPtr<UStudioMonster> Monster;

	UPROPERTY(Transient)
	TObjectPtr<UStudioMonster> ModelMonster;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> ModelPicture;

	UPROPERTY(Transient)
	TArray<FStudioPhoto> Photos;

	/** Pictures on the wall */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> WallPhotos;

	/** Picture asked by the server, taken at the next frame */
	UPROPERTY(Transient)
	TArray<FStudioPlace> PendingShot;
	FStudioPhoto PendingPhoto;
	bool bPhotoPending = false;

	int32 NumPhotos = 0;
	float PhotoAge = 100.0f;
	float MonsterAge = 0.0f;
	float DarkTime = 0.0f;
	float FlashTime = 0.0f;
	float LampMultiplier = 1.0f;
	float ShownLamp = 1.0f;

	/** Time before the model is drawn. Twice, because the textures may not be sharp the first time */
	float ModelDelay = -1.0f;
	int32 NumModelDraws = 0;
};
