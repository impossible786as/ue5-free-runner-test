using UnrealBuildTool;
using System.Collections.Generic;

public class GameTestTarget : TargetRules
{
	public GameTestTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		BuildEnvironment = TargetBuildEnvironment.Unique;
		bUsePrecompiled = false;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GameTest");
	}
}
