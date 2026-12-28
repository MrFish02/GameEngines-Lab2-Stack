using UnrealBuildTool;
public class StackGameTarget : TargetRules {
 public StackGameTarget(TargetInfo Target):base(Target) {
 Type=TargetType.Game; DefaultBuildSettings=BuildSettingsVersion.Latest; IncludeOrderVersion=EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("StackGame"); } }