using UnrealBuildTool;
public class Breakwater : ModuleRules {
    public Breakwater(ReadOnlyTargetRules target) : base(target) {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        if (target.bBuildEditor) PrivateDependencyModuleNames.Add("UATHelper");
        PrivateDependencyModuleNames.Add("RenderCore");
        if (target.Platform == UnrealTargetPlatform.IOS) {
            PrivateDependencyModuleNames.Add("ApplicationCore");
            PublicFrameworks.Add("UIKit");
            AdditionalPropertiesForReceipt.Add("IOSPlugin",
                System.IO.Path.Combine(ModuleDirectory, "IOS", "AppleTV_UPL.xml"));
        }
        PublicDependencyModuleNames.AddRange(new [] {
            "Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent"
        });
    }
}
