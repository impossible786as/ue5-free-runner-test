using UnrealBuildTool;
using System.Collections.Generic;

public class GameTestEditorTarget : TargetRules
{
	public GameTestEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GameTest");
	}
}
