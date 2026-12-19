// Camera paths, not baked footage. Vectors here use the module's right,
// forward, height axes. The room is given by the same model as F6 in walk.
namespace {
struct FRoomShot {
    int Length;
    tf::V From,To,LookA,LookB;
    float LensA,LensB;
};
constexpr FRoomShot HallTour[]={
    {240,{-27,45,33},{-11,32,19},{-6,4,9},{-4,5,5},69,74},
    {180,{-5.55f,9.88f,-8.36f},{-5.36f,4.68f,-8.51f},{-5.48f,0,-8.29f},{-5.4f,0,-8.39f},82,78},
    {240,{12,-1.05f,1.64f},{3.4f,-1.12f,1.51f},{3.2f,-1.1f,1.42f},{-.56f,-.31f,1.4f},75,76},
    {120,{-.53f,-1.21f,1.44f},{-.25f,-.647f,1.25f},{-.089f,-.025f,1.207f},{-.038f,-.025f,1.205f},62,56},
    {240,{-.59f,-1.42f,1.61f},{-.46f,1.496f,1.52f},{-.37f,.27f,1.38f},{-.36f,4.18f,1.42f},83,91},
    {180,{-.175f,2.705f,1.515f},{-.127f,1.993f,1.65f},{-1.16f,1.629f,1.667f},{-1.166f,1.457f,1.733f},93,83},
    {180,{.474f,1.404f,1.57f},{.878f,1.384f,1.46f},{.89f,.19f,1.44f},{.851f,.235f,1.071f},95,89},
    {180,{.373f,.805f,1.535f},{.641f,1.166f,1.514f},{1.33f,1.704f,1.16f},{.996f,2.316f,1.709f},99,82}
};
constexpr FRoomShot StudyTour[]={
    {270,{-.31f,1.926f,1.498f},{-.023f,3.97f,1.581f},{.11f,6.36f,1.451f},{.052f,7.52f,1.48f},99,93},
    {210,{.149f,3.477f,1.769f},{.19f,4.95f,2.423f},{-1.21f,4.073f,1.751f},{-1.149f,5.884f,2.098f},73,68},
    {180,{-.05f,6.41f,1.207f},{-.687f,6.385f,1.289f},{-1.512f,5.46f,1.048f},{-1.48f,5.57f,.961f},77,68},
    {180,{.174f,6.17f,1.403f},{.012f,5.061f,1.499f},{-.11f,1.01f,1.497f},{-.02f,1.492f,1.346f},94,90},
    {210,{.233f,4.929f,1.651f},{.442f,7.079f,1.492f},{.1f,9.1f,1.661f},{-.248f,9.476f,1.565f},93,86},
    {180,{.652f,7.277f,1.462f},{.266f,7.656f,1.202f},{-1.428f,7.451f,1.226f},{-1.153f,7.376f,.802f},77,82},
    {180,{-.363f,7.553f,1.346f},{-.023f,7.371f,1.444f},{1.56f,7.489f,1.041f},{1.676f,7.402f,1.346f},79,78},
    {180,{.065f,7.318f,1.536f},{-.304f,8.421f,1.724f},{-9.f,21.92f,1.16f},{-24,38.71f,7.693f},90,76}
};
constexpr FRoomShot Evening[]={
    {240,{-8,16,3},{-32,38,13},{0,6,2},{-8,9,5},60,64},
    {300,{-24,42,24},{12,49,51},{-9,0,6},{-10,-15,10},64,71},
    {180,{.013f,6.357f,1.549f},{.162f,4.882f,1.51f},{-.34f,2.7f,1.375f},{-.018f,2.59f,1.41f},72,69},
    {210,{-.69f,-.566f,1.19f},{-.247f,-.439f,1.304f},{-.073f,.005f,1.19f},{-.06f,0,1.218f},52,47},
    {240,{3,-1.201f,1.236f},{10,-1.12f,1.461f},{-.5f,-.16f,1.326f},{-2.51f,-1.091f,1.56f},61,64}
};
constexpr FRoomShot Dispatch[]={
    {180,{-.18f,6.021f,1.31f},{.201f,5.282f,1.417f},{.022f,3.637f,1.284f},{-.081f,3.641f,1.375f},67,56},
    {240,{.45f,4.89f,1.47f},{.253f,4.59f,1.631f},{-.11f,3.67f,1.56f},{-.088f,3.677f,1.575f},51,44},
    {180,{-.228f,5.778f,1.453f},{.234f,6.31f,1.601f},{-.102f,3.65f,1.404f},{-.09f,3.65f,1.47f},60,58},
    {240,{.512f,4.64f,1.575f},{.212f,4.718f,1.429f},{-.037f,3.679f,1.588f},{.012f,3.632f,1.521f},47,56},
    {180,{-.51f,2.259f,1.422f},{-.095f,2.412f,1.612f},{0,5.413f,1.68f},{0,5.88f,1.61f},70,78}
};
struct FSuiteTrack {
    const FRoomShot* Shot=nullptr;
    int Frame=0,Index=0;
    explicit FSuiteTrack(FFieldGame& Game){
        const auto& Mode=Game.Proof;
        TConstArrayView<FRoomShot> Table;
        if(Mode==TEXT("entry"))Table=MakeArrayView(HallTour);
        else if(Mode==TEXT("study"))Table=MakeArrayView(StudyTour);
        else if(Mode==TEXT("evening"))Table=MakeArrayView(Evening);
        else Table=MakeArrayView(Dispatch);
        Frame=Game.QATime-91;
        for(auto& Row:Table){
            if(Frame<Row.Length){Shot=&Row;return;}
            ++Index;Frame-=Row.Length;
        }
    }
};
}
static void SuiteCheck(FFieldGame& G){
    FSuiteTrack Shot(G);
    const int N=G.QATime;
    if(!Shot.Shot){
        G.Expect(!G.S->metrics.badPosition&&G.SoundHealthy()&&G.Scene->Missing.IsEmpty(),TEXT("module and sound health"));
        for(auto* L:G.P.Residence->FilmKeys)if(L)L->SetVisibility(false);
        G.FilmEye=G.Hide=false;G.FilmRadio=G.FilmHead=0;G.Leave();G.QAStage=99;return;
    }
    const auto R=FResidenceScene::ModelRoom();
    if((G.Proof==TEXT("entry")&&(N==896||N==1080))||(G.Proof==TEXT("study")&&N==20))
        G.Cmd.pressed=tf::UseKey;
    if((G.Proof==TEXT("entry")&&N==931)||(G.Proof==TEXT("study")&&N==21)){
        G.Expect(G.S->world.nDoor==1,TEXT("physical door opened"));
    }
    if(G.Proof==TEXT("entry")&&N==1111)G.Expect(G.S->world.nDoor==2,TEXT("closed behind camera"));
    if(G.Proof==TEXT("dispatch")){
        auto& A=G.S->players[1];
        if(N==18){
            A.active=A.ready=A.human=true;A.team=1;A.hp=100;A.height=1.78f;
            A.kit.role=0;A.kit.main=0;A.shield=0;
        }
        float T=N-91.f;
        auto On=[&](float X,float Y){return tf::smooth(X,Y,T);};
        G.FilmRadio=On(61,109)*(1.f-On(360,401))+On(551,618)*(1.f-On(792,837));
        auto Tap=[&](float Start){return On(Start,Start+4)*(1.f-On(Start+4,Start+11));};
        G.FilmRadio-=.118f*(Tap(675)+Tap(699));
        G.FilmHead=6.f-12.f*On(115,168)+9*On(242,312)-11*On(641,700);
        A.p=R.point(-.09f,3.63f,.03f);A.vel={};A.grounded=true;
        A.yaw=G.S->input[1].yaw=.313f-.257f*On(116,263)+.36f*On(703,911);
        A.pitch=G.S->input[1].pitch=-.08f+.18f*On(188,297)-.22f*On(662,771);
    }
    auto Frame=Shot.Frame;
    if(Frame==14||Frame==Shot.Shot->Length/2||Frame==Shot.Shot->Length-8)
        G.Record(FString::Printf(TEXT("cut%02d_%04d"),Shot.Index,N),true);
}
static void SuiteCamera(FFieldGame& G,APlayerController& PC){
    FSuiteTrack Shot(G);
    if(!Shot.Shot)return;
    if(Shot.Frame==0&&PC.PlayerCameraManager)PC.PlayerCameraManager->SetGameCameraCutThisFrame();
    auto& Path=*Shot.Shot;
    float U=tf::sat(float(Shot.Frame)/Path.Length);
    float T=tf::mix(U,shore::Ease(U),.354f);
    const auto Room=FResidenceScene::ModelRoom();
    auto At=[&](tf::V A,tf::V B){auto Q=tf::mix(A,B,T);return shore::Pos(Room.point(Q.x,Q.y,Q.z));};
    G.Camera=At(Path.From,Path.To);
    const FVector Target=At(Path.LookA,Path.LookB);
    G.Facing=(Target-G.Camera).Rotation();
    const bool Radio=G.Proof==TEXT("dispatch");
    const bool Close=(G.Proof==TEXT("entry")&&(Shot.Index==3||Shot.Index==5||Shot.Index==6))
                      ||(G.Proof==TEXT("study")&&(Shot.Index==1||Shot.Index==2));
    auto& PP=G.P.Lens->PostProcessSettings;
    PP.bOverride_BloomIntensity=true;PP.BloomIntensity=Radio?.325f:.26f;
    PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=Radio?.47f:.27f;
    PP.bOverride_MotionBlurAmount=true;PP.MotionBlurAmount=Radio?.34f:.22f;
    PP.bOverride_MotionBlurMax=true;PP.MotionBlurMax=1.34f;
    PP.bOverride_MotionBlurTargetFPS=true;PP.MotionBlurTargetFPS=60;
    PP.bOverride_DepthOfFieldEnabled=true;PP.DepthOfFieldEnabled=Radio||Close;
    PP.bOverride_DepthOfFieldFstop=PP.bOverride_DepthOfFieldFocalDistance=Radio||Close;
    PP.bOverride_DepthOfFieldSensorWidth=true;PP.DepthOfFieldSensorWidth=36.f;
    PP.DepthOfFieldFstop=Radio?2.52f:3.5f;
    PP.DepthOfFieldFocalDistance=float((Target-G.Camera).Size());
    G.P.Lens->PostProcessBlendWeight=1.f;
    if(Radio){
        float Seconds=float(G.QATime)/60.f;
        G.Facing.Pitch+=.138f*FMath::Sin(Seconds*3.67f)+.032f*FMath::Sin(Seconds*9.72f);
        G.Facing.Yaw+=.109f*FMath::Cos(Seconds*5.82f);
        G.Facing.Roll=.55f*FMath::Sin(Seconds*2.47f);
        PP.bOverride_ColorSaturation=true;PP.ColorSaturation=FVector4(1.,1.,1.,.87);
        FVector Actor=shore::Pos(G.S->players[1].p);
        PP.DepthOfFieldFocalDistance=float(FVector::DotProduct(Actor+FVector(0,-8,159)-G.Camera,G.Facing.Vector()))-5.f;
        auto& Body=G.Scene->Soldiers[1];
        if(Body.Body)Body.Body->SetLightingChannels(true,true,false);
        if(Body.Pack)Body.Pack->SetLightingChannels(true,true,false);
        for(auto* Part:Body.Firearm)if(Part)Part->SetLightingChannels(true,true,false);
        // Warm light from the hall and cool light from the window.
        const FVector Offsets[]={{-94,85,198},{92,-116,185}};
        const float Scale=FMath::Exp2(G.P.SceneEV-13.06f);
        const FLinearColor Tint[]={{1.f,.23f,.044f},{.31f,.66f,1.f}};
        for(int I=0;I<2;++I){
            auto*& Key=G.P.Residence->FilmKeys[I];
            if(!Key){
                Key=G.Scene->Make<UPointLightComponent>();
                Key->SetLightingChannels(false,true,false);
                Key->SetCastShadows(false);Key->SetIntensityUnits(ELightUnits::Candelas);
                Key->SetLightColor(Tint[I]);Key->SetSourceRadius(17.f);
                Key->SetAttenuationRadius(375.f);
            }
            Key->SetWorldLocation(Actor+Offsets[I]);
            Key->SetIntensity((I?12200.f:26500.f)*Scale);
            Key->SetVisibility(true);
        }
    }
    G.P.SetActorLocationAndRotation(G.Camera,G.Facing);PC.SetControlRotation(G.Facing);G.P.Aim=G.Facing;
    G.P.Zoom=tf::mix(Path.LensA,Path.LensB,T);
    G.P.Lens->SetFieldOfView(G.P.Zoom);
}
