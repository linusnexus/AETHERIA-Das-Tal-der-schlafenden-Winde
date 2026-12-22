#include "AetherGameMode.h"
#include "AetherController.h"
#include "AetherHud.h"

AAetherGameMode::AAetherGameMode()
{
	PlayerControllerClass = AAetherController::StaticClass(); HUDClass = AAetherHud::StaticClass(); DefaultPawnClass = nullptr; SpectatorClass = nullptr;
}
void AAetherGameMode::HandleStartingNewPlayer_Implementation(APlayerController*) {}
