// Copyright KAIROSTASIS Studio. All Rights Reserved.

using UnrealBuildTool;

public class KAIROSTASIS : ModuleRules
{
	public KAIROSTASIS(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		CppStandard = CppStandardVersion.Cpp20;
		bUseUnity = false;
		bWarningsAsErrors = true;
		ShadowVariableWarningLevel = WarningLevel.Error;
		UnsafeTypeCastWarningLevel = WarningLevel.Error;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"Slate",
			"SlateCore",
			"RenderCore",
			"RHI",
			"AudioMixer",
			"AudioExtensions"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Chaos",
			"ChaosSolverEngine",
			"GeometryCollectionEngine",
			"FieldSystemEngine",
			"MassEntity",
			"MassCommon",
			"MassRepresentation",
			"MassMovement",
			"MetasoundEngine",
			"NavigationSystem",
			"GameplayTags",
			"ProceduralMeshComponent",
			"EngineSettings",
			"CinematicCamera"
		});

		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.Add("UnrealEd");
		}
	}
}
