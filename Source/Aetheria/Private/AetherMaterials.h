// Verzeichnis der Materialien und ihrer Parameter. Die Assets erzeugt Content/Python/aether_materials.py.
#pragma once
#include "CoreMinimal.h"
#include "Aether/Mesh.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;

namespace AetherUE
{
	// 0 bis 25 entsprechen aether::Mat, danach folgen Wasserfall, Himmelskuppel und Tusche
	constexpr int32 kFall = 30, kSkyDome = 31, kInk = 32, kGrade = 33, kMaterials = 34;

	struct FLook // Zustand der Welt, den die Shader brauchen; Laengen in Metern
	{
		float Time = 0, Wet = 0, Night = 0, Overcast = 0, Wind = 1, Under = 0, Ink = 1, Exposure = 1, Heaven = 0, Abyss = 0, Veil = 0, Open = 2; // Open: wie weit Elysara aufgetaucht ist (1) und die Wassersaeule steht (2)
		aether::V3 Sun, Push, Body, Sight;
		float PushT = 9, SightR = 0;
	};

	const TCHAR* MaterialName(int32 Index);
	UMaterialInterface* LoadMaterial(int32 Index);   // Ersatzmaterial, solange die Assets fehlen
	bool MaterialsReady();
	void ApplyLook(const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Mids, const FLook& Look);
}
