using UnrealBuildTool;

public class OpenGrassEditor : ModuleRules
{
    public OpenGrassEditor(ReadOnlyTargetRules target) : base(target)
    {
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "OpenGrass", "MeshDescription",
            "StaticMeshDescription", "ToolsetCore", "ToolsetRegistry", "ToolsetRegistryEditor"
        });
    }
}
