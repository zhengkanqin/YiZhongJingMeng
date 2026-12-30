using UnrealBuildTool;

public class ZhijiangCampusTarget : TargetRules
{
    public ZhijiangCampusTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("ZhijiangCampus");
        if (Target.Platform == UnrealTargetPlatform.Win64 && Target.ProjectFile != null)
        {
            WindowsPlatform.ApplicationIcon = System.IO.Path.Combine(Target.ProjectFile.Directory.FullName, "Build", "Windows", "Application.ico");
        }
    }
}
