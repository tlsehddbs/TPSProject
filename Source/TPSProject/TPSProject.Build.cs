using UnrealBuildTool;

public class TPSProject : ModuleRules
{
    public TPSProject(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "AIModule" });
        PrivateDependencyModuleNames.AddRange(new[] { "NavigationSystem", "SlateCore" });
    }
}
