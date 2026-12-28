using UnrealBuildTool;
public class StackGame : ModuleRules {
 public StackGame(ReadOnlyTargetRules Target):base(Target) { PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs; PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore"}); } }