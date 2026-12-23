// Die Buehne zeigt die Welt des Kerns: feste Geometrie, Bewuchs, Figuren, Effekte, Licht, Himmel, Klang.
// Sie steht im Weltursprung, gehoert nur der lokalen Spielerin und trifft keine Spielentscheidungen.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Aether/Session.h"
#include "AetherConvert.h"
#include "AetherStage.generated.h"

class UAetherSubsystem;
class UAetherSynth;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UPostProcessComponent;
class UPrimitiveComponent;
class USkyLightComponent;
class UStaticMeshComponent;

UCLASS(NotBlueprintable, NotPlaceable)
class AAetherStage : public AActor
{
	GENERATED_BODY()
public:
	AAetherStage();
	bool Build(UAetherSubsystem& Sub);              // baut je Bild ein Stueck; true, wenn alles steht
	bool Stands() const { return bStands; }
	void Sync(UAetherSubsystem& Sub);     // nach jedem Bild des Kerns
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	struct FMoving { UProceduralMeshComponent* Component = nullptr; TUniquePtr<AetherUE::FDynamicMesh> Mesh; uint32 Rev = 0; };
	void Queue(UAetherSubsystem& Sub);
	UStaticMesh* MeshOf(UAetherSubsystem& Sub, const FString& Id, const TArray<AetherUE::FPart>& Parts);
	UStaticMeshComponent* Solid(UAetherSubsystem& Sub, const FString& Id, const TArray<AetherUE::FPart>& Parts, bool bMoves);
	void Grow(UAetherSubsystem& Sub, const AetherUE::FSolid& Plant, bool bGrass);
	void Paint(UPrimitiveComponent& Component, const TArray<AetherUE::FPart>& Parts);
	FMoving Moving(bool bShadow);
	void Sky();
	void SyncLight(const aether::Session& G);
	void SyncFigures(const aether::Session& G);
	void SyncThings(const aether::Session& G);
	void SetLamp(UPointLightComponent& Lamp, const aether::Light& L, float Strength);
	UPointLightComponent* NewLamp();
	template <class T> T* Make(bool bMoves);

	UPROPERTY() TArray<TObjectPtr<UActorComponent>> Keep;                  // haelt alle Teile fuer die Speicherbereinigung fest
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Mids;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY() TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Post;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Dome;
	UPROPERTY() TObjectPtr<UAetherSynth> Synth;

	TArray<AetherUE::FSolid> Jobs; int32 NextJob = 0; bool bStands = false, bQueued = false;
	TMap<FString, UStaticMeshComponent*> Named; TArray<TPair<FString, UStaticMeshComponent*>> Grown; /* Bewuchs, Name der Vorlage */ TArray<UStaticMeshComponent*> Dyn; TArray<FString> DynId; TArray<UPointLightComponent*> Lamps, Flashes;
	TArray<FMoving> Players, Folk; FMoving Effects, Canal, Night, Annexes, Solids; bool bNightMesh = false; TArray<TArray<FMoving>> PartCopies;
	uint32 BuildRev = MAX_uint32, SolidKey = MAX_uint32, Epoch = MAX_uint32;
};
