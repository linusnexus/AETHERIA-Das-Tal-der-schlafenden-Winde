// Umwandlung vom Spielkern (Meter, float) nach Unreal (Zentimeter). Beide sind linkshaendig mit +X vorn, +Y rechts, +Z oben.
#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Aether/World.h"

class UStaticMesh;
namespace aether { struct Game; }
class UMaterialInstanceDynamic;

namespace AetherUE
{
	inline FVector Pos(const aether::V3& P) { return FVector(double(P.x) * 100.0, double(P.y) * 100.0, double(P.z) * 100.0); }
	inline FVector Dir(const aether::V3& D) { return FVector(D.x, D.y, D.z); }
	inline FQuat Rot(const aether::Quat& Q) { return FQuat(Q.x, Q.y, Q.z, Q.w).GetNormalized(); }
	inline FTransform Place(const aether::Xf& X, float Scale = 1.f) { return FTransform(Rot(X.q), Pos(X.p), FVector(Scale)); }
	inline FString Str(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
	std::string Utf8(const FString& S);
	FColor Pack(const aether::Col& C); // Eckpunktfarbe: Wurzel * 0,8 in 8 Bit, Gegenstueck zu AeUeColor im Shader

	struct FPart { int32 Material = 0; const aether::Mesh* Mesh = nullptr; };
	TArray<FPart> Parts(const aether::Geo& G);

	// Alles, was als StaticMesh gezeigt wird; dieselbe Liste baut die Buehne auf und backt der Editor
	enum class EUse : uint8 { Fixed, Plant, Moving };
	struct FSolid { FString Id; TArray<FPart> Parts; EUse Use = EUse::Fixed; int32 Index = 0; };
	TArray<FSolid> Solids(const aether::World& W);

	// Unbewegte Geometrie. Name mit Pruefzahl, damit vorgebackene Assets nur zu genau dieser Geometrie passen.
	FString MeshName(const FString& Id, const TArray<FPart>& P);
	UStaticMesh* BuildMesh(UObject* Outer, const TArray<FPart>& P); // schneller Weg, auch im fertigen Spiel
	UStaticMesh* FindBaked(const FString& Name);
	extern const TCHAR* const kBakedFolder;
#if WITH_EDITOR
	const aether::Game& SharedWorld(); // einmal je Editorlauf gebaut; Backen und jeder Spielstart im Editor benutzen dieselbe
	UStaticMesh* BakeMesh(const FString& Name, const TArray<FPart>& P); // als Asset, mit Distanzfeld fuer Lumen
#endif

	// Bewegte Geometrie: schreibt ein Geo in eine ProceduralMeshComponent; gleicher Aufbau wird nur aktualisiert.
	class FDynamicMesh
	{
	public:
		void Upload(UProceduralMeshComponent& C, const aether::Geo& G, const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Mids);
		void Clear(UProceduralMeshComponent& C);
	private:
		TArray<uint64> Keys; // je Abschnitt: Material und Dreiecksliste
		TArray<FVector> P, N; TArray<FVector2D> Uv0, Uv1, None; TArray<FColor> Col; TArray<int32> Tri; TArray<FProcMeshTangent> Tan;
	};
}
