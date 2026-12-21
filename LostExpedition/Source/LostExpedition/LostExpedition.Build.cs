using UnrealBuildTool;
public class LostExpedition : ModuleRules
{
    public LostExpedition(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "MovieScene", "MovieSceneTracks", "LevelSequence" });
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore", "ProceduralMeshComponent" });
    }
}
