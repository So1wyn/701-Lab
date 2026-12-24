using UnrealBuildTool;
public class Lab701Live : ModuleRules {
    public Lab701Live(ReadOnlyTargetRules Target) : base(Target) {
        PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new [] {"Core","CoreUObject","Engine","InputCore","SlateCore","Slate","Json","ProceduralMeshComponent","DesktopPlatform"});
    }
}
