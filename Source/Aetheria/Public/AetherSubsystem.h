// Haelt die laufende Spielsitzung (aether::Session) am Leben, auch ueber Kartenwechsel beim Beitreten hinweg.
#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "Engine/EngineBaseTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Aether/Session.h"
#include "Aether/Synth.h"
#include "AetherSubsystem.generated.h"

class AAetherController;
class UNetDriver;
class UStaticMesh;

// Klangbank und Mischer gehoeren zusammen; der Tonfaden haelt sie ueber einen gemeinsamen Zeiger
struct FAetherAudio { aether::SoundBank Bank; aether::Mixer Mix{Bank}; };

UCLASS()
class AETHERIA_API UAetherSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool Ready();                                   // Welt ist gebaut
	aether::Session& Game() { return *Session; }
	TSharedPtr<FAetherAudio, ESPMode::ThreadSafe> Audio() const { return Sound; }

	void Frame(AAetherController& Local, float Dt, const aether::InputState& In, float Width, float Height);
	void Type(TCHAR Character) { Typed.AppendChar(Character); }
	FString TakeTyped() { FString T = MoveTemp(Typed); Typed.Reset(); return T; }

	// Gemeinsames Spiel: die Steuerungen reichen Pakete hier durch
	void FromGuest(AAetherController& From, const TArray<uint8>& Bytes);
	void FromHost(const TArray<uint8>& Bytes);
	void GuestGone(int32 Peer);

	UPROPERTY() TMap<FString, TObjectPtr<UStaticMesh>> Meshes; // einmal gebaut, von jeder Buehne wiederverwendet

private:
	void Requests(AAetherController& Local);
	void OnNetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Text);
	void OnTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Text);
	void LostHost(const char* Why);

	TUniquePtr<aether::Session> Session; TSharedPtr<FAetherAudio, ESPMode::ThreadSafe> Sound; TFuture<void> Work, SoundWork; bool bReady = false, bJoined = false, bLeaving = false;
	TMap<int32, TWeakObjectPtr<AAetherController>> Guests; TWeakObjectPtr<AAetherController> LocalController; int32 NextPeer = 1; FString Typed; FDelegateHandle NetHandle, TravelHandle;
};
