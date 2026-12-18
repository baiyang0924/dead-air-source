using UnrealBuildTool;
public class PromenadeTools: ModuleRules {
    public PromenadeTools(ReadOnlyTargetRules t) : base(t) {
        bUseUnity=false;
        PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","Slate","SlateCore","RenderCore","RHI","Projects","Json","JsonUtilities"});
        PrivateDependencyModuleNames.AddRange(new string[]{"UnrealEd","LevelEditor","ToolMenus","StaticMeshDescription","MeshDescription","AssetRegistry","AssetTools","ImageWrapper","ImageCore","MeshUtilitiesCommon","PhysicsCore","MaterialEditor","Landscape","ZQView","AnimationCore","SkeletalMeshDescription","SkeletalMeshUtilitiesCommon"});
    }
}

