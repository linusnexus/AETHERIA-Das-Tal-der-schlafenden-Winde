#include "AetherBake.h"
#include "AetherConvert.h"
#include "Aether/Game.h"
#include "Engine/StaticMesh.h"
#include "Misc/ScopedSlowTask.h"

#define LOCTEXT_NAMESPACE "AetherBake"

int32 UAetherBake::MissingMeshes()
{
	int32 Missing = 0;
#if WITH_EDITOR
	for (const AetherUE::FSolid& S : AetherUE::Solids(AetherUE::SharedWorld().world)) { if (!AetherUE::FindBaked(AetherUE::MeshName(S.Id, S.Parts))) { ++Missing; } }
#endif
	return Missing;
}

TArray<FString> UAetherBake::BakeWorld()
{
	TArray<FString> Names;
#if WITH_EDITOR
	const TArray<AetherUE::FSolid> All = AetherUE::Solids(AetherUE::SharedWorld().world);
	FScopedSlowTask Task(float(All.Num()), LOCTEXT("Backen", "AETHERIA: Die Welt wird gebacken")); Task.MakeDialog(false);
	for (const AetherUE::FSolid& S : All)
	{
		Task.EnterProgressFrame(1.f, FText::FromString(S.Id)); const FString Name = AetherUE::MeshName(S.Id, S.Parts);
		if (AetherUE::FindBaked(Name) || AetherUE::BakeMesh(Name, S.Parts)) { Names.AddUnique(Name); } else { UE_LOG(LogTemp, Warning, TEXT("AETHERIA: %s liess sich nicht backen"), *Name); }
	}
#endif
	return Names;
}

#undef LOCTEXT_NAMESPACE
