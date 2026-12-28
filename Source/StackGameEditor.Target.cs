using UnrealBuildTool;
public class StackGameEditorTarget : TargetRules {
 public StackGameEditorTarget(TargetInfo Target):base(Target) {
 Type=TargetType.Editor; DefaultBuildSettings=BuildSettingsVersion.Latest; IncludeOrderVersion=EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("StackGame"); } }