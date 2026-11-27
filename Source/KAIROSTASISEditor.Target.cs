// Copyright KAIROSTASIS Studio. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class KAIROSTASISEditorTarget : TargetRules
{
	public KAIROSTASISEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("KAIROSTASIS");
	}
}
