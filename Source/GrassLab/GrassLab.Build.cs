using UnrealBuildTool;

public class GrassLab : ModuleRules
{
    public GrassLab(ReadOnlyTargetRules target) : base(target)
    {
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "SlateCore", "ProceduralMeshComponent", "OpenGrass" });
    }
}
