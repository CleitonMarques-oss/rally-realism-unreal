using UnrealBuildTool;
using System.Collections.Generic;

public class RallyRealismTarget : TargetRules
{
	public RallyRealismTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("RallyRealism");
	}
}
