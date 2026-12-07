using UnrealBuildTool;

public class LustHouseCasino : ModuleRules
{
    public LustHouseCasino(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "MediaAssets" });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "InputCore", "Json", "JsonUtilities" });
    }
}
