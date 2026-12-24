using UnrealBuildTool;
public class Lab701LiveTarget : TargetRules {
    public Lab701LiveTarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Lab701Live");
    }
}
