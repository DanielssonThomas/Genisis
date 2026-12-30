using UnrealBuildTool;

public class GenisisEditorTarget : TargetRules
{
    public GenisisEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        ExtraModuleNames.Add("Genisis");
    }
}
