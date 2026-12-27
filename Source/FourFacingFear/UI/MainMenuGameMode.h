// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "MainMenuGameMode.generated.h"

/** Shows the main menu and the mouse cursor */
UCLASS()
class FOURFACINGFEAR_API AMainMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:

	virtual void BeginPlay() override;
};

/** GameMode of the main menu level: no pawn, only the menu */
UCLASS()
class FOURFACINGFEAR_API AMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:

	AMainMenuGameMode();
};
