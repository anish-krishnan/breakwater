using UnrealBuildTool;
public class BreakwaterTarget : TargetRules {
    public BreakwaterTarget(TargetInfo target) : base(target) {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Breakwater");
    }
}
