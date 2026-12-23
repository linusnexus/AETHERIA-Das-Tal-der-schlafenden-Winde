#include "AetherStage.h"
#include "AetherConvert.h"
#include "AetherMaterials.h"
#include "AetherSubsystem.h"
#include "AetherSynth.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Aether/Realm.h"

using AetherUE::Pos;

static constexpr float kSunUnits = UE_PI; // Beleuchtungsstaerke, die eine weisse Flaeche mit Strahldichte 1 leuchten laesst

AAetherStage::AAetherStage()
{
	PrimaryActorTick.bCanEverTick = false; bReplicates = false;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel")); Root->SetMobility(EComponentMobility::Static); SetRootComponent(Root);
}

template <class T> T* AAetherStage::Make(bool bMoves)
{
	T* C = NewObject<T>(this); C->SetMobility(bMoves ? EComponentMobility::Movable : EComponentMobility::Static); C->SetupAttachment(GetRootComponent()); Keep.Add(C); return C;
}

static void Quiet(UPrimitiveComponent& C, bool bShadow)
{
	C.SetCollisionEnabled(ECollisionEnabled::NoCollision); C.SetGenerateOverlapEvents(false); C.SetCanEverAffectNavigation(false); C.SetCastShadow(bShadow);
}

void AAetherStage::Paint(UPrimitiveComponent& C, const TArray<AetherUE::FPart>& P)
{
	for (int32 K = 0; K < P.Num(); ++K) { C.SetMaterial(K, Mids[P[K].Material]); }
}

UStaticMesh* AAetherStage::MeshOf(UAetherSubsystem& Sub, const FString& Id, const TArray<AetherUE::FPart>& P)
{
	if (P.Num() == 0) { return nullptr; }
	const FString Name = AetherUE::MeshName(Id, P); if (const TObjectPtr<UStaticMesh>* Known = Sub.Meshes.Find(Name)) { return Known->Get(); }
	UStaticMesh* Mesh = AetherUE::FindBaked(Name); if (!Mesh) { Mesh = AetherUE::BuildMesh(&Sub, P); } if (Mesh) { Sub.Meshes.Add(Name, Mesh); }
	return Mesh;
}

UStaticMeshComponent* AAetherStage::Solid(UAetherSubsystem& Sub, const FString& Id, const TArray<AetherUE::FPart>& P, bool bMoves)
{
	UStaticMesh* Mesh = MeshOf(Sub, Id, P); if (!Mesh) { return nullptr; }
	UStaticMeshComponent* C = Make<UStaticMeshComponent>(bMoves); C->SetStaticMesh(Mesh); Paint(*C, P);
	const int32 First = P[0].Material; Quiet(*C, First != int32(aether::Mat::Water) && First != int32(aether::Mat::Cloud) && First != AetherUE::kFall);
	C->RegisterComponent(); return C;
}

void AAetherStage::Grow(UAetherSubsystem& Sub, const AetherUE::FSolid& Plant, bool bGrass)
{
	const aether::World& W = Sub.Game().g.world; TArray<FTransform> Where; TArray<float> Tint;
	for (const aether::Inst& I : bGrass ? W.grass : W.inst) { if (int32(I.proto) == Plant.Index) { Where.Add(AetherUE::Place(I.x, I.scale)); Tint.Add(I.tint.r); Tint.Add(I.tint.g); Tint.Add(I.tint.b); } }
	UStaticMesh* Mesh = Where.Num() > 0 ? MeshOf(Sub, Plant.Id, Plant.Parts) : nullptr; if (!Mesh) { return; }
	UHierarchicalInstancedStaticMeshComponent* C = Make<UHierarchicalInstancedStaticMeshComponent>(false); C->SetStaticMesh(Mesh); Paint(*C, Plant.Parts); C->SetNumCustomDataFloats(3);
	Quiet(*C, !bGrass); if (bGrass) { C->SetCullDistances(6000, 8500); } else if (Mesh->GetBounds().SphereRadius < 250.0) { C->SetCullDistances(30000, 36000); }
	C->RegisterComponent(); C->AddInstances(Where, false, true);
	for (int32 K = 0; K < Where.Num(); ++K) { C->SetCustomData(K, TArrayView<const float>(Tint.GetData() + K * 3, 3), false); }
	C->MarkRenderStateDirty(); Grown.Add(TPair<FString, UStaticMeshComponent*>(FString(UTF8_TO_TCHAR(W.protos[size_t(Plant.Index)].id.c_str())), C));
}

