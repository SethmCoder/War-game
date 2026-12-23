#include "ExpeditionGameMode.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionPlayerController.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "ExpeditionHUD.h"

AExpeditionGameMode::AExpeditionGameMode()
{
    DefaultPawnClass = AExpeditionCharacter::StaticClass();
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Block = Cube.Object;
    HUDClass = AExpeditionHUD::StaticClass();
    PlayerControllerClass = AExpeditionPlayerController::StaticClass();
}
