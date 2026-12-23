// Fuehrt die Zeichenbefehle aus aether::Ui auf der Canvas aus.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AetherHud.generated.h"

class UFont;

UCLASS()
class AETHERIA_API AAetherHud : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
private:
	void Loading(const FString& Text);
	void Line(const FString& Text, double X, double Y, double Size, const FLinearColor& Color, bool bBold);
	UPROPERTY() TObjectPtr<UFont> Medium;
	UPROPERTY() TObjectPtr<UFont> Bold;
	float Waited = 0;
};