AAetherStage::FMoving AAetherStage::Moving(bool bShadow)
{
	FMoving M; M.Component = Make<UProceduralMeshComponent>(true); M.Component->bUseAsyncCooking = false; Quiet(*M.Component, bShadow); M.Component->RegisterComponent(); M.Mesh = MakeUnique<AetherUE::FDynamicMesh>(); return M;
}

UPointLightComponent* AAetherStage::NewLamp()
{
	UPointLightComponent* L = Make<UPointLightComponent>(true); L->SetIntensityUnits(ELightUnits::Candelas); L->SetSourceRadius(4.f); L->SetCastShadows(false); L->SetVisibility(false); L->RegisterComponent(); return L;
}

void AAetherStage::SetLamp(UPointLightComponent& Lamp, const aether::Light& L, float Strength)
{
	// Der Kern nennt Farbe mal Staerke am Lichtkern; bei halbem Radius soll dieselbe Helligkeit ankommen wie in der Vorschau
	const FLinearColor C(L.c.r, L.c.g, L.c.b); const float Peak = FMath::Max3(C.R, C.G, C.B); if (Peak <= 0 || Strength <= .001f) { Lamp.SetVisibility(false); return; }
	Lamp.SetWorldLocation(Pos(L.p)); Lamp.SetAttenuationRadius(L.radius * 130.f); Lamp.SetLightColor(C / Peak, false); Lamp.SetIntensity(.42f * Peak * L.power * Strength * L.radius * L.radius); Lamp.SetVisibility(true);
}

void AAetherStage::Sky()
{
	Sun = Make<UDirectionalLightComponent>(true); Sun->SetCastShadows(true); Sun->SetAtmosphereSunLight(false); Sun->SetEnableLightShaftBloom(true); Sun->SetBloomScale(.08f); Sun->LightSourceAngle = .7f; Sun->RegisterComponent();
	SkyLight = Make<USkyLightComponent>(true); SkyLight->bRealTimeCapture = true; SkyLight->bLowerHemisphereIsBlack = false; SkyLight->SetIntensity(.85f); SkyLight->RegisterComponent();
	Fog = Make<UExponentialHeightFogComponent>(true); Fog->RegisterComponent(); Fog->SetFogHeightFalloff(.01f); Fog->SetWorldLocation(FVector::ZeroVector);
	Dome = Make<UStaticMeshComponent>(true); Dome->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); Dome->SetMaterial(0, Mids[AetherUE::kSkyDome]); Quiet(*Dome, false); Dome->SetWorldScale3D(FVector(5000.0)); Dome->RegisterComponent();
	Post = Make<UPostProcessComponent>(true); Post->bUnbound = true; FPostProcessSettings& S = Post->Settings;
	if (AetherUE::MaterialsReady()) { S.AddBlendable(Mids[AetherUE::kInk].Get(), 1.f); }
	S.bOverride_AutoExposureMethod = true; S.AutoExposureMethod = EAutoExposureMethod::AEM_Manual; // die Blende rechnet der Kern (Show::exposure)
	S.bOverride_AutoExposureApplyPhysicalCameraExposure = true; S.AutoExposureApplyPhysicalCameraExposure = false; S.bOverride_AutoExposureBias = true;
	S.bOverride_BloomIntensity = true; S.BloomIntensity = .55f; S.bOverride_VignetteIntensity = true; S.VignetteIntensity = .25f; S.bOverride_MotionBlurAmount = true;
	S.bOverride_ColorSaturation = true; S.ColorSaturation = FVector4(1, 1, 1, 1.12); S.bOverride_FilmSlope = true; S.FilmSlope = .82f; S.bOverride_FilmToe = true; S.FilmToe = .45f;
	Post->RegisterComponent();
}

