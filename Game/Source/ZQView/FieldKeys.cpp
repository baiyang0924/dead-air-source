#include "FieldCanvas.h"

namespace {
    struct FCommandKey {FKey Default;const TCHAR* Action;};
    const TArray<FCommandKey>& FieldControls(){
        static const TArray<FCommandKey> Layout={
            {EKeys::W,TEXT("前进")},{EKeys::S,TEXT("后退")},{EKeys::A,TEXT("左移")},{EKeys::D,TEXT("右移")},
            {EKeys::LeftShift,TEXT("向前冲刺")},{EKeys::SpaceBar,TEXT("跳跃、越障、刹车或上升")},
            {EKeys::LeftControl,TEXT("蹲下、滑铲或直升机下降")},{EKeys::C,TEXT("蹲下或滑铲 · 备用键")},{EKeys::Z,TEXT("按住趴下")},
            {EKeys::LeftMouseButton,TEXT("开火或使用手持装备")},{EKeys::RightMouseButton,TEXT("按住瞄准")},{EKeys::One,TEXT("主武器或车载主炮")},
            {EKeys::Two,TEXT("副武器或车载机枪")},{EKeys::R,TEXT("换弹或在基地按住补给")},{EKeys::B,TEXT("切换射击模式")},
            {EKeys::G,TEXT("取出手雷")},{EKeys::Three,TEXT("兵种装备或取出发射器")},{EKeys::Four,TEXT("辅助工具，维修时按住")},
            {EKeys::F,TEXT("救援、进入或离开载具")},{EKeys::X,TEXT("换座，炮塔席优先操控")},{EKeys::V,TEXT("切换驾驶视角")},
            {EKeys::Q,TEXT("向左探头")},{EKeys::E,TEXT("向右探头")},{EKeys::MiddleMouseButton,TEXT("标记目标")},
            {EKeys::M,TEXT("按住查看全图")},{EKeys::Tab,TEXT("按住查看计分板")},{EKeys::H,TEXT("隐藏或显示界面")}
        };
        return Layout;
    }
    const TArray<FKey>& AllowedKeys(){
        static const TArray<FKey> Options={
            EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,EKeys::H,EKeys::I,EKeys::J,EKeys::K,EKeys::L,EKeys::M,
            EKeys::N,EKeys::O,EKeys::P,EKeys::Q,EKeys::R,EKeys::S,EKeys::T,EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z,
            EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,
            EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine,
            EKeys::LeftControl,EKeys::LeftShift,EKeys::RightControl,EKeys::RightShift,EKeys::SpaceBar,EKeys::Tab,
            EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::MiddleMouseButton,EKeys::ThumbMouseButton,EKeys::ThumbMouseButton2,
            EKeys::BackSpace,EKeys::LeftBracket,EKeys::RightBracket,EKeys::Comma,EKeys::Period,EKeys::Slash,EKeys::LeftAlt
        };
        return Options;
    }
    FString ShortKey(const FKey& K){
        static const TMap<FKey,FString> Names={
            {EKeys::LeftMouseButton,TEXT("左键")},{EKeys::RightMouseButton,TEXT("右键")},{EKeys::MiddleMouseButton,TEXT("中键")},
            {EKeys::ThumbMouseButton,TEXT("侧键1")},{EKeys::ThumbMouseButton2,TEXT("侧键2")},
            {EKeys::LeftControl,TEXT("Ctrl")},{EKeys::LeftShift,TEXT("Shift")},{EKeys::RightControl,TEXT("右Ctrl")},{EKeys::RightShift,TEXT("右Shift")},
            {EKeys::SpaceBar,TEXT("空格")},{EKeys::LeftAlt,TEXT("Alt")},{EKeys::Tab,TEXT("Tab")},{EKeys::BackSpace,TEXT("退格")},
            {EKeys::LeftBracket,TEXT("[")},{EKeys::RightBracket,TEXT("]")},{EKeys::Comma,TEXT(",")},{EKeys::Period,TEXT(".")},{EKeys::Slash,TEXT("/")}
        };
        if(const auto* Text=Names.Find(K))return *Text;
        const int I=AllowedKeys().Find(K);
        if(I>=26&&I<46)return FString(I>=36?TEXT("N"):TEXT(""))+FString::FromInt((I-26)%10);
        return K.ToString().ToUpper();
    }
}
void FFieldGame::ResetKeys(){
    Bindings.Reset();
    for(const auto& Entry:FieldControls())Bindings.Add(Entry.Default,Entry.Default);
    Rebinding=-1;
}
FKey FFieldGame::KeyFor(const FKey& Key)const{
    if(const auto* Item=Bindings.Find(Key))return *Item;
    return Key;
}
FString FFieldGame::KeyName(const FKey& Default)const{return ShortKey(KeyFor(Default));}
FString FFieldGame::WriteKeys()const{
    TArray<FString> List;
    for(const auto& Entry:FieldControls())List.Add(KeyFor(Entry.Default).ToString());
    return FString::Join(List,TEXT("|"));
}
bool FFieldGame::ReadKeys(const FString& Data){
    TArray<FString> List;
    if(Data.ParseIntoArray(List,TEXT("|"),false)!=FieldControls().Num())return false;
    TMap<FKey,FKey> Tmp;
    for(int I=0;I<List.Num();++I){
        auto* Value=AllowedKeys().FindByPredicate([&](const FKey& Key){return Key.ToString()==List[I];});
        if(!Value||Tmp.FindKey(*Value))return false;
        Tmp.Add(FieldControls()[I].Default,*Value);
    }
    Bindings=MoveTemp(Tmp);
    return true;
}
void FFieldGame::CaptureKey(APlayerController& PC){
    if(!FieldControls().IsValidIndex(Rebinding)||PC.WasInputKeyJustPressed(EKeys::Escape)){Rebinding=-1;return;}
    for(const auto& Key:AllowedKeys()){
        if(!PC.WasInputKeyJustPressed(Key))continue;
        auto& Action=FieldControls()[Rebinding];
        auto Old=KeyFor(Action.Default);
        if(auto* Used=Bindings.FindKey(Key);Used&&Key!=Old){
            const auto SwapKey=*Used;
            Bindings[SwapKey]=Old;
            Toast(FString::Printf(TEXT("已互换    %s    /    %s"),*ShortKey(Key),*ShortKey(Old)),2.f);
        }
        Bindings[Action.Default]=Key;Rebinding=-1;Chime(0,.71f);SaveSettings();return;
    }
}
void tideui::View::Help(){
    Top(TEXT("操作与按键"),TEXT("点选一项，再按新的键盘按键或鼠标键。若该键已占用，两项会互换。"));
    Btn(shore::RestoreKeys,1115,47,223,52,TEXT("恢复默认按键    F8"),false,false,17);
    const TCHAR* Columns[]={TEXT("移动"),TEXT("武器与装备"),TEXT("载具与观察")};
    for(int Col=0;Col<3;++Col){
        const int X=68+502*Col;
        Text(X,196,Columns[Col],25,White,Strong);
        Rect(X,227,454,1,Rule);
        for(int Row=0;Row<9;++Row){
            const int I=Col*9+Row,Y=261+54*Row;
            auto& Key=FieldControls()[I];
            const bool Hot=Hit(shore::Assign+I,X,Y-23,454,46);
            const bool Altered=Key.Default!=G.KeyFor(Key.Default);
            Rect(X,Y-23,454,46,Hot?With(Sky,.14f):With(Paper,.029f));
            Keycap(X+9,Y,99,G.KeyName(Key.Default),Hot||Altered?Sky:Paper,30);
            Text(X+129,Y,Key.Action,18,Hot?White:Paper);
            if(Altered)Rect(X,Y-16,2,32,Sky);
            if(Hot)Chevron(X+434,Y,1,Sky);
        }
    }
    Text(68,750,FString::Printf(TEXT("手雷与发射器取出后按 %s 使用，按 %s 或 %s 取消。突击兵按 %s 投放炸药，再按一次引爆。倒地时按 %s 放弃等待救援。"),
        *G.KeyName(EKeys::LeftMouseButton),*G.KeyName(EKeys::One),*G.KeyName(EKeys::Two),*G.KeyName(EKeys::Three),*G.KeyName(EKeys::SpaceBar)),17,Paper);
    Text(68,788,TEXT("滚轮切换武器。菜单快捷键保持固定，回车确认部署，规则页按 V 预览天气，部署页按 I 检视装备。"),16,Ash);
    Bottom(TEXT("F1    自由与房主选项       /       F11    全屏       /       F12    截图       /       ESC    返回"));
    if(FieldControls().IsValidIndex(G.Rebinding)){
        Fill(With(Ink,.84f));
        Rect(421,315,758,270,Panel);Rect(421,315,758,3,Sky);
        Text(800,376,FieldControls()[G.Rebinding].Action,24,Ice,Strong,true);
        Text(800,449,TEXT("请按下新的按键"),34,White,Strong,true);
        Text(800,521,TEXT("可使用字母、数字、鼠标键或常用修饰键     /     ESC 取消"),17,Ash,Regular,true);
    }
}

