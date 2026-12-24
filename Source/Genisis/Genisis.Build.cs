using UnrealBuildTool;

public class Genisis : ModuleRules
{
    public Genisis(ReadOnlyTargetRules target) : base(target)
    {
        FPSemantics = FPSemanticsMode.Precise;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "MeshDescription", "StaticMeshDescription", "MeshConversion", "Json", "RHI" });
        RuntimeDependencies.Add("$(ProjectDir)/Config/Shelters.txt", StagedFileType.NonUFS);
        PublicSystemLibraries.Add("winhttp.lib");
    }
}
