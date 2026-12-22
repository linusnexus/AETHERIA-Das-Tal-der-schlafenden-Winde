using UnrealBuildTool;

// Engine-freier Spielkern: nur C++-Standardbibliothek. Dieselben Quellen werden
// ueber Tests/CMakeLists.txt ausserhalb von Unreal gebaut und getestet.
public class AetheriaCore : ModuleRules
{
	public AetheriaCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		CppStandard = CppStandardVersion.Cpp20;
		PublicDependencyModuleNames.AddRange(new string[] { "Core" });
		PrivateDependencyModuleNames.AddRange(new string[] { "RenderCore" }); // nur fuer die Anmeldung des Shader-Ordners
	}
}
