using UnrealBuildTool;

public class Shardverse : ModuleRules
{
    public Shardverse(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new [] { "Slate", "SlateCore", "InputCore", "Niagara", "AudioMixer" });
        PublicDependencyModuleNames.AddRange(new [] { "Core", "CoreUObject", "Engine", "Json" });
    }
}
