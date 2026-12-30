using UnrealBuildTool;
public class CampusTools : ModuleRules
{
    public CampusTools(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","ZhijiangCampus"});
        PrivateDependencyModuleNames.AddRange(new[] {"UnrealEd","AssetRegistry","AssetTools","MeshDescription","StaticMeshDescription","MeshConversion","ImageWrapper","ImageCore","PhysicsCore","RenderCore","RHI","MaterialEditor","Landscape","Projects"});
    }
}
