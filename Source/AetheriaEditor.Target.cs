using UnrealBuildTool;

public class AetheriaEditorTarget : TargetRules
{
	public AetheriaEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "AetheriaCore", "Aetheria" });
	}
}
