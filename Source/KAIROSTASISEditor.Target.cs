// Copyright (c) 2026 Md Shabbir Mia <shabbirmia520@gmail.com>. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class KAIROSTASISEditorTarget : TargetRules
{
	public KAIROSTASISEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("KAIROSTASIS");
	}
}
