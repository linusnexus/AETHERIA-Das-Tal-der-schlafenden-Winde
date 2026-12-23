// Eingabe, Kamera und Netzpakete einer Spielerin. Spielregeln stehen im Kern.
#pragma once
#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "AetherController.generated.h"

class AAetherStage;
class UAetherSubsystem;
struct FAetherProbe;

UCLASS()
class AETHERIA_API AAetherCamera : public APlayerCameraManager
{
	GENERATED_BODY()
protected:
	virtual void UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime) override;
};

UCLASS()
class AETHERIA_API AAetherController : public APlayerController
{
	GENERATED_BODY()
public:
	AAetherController();
	virtual void PlayerTick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	UFUNCTION(Server, Reliable) void ServerSafe(const TArray<uint8>& Bytes);
	UFUNCTION(Server, Unreliable) void ServerFast(const TArray<uint8>& Bytes);
	UFUNCTION(Client, Reliable) void ClientSafe(const TArray<uint8>& Bytes);
	UFUNCTION(Client, Unreliable) void ClientFast(const TArray<uint8>& Bytes);

	int32 Peer = 0; // beim Gastgeber: Nummer dieses Gastes
	bool StageStands() const;
	UAetherSubsystem* Sub() const;

private:
	UPROPERTY() TObjectPtr<AAetherStage> Stage;
	TSharedPtr<FAetherProbe> Probe; TArray<FKey> Keys; bool bCursor = false, bCursorSet = false; FVector2D LastCursor = FVector2D::ZeroVector;
};
