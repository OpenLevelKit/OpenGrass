using UnrealBuildTool;

public class OpenGrass : ModuleRules
{
    public OpenGrass(ReadOnlyTargetRules target) : base(target)
    {
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
    }
}
