using UnrealBuildTool;
public class TidefrontZQEditorTarget: TargetRules {
    public TidefrontZQEditorTarget(TargetInfo t):base(t) {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("ZQView");
        ExtraModuleNames.Add("PromenadeTools");
    }
}
