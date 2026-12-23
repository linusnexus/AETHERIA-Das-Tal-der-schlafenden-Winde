#include "AetherMaterials.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"

namespace AetherUE
{
	static const TCHAR* const kFolder = TEXT("/Game/Aetheria/Materials");
	static const TCHAR* const kNames[kMaterials] = {
		TEXT("Terrain"), TEXT("Rock"), TEXT("Planks"), TEXT("Timber"), TEXT("Plaster"), TEXT("Stone"), TEXT("Shingle"), TEXT("Floor"), TEXT("Brass"), TEXT("Iron"),
		TEXT("Cloth"), TEXT("Log"), TEXT("Rope"), TEXT("Glass"), TEXT("Paper"), TEXT("Water"), TEXT("Foliage"), TEXT("Grass"), TEXT("Bark"), TEXT("Skin"),
		TEXT("Hair"), TEXT("Eye"), TEXT("Glow"), TEXT("Vfx"), TEXT("Leather"), TEXT("Cloud"), TEXT("Glaze"), TEXT("Marble"), TEXT("Crystal"), TEXT("Fur"), TEXT("Fall"), TEXT("SkyDome"), TEXT("Ink"), TEXT("Grade") };
	static_assert(int32(aether::Mat::Count) == kFall, "Materialliste passt nicht zu aether::Mat");

	const TCHAR* MaterialName(int32 Index) { return kNames[FMath::Clamp(Index, 0, kMaterials - 1)]; }

	bool MaterialsReady()
	{
		for (const TCHAR* Name : kNames) { if (!FPackageName::DoesPackageExist(FString::Printf(TEXT("%s/M_%s"), kFolder, Name))) { return false; } }
		return true;
	}

	UMaterialInterface* LoadMaterial(int32 Index)
	{
		const FString Name = MaterialName(Index), Package = FString::Printf(TEXT("%s/M_%s"), kFolder, *Name);
		if (FPackageName::DoesPackageExist(Package))
		{
			if (UMaterialInterface* Found = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("%s.M_%s"), *Package, *Name))) { return Found; }
		}
		if (UMaterialInterface* Colors = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"))) { return Colors; }
		return UMaterial::GetDefaultMaterial(MD_Surface);
	}

	void ApplyLook(const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Mids, const FLook& L)
	{
		for (UMaterialInstanceDynamic* M : Mids)
		{
			if (!M) { continue; }
			const auto Scalar = [M](const TCHAR* Name, float V) { M->SetScalarParameterValue(FName(Name), V); };
			const auto Vector = [M](const TCHAR* Name, float X, float Y, float Z, float W) { M->SetVectorParameterValue(FName(Name), FLinearColor(X, Y, Z, W)); };
			Scalar(TEXT("Time"), L.Time); Scalar(TEXT("Under"), L.Under); Scalar(TEXT("Ink"), L.Ink); Scalar(TEXT("Exposure"), L.Exposure);
			Vector(TEXT("Sky"), L.Wet, L.Night, L.Overcast, L.Wind);
			Vector(TEXT("World"), L.Heaven, L.Abyss, L.Veil, L.Open);
			Vector(TEXT("Sun"), L.Sun.x, L.Sun.y, L.Sun.z, 0);
			Vector(TEXT("Push"), L.Push.x, L.Push.y, L.Push.z, L.PushT);
			Vector(TEXT("Body"), L.Body.x, L.Body.y, L.Body.z, 0);
			Vector(TEXT("Sight"), L.Sight.x, L.Sight.y, L.Sight.z, L.SightR);
		}
	}
}
