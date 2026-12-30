using UnrealBuildTool;

public class GenisisTarget : TargetRules
{
    public GenisisTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        ExtraModuleNames.Add("Genisis");
    }
}
