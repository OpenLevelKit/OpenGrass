using UnrealBuildTool;

public class OpenGrassEditor : ModuleRules
{
    public OpenGrassEditor(ReadOnlyTargetRules target) : base(target)
    {
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "EditorSubsystem", "OpenGrass", "MeshDescription",
            "StaticMeshDescription", "ToolsetCore", "ToolsetRegistry", "ToolsetRegistryEditor"
        });
    }
}
