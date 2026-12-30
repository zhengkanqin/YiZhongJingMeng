using UnrealBuildTool;

public class ZhijiangCampusEditorTarget : TargetRules
{
    public ZhijiangCampusEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("ZhijiangCampus");
        ExtraModuleNames.Add("CampusTools");
    }
}
