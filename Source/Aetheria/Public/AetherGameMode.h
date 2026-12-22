#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AetherGameMode.generated.h"

UCLASS()
class AETHERIA_API AAetherGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AAetherGameMode();
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override; // Figuren fuehrt der Kern, Unreal braucht keinen Pawn
};
