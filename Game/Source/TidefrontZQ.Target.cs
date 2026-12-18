using UnrealBuildTool;
public class TidefrontZQTarget: TargetRules {
    public TidefrontZQTarget(TargetInfo t):base(t) {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("ZQView");
        
    }
}
