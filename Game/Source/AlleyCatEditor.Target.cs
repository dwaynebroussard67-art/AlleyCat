using UnrealBuildTool;
using System.Collections.Generic;

public class AlleyCatEditorTarget : TargetRules
{
	public AlleyCatEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.Add("AlleyCat");
	}
}
