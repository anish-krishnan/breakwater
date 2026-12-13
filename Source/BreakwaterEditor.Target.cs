using UnrealBuildTool;
public class BreakwaterEditorTarget : TargetRules {
    public BreakwaterEditorTarget(TargetInfo target) : base(target) {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Breakwater");
    }
}
