using UnrealBuildTool;
public class ZhijiangCampus : ModuleRules
{
    public ZhijiangCampus(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core", "CoreUObject", "Engine", "InputCore"});
        PrivateDependencyModuleNames.AddRange(new[] {"Slate","SlateCore","ApplicationCore","ImageWrapper","ImageCore","RenderCore","RHI","AudioMixer","Projects","ProceduralMeshComponent"});
    }
}
