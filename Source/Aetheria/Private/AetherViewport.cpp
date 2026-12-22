#include "AetherViewport.h"
#include "AetherSubsystem.h"
#include "Engine/GameInstance.h"

bool UAetherViewport::InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character)
{
	const bool bConsole = Super::InputChar(InViewport, ControllerId, Character);
	if (!bConsole && Character >= 32 && Character != 127) { if (const UGameInstance* G = GetGameInstance()) { if (UAetherSubsystem* S = G->GetSubsystem<UAetherSubsystem>()) { S->Type(Character); } } }
	return bConsole;
}
