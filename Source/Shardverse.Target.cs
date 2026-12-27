using UnrealBuildTool;

public class ShardverseTarget : TargetRules
{
    public ShardverseTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("Shardverse");
    }
}
