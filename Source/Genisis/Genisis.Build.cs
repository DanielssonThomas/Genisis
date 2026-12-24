using UnrealBuildTool;

public class Genisis : ModuleRules
{
    public Genisis(ReadOnlyTargetRules target) : base(target)
    {
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "MeshDescription", "StaticMeshDescription", "MeshConversion", "Json" });
        PublicSystemLibraries.Add("winhttp.lib");
    }
}
