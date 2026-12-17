using UnrealBuildTool;

public class GrassLabEditorTarget : TargetRules
{
    public GrassLabEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("GrassLab");
    }
}
