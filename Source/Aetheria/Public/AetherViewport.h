#pragma once
#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"
#include "AetherViewport.generated.h"

// Faengt geschriebene Zeichen ab (Name und Adresse im Menue), unabhaengig von der Tastaturbelegung.
UCLASS()
class AETHERIA_API UAetherViewport : public UGameViewportClient
{
	GENERATED_BODY()
public:
	virtual bool InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character) override;
};
