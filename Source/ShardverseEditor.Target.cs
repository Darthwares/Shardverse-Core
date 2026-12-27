using UnrealBuildTool;

public class ShardverseEditorTarget : TargetRules
{
    public ShardverseEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("Shardverse");
    }
}