void AAetherStage::Queue(UAetherSubsystem& Sub)
{
	bQueued = true; for (int32 K = 0; K < AetherUE::kMaterials; ++K) { Mids.Add(UMaterialInstanceDynamic::Create(AetherUE::LoadMaterial(K), this)); }
	Sky(); Effects = Moving(false); Canal = Moving(false); Night = Moving(true); Annexes = Moving(true); Solids = Moving(true);
	Synth = Make<UAetherSynth>(true); Synth->Use(Sub.Audio()); Synth->RegisterComponent(); Synth->Start();
	Jobs = AetherUE::Solids(Sub.Game().g.world);
}

bool AAetherStage::Build(UAetherSubsystem& Sub)
{
	if (bStands) { return true; } if (!bQueued) { Queue(Sub); }
	const double Until = FPlatformTime::Seconds() + .03;
	while (NextJob < Jobs.Num() && FPlatformTime::Seconds() < Until)
	{
		const AetherUE::FSolid& Job = Jobs[NextJob++];
		if (Job.Use == AetherUE::EUse::Plant) { Grow(Sub, Job, false); Grow(Sub, Job, true); continue; }
		UStaticMeshComponent* C = Solid(Sub, Job.Id, Job.Parts, Job.Use == AetherUE::EUse::Moving); if (!C) { continue; }
		if (Job.Use == AetherUE::EUse::Moving) { Dyn.SetNumZeroed(FMath::Max(Dyn.Num(), Job.Index + 1)); Dyn[Job.Index] = C; } else { Named.Add(Job.Id, C); }
	}
	if (NextJob < Jobs.Num()) { return false; }
	Jobs.Reset(); bStands = true; return true;
}

void AAetherStage::EndPlay(const EEndPlayReason::Type Reason) { if (Synth) { Synth->Stop(); } Super::EndPlay(Reason); }

void AAetherStage::SyncLight(const aether::Session& G)
{
	const aether::Game& W = G.g; const aether::V3 D = W.sunDir(); const bool bNight = W.hour < 5.4f || W.hour > 20.2f; const aether::Air A = aether::airAt(G.s.cam.out.p, D, W.hour, W.rain, W.cloud); // Farben und Dunst je Welt rechnet der Kern
	AetherUE::FLook L; L.Time = float(FMath::Fmod(double(W.time), 3600.0)); L.Wet = W.wet * (1.f - A.heaven) * (1.f - A.abyss); L.Night = A.night; L.Overcast = A.over; L.Wind = A.wind; L.Heaven = A.heaven; L.Abyss = A.abyss; L.Veil = A.veil; L.Open = W.skyOpen();
	L.Under = G.s.under; L.Sun = bNight ? D * -1.f : D; L.Push = G.s.fx.push; L.PushT = G.s.fx.pushT; L.Sight = G.s.sight; L.SightR = G.s.sightR; if (G.local < int(W.players.size())) { L.Body = W.players[size_t(G.local)].m.p; }
	AetherUE::ApplyLook(Mids, L);

	// Sonne und Mond als Farbton mal Staerke
	const FLinearColor Light(A.sun.r, A.sun.g, A.sun.b); const float Peak = FMath::Max3(Light.R, Light.G, Light.B);
	Sun->SetWorldRotation((AetherUE::Dir(D) * -1.0).Rotation()); Sun->SetLightColor(Light / FMath::Max(Peak, .001f), false); Sun->SetIntensity(Peak * kSunUnits);
	Fog->SetFogInscatteringColor(FLinearColor(A.fog.r, A.fog.g, A.fog.b)); Fog->SetFogDensity(A.fogK * 14.4f); // .0137 bei klarem Himmel im Tal
	Fog->SetWorldLocation(FVector(0, 0, G.s.cam.out.p.z * 100.f)); // Hoehennebel faellt nach oben ab: er zieht mit der Kamera durch alle drei Welten
	Dome->SetWorldLocation(Pos(G.s.cam.out.p));
	FPostProcessSettings& S = Post->Settings; S.AutoExposureBias = FMath::Log2(FMath::Clamp(G.s.exposure, .05f, 20.f)); S.MotionBlurAmount = G.o.reduced ? 0.f : G.o.motionBlur;

	// Lampen des Ortes und kurze Lichter der Kraefte
	const std::vector<aether::Light>& All = W.world.lights; const bool bOn = L.Night > .25f;
	for (int32 K = 0; K < int32(All.size()) || K < Lamps.Num(); ++K)
	{
		if (K >= int32(All.size())) { Lamps[K]->SetVisibility(false); continue; } if (!Lamps.IsValidIndex(K)) { Lamps.Add(NewLamp()); }
		const aether::Light& Q = All[size_t(K)]; SetLamp(*Lamps[K], Q, aether::groveLamp(Q.p, W.skyOpen()) * (Q.indoor ? FMath::Max(.42f, L.Night) : Q.nightOnly ? (bOn ? FMath::Max(.42f, L.Night) : 0.f) : 1.f));
	}
	for (int32 K = 0; K < 8; ++K)
	{
		if (!Flashes.IsValidIndex(K)) { Flashes.Add(NewLamp()); }
		if (K < int32(G.s.lights.size())) { SetLamp(*Flashes[K], G.s.lights[size_t(K)], 1.f); } else { Flashes[K]->SetVisibility(false); }
	}
}

