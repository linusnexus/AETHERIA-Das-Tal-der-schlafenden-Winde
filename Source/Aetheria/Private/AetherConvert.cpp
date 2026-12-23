#include "AetherConvert.h"
#include "AetherMaterials.h"
#include "Aether/Game.h"
#include "Engine/StaticMesh.h"
#include "KismetProceduralMeshLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "MeshDescriptionBuilder.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"
#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#endif

namespace AetherUE
{
	const TCHAR* const kBakedFolder = TEXT("/Game/Aetheria/World");

	std::string Utf8(const FString& S) { const FTCHARToUTF8 C(*S); return std::string(C.Get(), size_t(C.Length())); }

	FColor Pack(const aether::Col& C)
	{
		const auto Root = [](float V) { return uint8(FMath::Clamp(FMath::RoundToInt32(FMath::Sqrt(FMath::Max(V, 0.f)) * .8f * 255.f), 0, 255)); };
		return FColor(Root(C.r), Root(C.g), Root(C.b), uint8(FMath::Clamp(FMath::RoundToInt32(C.a * 255.f), 0, 255)));
	}

	TArray<FPart> Parts(const aether::Geo& G)
	{
		TArray<FPart> Out;
		for (int32 K = 0; K < int32(aether::Mat::Count); ++K) { const aether::Mesh& M = G.m[K]; if (!M.empty()) { Out.Add({K, &M}); } }
		return Out;
	}

	TArray<FSolid> Solids(const aether::World& W)
	{
		TArray<FSolid> Out; const auto Add = [&Out](const FString& Id, TArray<FPart> P, EUse Use, int32 Index) { if (P.Num() > 0) { Out.Add({Id, MoveTemp(P), Use, Index}); } };
		const auto Sheet = [&Add](const TCHAR* Id, int32 Material, const aether::Mesh& M) { TArray<FPart> P; if (!M.empty()) { P.Add({Material, &M}); } Add(Id, MoveTemp(P), EUse::Fixed, 0); };
		for (const aether::Geo& G : W.chunks) { Add(Str(G.id), Parts(G), EUse::Fixed, 0); }
		for (const aether::Geo& G : W.geos) { Add(Str(G.id), Parts(G), EUse::Fixed, 0); }
		Sheet(TEXT("wasser"), int32(aether::Mat::Water), W.water); Sheet(TEXT("fall"), kFall, W.fall); Sheet(TEXT("wolkenmeer"), int32(aether::Mat::Cloud), W.cloudSea);
		for (const aether::Sheet& Q : W.sheets) { TArray<FPart> P; if (!Q.m.empty()) { P.Add({Q.fall ? kFall : int32(aether::Mat::Water), &Q.m}); } Add(Str(Q.id), MoveTemp(P), EUse::Fixed, 0); }
		for (int32 K = 0; K < int32(W.dyn.size()); ++K) { const aether::Dyn& D = W.dyn[size_t(K)]; Add(TEXT("teil_") + Str(D.id), Parts(D.geo), EUse::Moving, K); }
		for (int32 K = 0; K < int32(W.protos.size()); ++K) { Add(FString::Printf(TEXT("vorlage_%d"), K), Parts(W.protos[size_t(K)]), EUse::Plant, K); }
		return Out;
	}

	FString MeshName(const FString& Id, const TArray<FPart>& P)
	{
		uint32 Key = 2166136261u;
		const auto Mix = [&Key](uint32 V) { Key = (Key ^ V) * 16777619u; };
		for (const FPart& Q : P)
		{
			double Sum = 0; for (const aether::Vertex& V : Q.Mesh->v) { Sum += double(V.p.x) + double(V.p.y) * 3.0 + double(V.p.z) * 7.0 + double(V.c.r + V.c.g + V.c.b + V.c.a); }
			Mix(uint32(Q.Material)); Mix(uint32(Q.Mesh->v.size())); Mix(uint32(Q.Mesh->i.size())); Mix(uint32(int64(FMath::RoundToDouble(Sum * .1))));
		}
		FString Clean = Id; for (TCHAR& C : Clean) { if (!FChar::IsAlnum(C)) { C = TEXT('_'); } }
		return FString::Printf(TEXT("SM_%s_%08X"), *Clean, Key);
	}

