using UnrealBuildTool;

// Duenne Unreal-Schicht: reicht Eingaben, Dateien und Netzpakete an AetheriaCore weiter und zeigt, was dort entsteht.
public class Aetheria : ModuleRules
{
	public Aetheria(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		CppStandard = CppStandardVersion.Cpp20;
		bUseUnity = false; // jede Datei fuer sich, wie in Tests/CMakeLists.txt geprueft
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "AudioMixer", "ProceduralMeshComponent", "AetheriaCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "RenderCore", "RHI", "MeshDescription", "StaticMeshDescription", "MeshConversion", "Sockets" });
		if (Target.bBuildEditor) { PrivateDependencyModuleNames.Add("AssetRegistry"); }
	}
}
