using UnrealBuildTool;
using System.Collections.Generic;

public class RallyRealismEditorTarget : TargetRules
{
	public RallyRealismEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("RallyRealism");
	}
}
