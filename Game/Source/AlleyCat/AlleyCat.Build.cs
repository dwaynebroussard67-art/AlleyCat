// Copyright (c) ALLEY CAT. See ALLEY_CAT_Game_Design_Document.pdf.
using UnrealBuildTool;
using System.IO;

public class AlleyCat : ModuleRules
{
	public AlleyCat(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"UMG",
			"Slate",
			"SlateCore",
			"GameplayTags",
			"AIModule",
			"NavigationSystem"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"RenderCore"
		});

		// The engine-agnostic gameplay core. This code is compiled by BOTH
		// Unreal and the standalone verification harness in Tests/, which is
		// how the systems bible stays falsifiable outside the editor.
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Core"));

		// The core deliberately uses the STL and no Unreal types.
		bEnableExceptions = false;
		CppStandard = CppStandardVersion.Cpp17;
	}
}
