#include "FieldCanvas.h"
namespace tideui {
using Pg=shore::Page;
void View::Prompt(){
    const bool Connect=G.Page==Pg::Connecting;
    const bool Exit=G.Page==Pg::Quit;
    Fill(With(Deep,.69f));
    Rect(424,289,752,310,With(Panel,.98f));
    Rect(424,289,752,3,Connect?Sky:Flame);
    if(Connect){
        Ring({800,349},21,2,Rule);
        Arc({800,349},21,G.Clock*4,G.Clock*4+3.1,2.5,Sky);
        Text(800,407,G.Remote&&G.Remote->connected?TEXT("正在同步场景"):TEXT("正在连接房间"),31,White,Strong,true);
        FString Progress=G.RoomAddr;
        if(G.Remote&&G.Remote->expected)Progress+=FString::Printf(TEXT("   /   %d%%"),FMath::Min(100,int(100.*G.Remote->applied/G.Remote->expected)));
        Text(800,459,Progress,19,Ash,Regular,true);
        Btn(shore::Back,662,507,276,53,TEXT("取消"));
    }else{
        Text(480,366,Exit?TEXT("退出失频地带？"):G.Host?TEXT("关闭房间？"):TEXT("离开对局？"),36,White,Strong);
        Text(480,430,Exit?TEXT("本地设置和配装将自动保存。"):G.Host?TEXT("房间关闭后，所有局域网队员都会退出该局。"):TEXT("返回主菜单后，本场进度将不再保留。"),20,Paper);
        Btn(shore::Back,480,494,305,60,TEXT("取消"));
        Btn(Exit?shore::ExitNow:shore::GoHome,803,494,314,60,Exit?TEXT("确认退出"):TEXT("返回主菜单"),false,true,21);
    }
}
void View::Menu(){
    Fill(With(Deep,.31f));Bar(X0,Y0,820-X0,Y1-Y0,With(Deep,.97f),With(Deep,.06f));
    Brand(99,90,1.2,Signal);
    Text(99,187,G.Local()?TEXT("已暂停"):TEXT("局域网对局"),46,White,Strong);
    Text(100,245,FString::Printf(TEXT("%s    /    %s    /    %s    /    %s"),tf::modeText(S.rules.mode),tf::mapText(S.rules.map,S.rules.mode),*ForecastTitle(S.rules.weather,P.Light),*Minutes(S.rules.duration()-S.time)),20,Ash);
    Btn(shore::Resume,100,315,406,65,G.LastGame==Pg::Outfit?TEXT("回到部署"):TEXT("继续对局"),false,true,23);
    Btn(shore::Options,100,397,197,60,TEXT("设置"));
    Btn(shore::Guide,309,397,197,60,TEXT("操作说明"));
    if(!G.Remote)Btn(shore::Mods,100,471,406,60,G.Host?TEXT("房主选项    F1"):TEXT("自由选项    F1"));
    Btn(shore::Abandon,100,G.Remote?471:545,406,60,G.Host?TEXT("关闭房间"):TEXT("离开对局"));
    if(!G.Local()){
        Text(100,665,TEXT("联机对局仍在进行"),17,Flame);
        Text(100,709,G.RoomAddr,19,Paper,Strong);
        Btn(shore::UseName,366,687,140,45,TEXT("复制地址"),false,false,16);
        if(G.Host&&G.Addresses.Num()>1)Btn(shore::NextAddress,100,745,406,42,
            FString::Printf(TEXT("切换房主地址     %d / %d"),G.AddressIndex+1,G.Addresses.Num()),false,false,16);
    }
    Keycap(100,824,50,TEXT("ESC"));Text(167,824,TEXT("返回"),17,Paper);
}
void View::Settings(){
    Top(TEXT("设置"),TEXT("退出设置时自动保存到本机。"));
    auto Label=[&](int Y,const FString& Caption){Text(75,Y,Caption,20,Paper,Strong);};
    Label(213,TEXT("玩家代号"));Label(329,TEXT("渲染精度"));Label(402,TEXT("水平视野"));Label(475,TEXT("鼠标灵敏度"));
    Label(549,TEXT("总音量"));Label(640,TEXT("体验偏好"));
    bool Edit=G.Editing==1;
    Hit(shore::Nick,285,181,491,60);
    Rect(285,181,491,60,With(Deep,.76f));
    Box(285,181,491,60,Edit?Sky:Rule);
    FString Current=G.Nickname;
    if(Edit&&FMath::Fmod(G.Clock,1.f)<.5f)Current+=TEXT("|");
    Text(306,211,Current,21,Edit?Sky:White);
    Btn(shore::UsePaste,788,181,165,60,TEXT("粘贴代号"),false,false,18);
    Text(285,268,TEXT("最多 12 个字。可输入英文和数字，中文可粘贴。按 Delete 清空。"),16,Ash);
    const TCHAR* Quality[]={TEXT("流畅   65%"),TEXT("均衡   82%"),TEXT("清晰   100%")};
    for(int I=0;I<3;++I)Btn(shore::Quality+I,285+I*225,305,217,49,Quality[I],P.Quality==I,false,18);
    for(int I=0;I<8;++I)Btn(shore::FOV+I,285+I*84,378,78,49,Number(75+5*I),G.Fov==75+5*I,false,18);
    for(int I=1;I<10;++I)Btn(shore::Mouse+I,285+(I-1)*74.66,451,69,49,Number(I),P.LookSetting==I,false,18);
    for(int I=0;I<11;++I)Btn(shore::Volume+I,285+I*61,525,55,49,Number(I),P.Volume==I,false,18);
    Btn(shore::Sway,285,613,217,55,P.AllowSway?TEXT("镜头晃动   开"):TEXT("镜头晃动   关"),P.AllowSway,false,18);
    Btn(shore::Audio,510,613,217,55,P.Ambience?TEXT("环境音   开"):TEXT("环境音   关"),P.Ambience,false,18);
    Btn(shore::Invert,735,613,217,55,P.InvertLook?TEXT("垂直反转   开"):TEXT("垂直反转   关"),P.InvertLook,false,18);
    Rect(1015,183,1,490,Rule);
    Text(1081,217,TEXT("画面"),25,White,Strong);
    Text(1081,274,TEXT("高分辨率显示器建议先使用「均衡」。"),18,Ash);
    Text(1081,310,TEXT("帧率偏低时可选「流畅」或减少人数。"),18,Ash);
    Btn(shore::Fullscreen,1081,371,417,56,TEXT("切换全屏    F11"));
    Btn(shore::Controls,1081,440,417,50,TEXT("操作与自定义按键"),false,false,18);
    Text(1081,536,TEXT("局域网"),25,White,Strong);
    Text(1081,580,TEXT("修改代号后，将在下一次入房时生效。"),18,Ash);
    Text(1081,617,TEXT("单机进度与网络房间相互独立。"),18,Ash);
    Btn(shore::Recommend,1037,729,212,61,TEXT("恢复默认"));
    Btn(shore::Back,1262,729,270,61,TEXT("保存并返回"),false,true);
    Bottom(TEXT("F11    全屏或窗口       /       ESC    保存并返回"));
}
void View::Tools(){
    Top(G.Host?TEXT("房主选项"):TEXT("自由选项"),TEXT("玩家选项按所选范围生效。天气对整张地图生效，下一局恢复开局设置。"));
    Text(68,200,TEXT("生效范围"),21,Ash,Strong);
    const TCHAR* Ctx[]={TEXT("自己"),TEXT("本队"),TEXT("对方"),TEXT("全员")};
    for(int I=0;I<4;++I)Btn(shore::ToolSide+I,209+I*165,176,156,49,Ctx[I],G.ModsTarget==I);
    auto& Ref=G.ModsTarget==2?S.players[1-Me.team]:Me;
    static const TCHAR* Names[]={TEXT("无敌"),TEXT("无限弹药"),TEXT("免换弹"),TEXT("稳定射击"),TEXT("增强跳跃"),TEXT("低重力"),TEXT("移动加速"),TEXT("无限装备"),TEXT("强化破坏"),TEXT("跨兵种枪械")};
    for(int I=0;I<10;++I){
        double X=68+(I%2)*420,Y=275+(I/2)*67;
        const bool On=(Ref.mods&(1<<I))!=0;
        Btn(shore::Mod+I,X,Y,393,54,FString(Names[I])+(On?TEXT("     开"):TEXT("     关")),On,false,19);
    }
    Text(68,654,TEXT("移动速度"),20,Ash,Strong);
    for(int K=0;K<6;++K)Btn(shore::Velocity+K,208+K*113,628,104,51,FString::Printf(TEXT("%.1f x"),(K+1)*.5),Ref.moveScale==5*(K+1),false,17);
    Btn(shore::Recommend,68,729,320,59,TEXT("重置所选范围"));
    Rect(929,180,1,599,Rule);
    Text(999,199,TEXT("调入载具"),23,White,Strong);
    Text(1158,199,TEXT("步行时可在附近的空地调入"),16,Ash);
    for(int I=0;I<tf::DRIVE_KINDS;++I)Btn(shore::Order+I,997+(I%2)*255,222+(I/2)*35,246,31,tf::driveText(tf::Drive(I)),false,false,18,Me.alive()&&Me.vehicle<0);
    Rect(997,365,501,1,Rule);
    Text(997,398,TEXT("局内天气"),23,White,Strong);
    const int Selected=G.PendingSky>=0?G.PendingSky:int(S.rules.weather);
    const int Rate=G.PendingSky>=0?G.PendingPace:S.rules.pace;
    const auto Stage=S.rules.weatherAt(S.tick);
    const int Remaining=Stage.begin+Stage.blendTicks()-S.tick;
    FString Info=FString(TEXT("当前    "))+ZQ::LightName(P.Light);
    if(G.PendingSky>=0)Info=TEXT("本次过渡完成后切换");
    else if(Remaining>0)Info=FString::Printf(TEXT("%s   →   %s       %d 秒"),SkyLabel(int(Stage.previous)),SkyLabel(int(Stage.current)),(Remaining+59)/60);
    else if(Stage.end>S.tick)Info+=FString::Printf(TEXT("      约 %d 秒后变化"),(Stage.end-S.tick+59)/60);
    Text(1160,398,Info,16,Ice,Strong);
    for(int I=0;I<int(tf::Weather::Count);++I){
        Btn(shore::LiveSky+I,997+127*(I%4),433+49*(I/4),120,41,SkyLabel(I),Selected==I,false,17);
    }
    Text(997,615,TEXT("变化节奏"),17,Ash,Strong);
    for(int I=0;I<3;++I)Btn(shore::SkyPace+I,1123+I*127,594,120,42,PaceName[I],Selected>=tf::SKY_COUNT&&Rate==I,false,17,Selected>=tf::SKY_COUNT);
    Text(997,674,G.Host?TEXT("房主调整后，全员同步。"):TEXT("回到对局后，天气随对局时间过渡。"),16,Ash);
    Btn(shore::Back,997,727,501,62,TEXT("返回对局"),false,true,22);
    Bottom(TEXT("F1    关闭选项       /       联机时仅房主可以调整"));
}
void View::About(){
    Top(TEXT("制作名单"),TEXT("失频地带    /    DEAD AIR    ·    中侨校区     /     baiyang0924 制作"));
    const TCHAR* Category[]={TEXT("游戏制作"),TEXT("校园场景"),TEXT("玩法与引擎"),TEXT("角色与动作"),TEXT("武器与手部"),TEXT("载具"),TEXT("声音与特效"),TEXT("字体")};
    const TCHAR* Detail[]={
        TEXT("baiyang0924    /    github.com/baiyang0924/dead-air"),
        TEXT("中侨漫游    /    Weather13     ·     Unreal Engine 5.9"),
        TEXT("单人对局与局域网联机     ·     校园环境与破坏效果为本作适配"),
        TEXT("DanlyVostok    /    BAMEN    /    Quaternius"),
        TEXT("DJMaesen 等作者     ·     由 3d-fps 素材包转换，逐项署名见随附清单"),
        TEXT("vinish.dev    /    helijah    /    dannzjs"),
        TEXT("Free Firearm Sound Library    /    Kenney    /    Unity Labs"),
        TEXT("Noto Sans SC    ·    SIL Open Font License")
    };
    for(int I=0;I<8;++I){
        double Y=199+I*65;
        Rect(71,Y+36,1444,1,Rule);
        Text(74,Y,Category[I],18,Ash,Strong);Text(329,Y,Detail[I],21,Paper);
    }
    Text(74,731,TEXT("本游戏免费提供，请勿购买或转售。若已付费，请联系卖家或交易平台退款。"),21,Paper,Strong);
    Text(74,771,TEXT("非官方虚构作品。对局事件均属虚构，与学校及现实事件无关。"),18,Ice);
    Bottom(TEXT("各项素材的原始链接、许可和修改说明见随游戏附带的 CREDITS 文件。"));
}
}

