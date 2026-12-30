using UnrealBuildTool;

public class Genisis : ModuleRules
{
    public Genisis(ReadOnlyTargetRules target) : base(target)
    {
        FPSemantics = FPSemanticsMode.Precise;
        PrivateDependencyModuleNames.AddRange(new[] { "SlateCore", "Slate", "RenderCore", "AudioMixer", "AudioMixerCore" });
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "MeshDescription", "StaticMeshDescription", "MeshConversion", "Json", "RHI" });
        RuntimeDependencies.Add("$(ProjectDir)/Config/Voice.py", StagedFileType.NonUFS);
        RuntimeDependencies.Add("$(ProjectDir)/Config/ChatGPT.cjs", StagedFileType.NonUFS);
        RuntimeDependencies.Add("$(ProjectDir)/Config/Shelters.txt", StagedFileType.NonUFS);
        PublicSystemLibraries.Add("winhttp.lib");
    }
}