	// Unreal zeigt Dreiecke andersherum als der Kern. Statt darauf zu vertrauen, wird am eigenen Wuerfel der Engine nachgemessen.
	static bool FlipWinding()
	{
		static const bool bFlip = []
		{
			TArray<FVector> V, N; TArray<int32> T; TArray<FVector2D> Uv; TArray<FProcMeshTangent> Tan;
			UKismetProceduralMeshLibrary::GenerateBoxMesh(FVector(50.0), V, T, N, Uv, Tan);
			if (T.Num() < 3 || N.Num() != V.Num()) { return true; }
			return FVector::DotProduct(FVector::CrossProduct(V[T[1]] - V[T[0]], V[T[2]] - V[T[0]]), N[T[0]]) < 0.0;
		}();
		return bFlip;
	}

	static FVector AnyTangent(const FVector& N) { return FVector::CrossProduct(FMath::Abs(N.Z) < .9 ? FVector(0, 0, 1) : FVector(1, 0, 0), N).GetSafeNormal(); }

	static void Fill(FMeshDescription& Out, const TArray<FPart>& P)
	{
		FStaticMeshAttributes(Out).Register();
		FMeshDescriptionBuilder B; B.SetMeshDescription(&Out); B.SetNumUVLayers(1);
		const bool bFlip = FlipWinding(); TArray<FVertexInstanceID> Id;
		for (const FPart& Q : P)
		{
			const FPolygonGroupID Group = B.AppendPolygonGroup(FName(MaterialName(Q.Material))); Id.Reset(int32(Q.Mesh->v.size()));
			for (const aether::Vertex& V : Q.Mesh->v)
			{
				const FVertexInstanceID I = B.AppendInstance(B.AppendVertex(Pos(V.p))); const FVector N = Dir(V.n).GetSafeNormal(UE_SMALL_NUMBER, FVector(0, 0, 1));
				B.SetInstanceTangentSpace(I, N, AnyTangent(N), 1.f); B.SetInstanceUV(I, FVector2D(V.u, V.v), 0);
				B.SetInstanceColor(I, FVector4f(FLinearColor(Pack(V.c)))); // der Aufbau rechnet linear nach sRGB zurueck; so kommt genau Pack an
				Id.Add(I);
			}
			for (size_t K = 0; K + 2 < Q.Mesh->i.size(); K += 3)
			{
				const FVertexInstanceID A0 = Id[int32(Q.Mesh->i[K])], A1 = Id[int32(Q.Mesh->i[K + 1])], A2 = Id[int32(Q.Mesh->i[K + 2])];
				if (A0 == A1 || A1 == A2 || A0 == A2) { continue; }
				B.AppendTriangle(A0, bFlip ? A2 : A1, bFlip ? A1 : A2, Group);
			}
		}
	}

	static void AddSlots(UStaticMesh& M, const TArray<FPart>& P)
	{
		for (const FPart& Q : P) { const FName Slot(MaterialName(Q.Material)); M.GetStaticMaterials().Add(FStaticMaterial(LoadMaterial(Q.Material), Slot, Slot)); }
	}

	UStaticMesh* BuildMesh(UObject* Outer, const TArray<FPart>& P)
	{
		if (P.Num() == 0) { return nullptr; }
		UStaticMesh* M = NewObject<UStaticMesh>(Outer); AddSlots(*M, P);
		FMeshDescription D; Fill(D, P);
		UStaticMesh::FBuildMeshDescriptionsParams Q; Q.bFastBuild = true; Q.bCommitMeshDescription = false; Q.bMarkPackageDirty = false; Q.bBuildSimpleCollision = false;
		Q.PerLODOverrides.AddDefaulted_GetRef().bUseFullPrecisionUVs = true;
		TArray<const FMeshDescription*> All; All.Add(&D);
		return M->BuildFromMeshDescriptions(All, Q) ? M : nullptr;
	}

	UStaticMesh* FindBaked(const FString& Name)
	{
		const FString Package = FString(kBakedFolder) / Name;
		return FPackageName::DoesPackageExist(Package) ? LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
	}

#if WITH_EDITOR
	const aether::Game& SharedWorld()
	{
		static const TUniquePtr<aether::Game> World = [] { TUniquePtr<aether::Game> G = MakeUnique<aether::Game>(); G->init(true); return G; }();
		return *World;
	}

