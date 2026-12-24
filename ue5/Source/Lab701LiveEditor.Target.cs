using UnrealBuildTool;
public class Lab701LiveEditorTarget : TargetRules {
    public Lab701LiveEditorTarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Lab701Live");
    }
}
