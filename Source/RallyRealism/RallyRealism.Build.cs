using UnrealBuildTool;

public class RallyRealism : ModuleRules
{
    public RallyRealism(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "InputCore",
            "ProceduralMeshComponent", "AudioMixer"
        });
        if (Target.Platform == UnrealTargetPlatform.Win64)
        {
            PrivateDependencyModuleNames.Add("PixelStreaming");
        }
    }
}