	UStaticMesh* BakeMesh(const FString& Name, const TArray<FPart>& P)
	{
		UPackage* Package = CreatePackage(*(FString(kBakedFolder) / Name)); if (!Package) { return nullptr; }
		UStaticMesh* M = NewObject<UStaticMesh>(Package, FName(*Name), RF_Public | RF_Standalone); AddSlots(*M, P);
		FStaticMeshSourceModel& Model = M->AddSourceModel(); FMeshBuildSettings& S = Model.BuildSettings;
		S.bRecomputeNormals = false; S.bRecomputeTangents = false; S.bGenerateLightmapUVs = false; S.bUseFullPrecisionUVs = true; S.bRemoveDegenerates = true;
		FMeshDescription* D = M->CreateMeshDescription(0); if (!D) { return nullptr; }
		Fill(*D, P); M->CommitMeshDescription(0); M->Build(true);
		FAssetRegistryModule::AssetCreated(M); M->MarkPackageDirty(); return M;
	}
#endif

	void FDynamicMesh::Clear(UProceduralMeshComponent& C) { if (Keys.Num() > 0) { C.ClearAllMeshSections(); Keys.Reset(); } }

	void FDynamicMesh::Upload(UProceduralMeshComponent& C, const aether::Geo& G, const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Mids)
	{
		const TArray<FPart> Now = Parts(G); const bool bFlip = FlipWinding(); TArray<uint64> Next;
		for (const FPart& Q : Now)
		{
			uint64 H = 1469598103934665603ull; const auto Mix = [&H](uint64 V) { H = (H ^ V) * 1099511628211ull; };
			Mix(uint64(Q.Material)); Mix(Q.Mesh->v.size()); for (const uint32_t I : Q.Mesh->i) { Mix(I); } Next.Add(H);
		}
		const bool bSame = Next == Keys;
		if (!bSame && Keys.Num() > 0) { C.ClearAllMeshSections(); }
		for (int32 K = 0; K < Now.Num(); ++K)
		{
			const aether::Mesh& M = *Now[K].Mesh; const int32 Count = int32(M.v.size());
			// Augen, Fell und Effekte packen eine Feldnummer in die Texturkoordinate; getrennt gespeichert bleibt sie genau
			const bool bPacked = Now[K].Material == int32(aether::Mat::Eye) || Now[K].Material == int32(aether::Mat::Fur) || Now[K].Material == int32(aether::Mat::Vfx);
			P.SetNumUninitialized(Count); N.SetNumUninitialized(Count); Uv0.SetNumUninitialized(Count); Uv1.SetNumUninitialized(bPacked ? Count : 0); Col.SetNumUninitialized(Count);
			for (int32 I = 0; I < Count; ++I)
			{
				const aether::Vertex& V = M.v[size_t(I)]; P[I] = Pos(V.p); N[I] = Dir(V.n); Col[I] = Pack(V.c);
				if (bPacked) { const float U4 = FMath::FloorToFloat((V.u + 2.f) * .25f), V4 = FMath::FloorToFloat((V.v + 2.f) * .25f); Uv0[I] = FVector2D(V.u - U4 * 4.f, V.v - V4 * 4.f); Uv1[I] = FVector2D(U4, V4); }
				else { Uv0[I] = FVector2D(V.u, V.v); }
			}
			if (bSame) { C.UpdateMeshSection(K, P, N, Uv0, Uv1, None, None, Col, Tan); continue; }
			Tri.SetNumUninitialized(int32(M.i.size())); for (int32 I = 0; I + 2 < Tri.Num(); I += 3) { Tri[I] = int32(M.i[size_t(I)]); Tri[I + 1] = int32(M.i[size_t(I + (bFlip ? 2 : 1))]); Tri[I + 2] = int32(M.i[size_t(I + (bFlip ? 1 : 2))]); }
			C.CreateMeshSection(K, P, Tri, N, Uv0, Uv1, None, None, Col, Tan, false);
			C.SetMaterial(K, Mids.IsValidIndex(Now[K].Material) ? Mids[Now[K].Material].Get() : nullptr);
		}
		Keys = MoveTemp(Next);
	}
}
