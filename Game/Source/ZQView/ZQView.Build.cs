using UnrealBuildTool;
public class ZQView: ModuleRules {
    public ZQView(ReadOnlyTargetRules t) : base(t) {
        bUseUnity=false;
        string root = System.IO.Path.GetFullPath(System.IO.Path.Combine(ModuleDirectory, "../../../Runtime"));
        PrivateIncludePaths.AddRange(new string[]{root,root+"/net",root+"/core"});
        PublicAdditionalLibraries.Add(System.IO.Path.GetFullPath(root+"/../.work/core/Release/Shore.lib"));
        PublicSystemLibraries.AddRange(new string[]{"ws2_32.lib","bcrypt.lib","iphlpapi.lib","winmm.lib"});
        PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[]{"Core","ApplicationCore","CoreUObject","Engine","InputCore","Slate","SlateCore","RenderCore","RHI","Projects","Json","JsonUtilities","MeshDescription","StaticMeshDescription","ProceduralMeshComponent","AudioMixer","ImageWrapper"});

    }
}

