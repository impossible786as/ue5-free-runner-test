#include "GameTestGameMode.h"
#include "GameTestCharacter.h"
#include "GameTestPlayerController.h"
#include "GameTestHUD.h"

AGameTestGameMode::AGameTestGameMode()
{
	DefaultPawnClass = AGameTestCharacter::StaticClass();
	PlayerControllerClass = AGameTestPlayerController::StaticClass();
	HUDClass = AGameTestHUD::StaticClass();
}
