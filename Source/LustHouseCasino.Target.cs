using UnrealBuildTool;

public class LustHouseCasinoTarget : TargetRules
{
    public LustHouseCasinoTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("LustHouseCasino");
    }
}