void AAetherStage::SyncFigures(const aether::Session& G)
{
	const aether::V3 Eye = G.s.cam.out.p; aether::Geo Body;
	const auto Show = [&](TArray<FMoving>& Pool, int32 Index, const aether::Figure& F, bool bVisible)
	{
		while (!Pool.IsValidIndex(Index)) { Pool.Add(Moving(true)); }
		FMoving& M = Pool[Index]; const float Far = aether::dist(F.origin, Eye); bVisible &= Far < 90.f; M.Component->SetVisibility(bVisible); if (!bVisible) { return; }
		for (aether::Mesh& Q : Body.m) { Q.clear(); } F.build(Body, Far > 28.f ? 1 : 0); M.Component->SetWorldLocation(Pos(F.origin)); M.Mesh->Upload(*M.Component, Body, Mids);
	};
	for (int32 K = 0; K < FMath::Max(int32(G.s.pl.size()), Players.Num()); ++K)
	{
		if (K >= int32(G.s.pl.size()) || K >= int32(G.g.players.size())) { Players[K].Component->SetVisibility(false); continue; }
		Show(Players, K, G.s.pl[size_t(K)], G.g.players[size_t(K)].used && !(K == G.local && (G.s.cam.hideLocal || G.title)));
	}
	for (int32 K = 0; K < int32(G.s.np.size()); ++K) { Show(Folk, K, G.s.np[size_t(K)], K < int32(G.s.npVisible.size()) && G.s.npVisible[size_t(K)] != 0); }
}

