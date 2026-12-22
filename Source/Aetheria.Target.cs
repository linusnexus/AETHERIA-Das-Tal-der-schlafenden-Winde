using UnrealBuildTool;

public class AetheriaTarget : TargetRules
{
	public AetheriaTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "AetheriaCore", "Aetheria" });
	}
}