void AAetherStage::SyncThings(const aether::Session& G)
{
	const aether::Show& S = G.s;
	const auto Reveal = [&](const TPair<FString, UStaticMeshComponent*>& Q) { const bool bSee = S.geoVisible(G.g, AetherUE::Utf8(Q.Key)); if (Q.Value->IsVisible() != bSee) { Q.Value->SetVisibility(bSee); } }; // was in einer anderen Welt liegt, kostet nichts
	for (const TPair<FString, UStaticMeshComponent*>& Q : Named) { Reveal(Q); } for (const TPair<FString, UStaticMeshComponent*>& Q : Grown) { Reveal(Q); }
	for (int32 K = 0; K < Dyn.Num(); ++K)
	{
		if (!Dyn[K] || K >= int32(S.dynX.size())) { continue; } const bool bSee = S.dynOn[size_t(K)] != 0; if (Dyn[K]->IsVisible() != bSee) { Dyn[K]->SetVisibility(bSee); }
		if (bSee) { Dyn[K]->SetWorldLocationAndRotation(Pos(S.dynX[size_t(K)].p), AetherUE::Rot(S.dynX[size_t(K)].q)); }
	}
	while (PartCopies.Num() < int32(S.parts.size())) { PartCopies.AddDefaulted(); }
	for (int32 K = 0; K < PartCopies.Num(); ++K)
	{
		TArray<FMoving>& Copies = PartCopies[K]; const bool bHas = K < int32(S.parts.size()); const int32 Count = bHas ? int32(S.parts[size_t(K)].at.size()) : 0; while (Copies.Num() < Count) { Copies.Add(Moving(true)); Copies.Last().Rev = MAX_uint32; }
		for (int32 J = 0; J < Copies.Num(); ++J)
		{
			FMoving& M = Copies[J]; M.Component->SetVisibility(J < Count); if (J >= Count) { continue; } const aether::Part& P = S.parts[size_t(K)];
			if (M.Rev != P.rev) { M.Rev = P.rev; M.Mesh->Upload(*M.Component, P.geo, Mids); } M.Component->SetWorldTransform(AetherUE::Place(P.at[size_t(J)]));
		}
	}
	Canal.Mesh->Upload(*Canal.Component, S.canal, Mids);
	if (const bool bAny = S.night.triangles() > 0; bAny || bNightMesh) { bNightMesh = bAny; Night.Mesh->Upload(*Night.Component, S.night, Mids); } // Nachtwesen und Beute; am Tag nichts zu tun
	if (BuildRev != G.g.buildRev) { BuildRev = G.g.buildRev; Annexes.Mesh->Upload(*Annexes.Component, G.g.buildGeo, Mids); }
	if (const uint32 Key = S.fx.solidKey(G.g); Key != SolidKey) { SolidKey = Key; aether::Geo Q; S.fx.solids(G.g, Q); Solids.Mesh->Upload(*Solids.Component, Q, Mids); }
	aether::Geo Fx; S.fx.build(G.g, S.pl, S.cam.out, Fx); Effects.Component->SetWorldLocation(Pos(S.fx.origin)); Effects.Mesh->Upload(*Effects.Component, Fx, Mids);
}

void AAetherStage::Sync(UAetherSubsystem& Sub)
{
	const aether::Session& G = Sub.Game();
	if (Epoch != G.epoch) // anderer Spielstand: alles, was sich Fassungen merkt, neu lesen
	{
		Epoch = G.epoch; BuildRev = SolidKey = MAX_uint32; for (TArray<FMoving>& Copies : PartCopies) { for (FMoving& M : Copies) { M.Rev = MAX_uint32; } }
	}
	const std::vector<aether::Dyn>& Things = G.g.world.dyn; // Anbauten bringen eigene Tueren mit und koennen wieder verschwinden
	for (int32 K = 0; K < FMath::Max(Dyn.Num(), int32(Things.size())); ++K)
	{
		const FString Id = K < int32(Things.size()) ? AetherUE::Str(Things[size_t(K)].id) : FString(); if (!DynId.IsValidIndex(K)) { DynId.Add(K < Dyn.Num() ? Id : FString()); } if (!Dyn.IsValidIndex(K)) { Dyn.Add(nullptr); }
		if (DynId[K] == Id) { continue; } DynId[K] = Id; if (Dyn[K]) { Keep.Remove(Dyn[K]); Dyn[K]->DestroyComponent(); Dyn[K] = nullptr; }
		if (!Id.IsEmpty()) { Dyn[K] = Solid(Sub, TEXT("teil_") + Id, AetherUE::Parts(Things[size_t(K)].geo), true); }
	}
	SyncThings(G); SyncFigures(G); SyncLight(G);
	Sub.Audio()->Mix.frame(aether::earOf(G.s, G.o), G.s.cues, G.s.loops);
}
