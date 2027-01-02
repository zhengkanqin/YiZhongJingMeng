#include "CampusGuide.h"
#include "CampusHud.h"

namespace CampusKeys
{
    TConstArrayView<FBinding> Bindings(int Group)
    {
        static const FBinding Move[]={
            {EKeys::W,TEXT("前进")},{EKeys::S,TEXT("后退")},{EKeys::A,TEXT("向左移动")},{EKeys::D,TEXT("向右移动")},
            {EKeys::LeftShift,TEXT("奔跑 / 加速")},{EKeys::SpaceBar,TEXT("跳跃 / 上升")},{EKeys::C,TEXT("蹲下")},
            {EKeys::Z,TEXT("趴下")},{EKeys::Up,TEXT("向上看")},{EKeys::Down,TEXT("向下看")},
            {EKeys::Left,TEXT("向左看")},{EKeys::Right,TEXT("向右看")},{EKeys::V,TEXT("自由镜头")},{EKeys::LeftControl,TEXT("镜头下降")}
        };
        static const FBinding Visit[]={
            {EKeys::E,TEXT("互动 / 翻卷 / 持枪长按右倾")},{EKeys::Q,TEXT("吊扇 / 下降 / 持枪长按左倾")},{EKeys::L,TEXT("手电筒")},
            {EKeys::M,TEXT("校园地图")},{EKeys::T,TEXT("切换时段")},{EKeys::F,TEXT("室内总灯")},{EKeys::B,TEXT("环境音效")},
            {EKeys::G,TEXT("画质预设")},{EKeys::H,TEXT("隐藏界面")},{EKeys::P,TEXT("拍照")},{EKeys::Home,TEXT("回到校门")},
            {EKeys::Tab,TEXT("打开背包")},{EKeys::X,TEXT("收起装备")},{EKeys::N,TEXT("练习靶")}
        };
        static const FBinding Gear[]={
            {EKeys::LeftMouseButton,TEXT("使用 / 轻击 / 低抛")},{EKeys::RightMouseButton,TEXT("瞄准 / 重击 / 高抛 / 食用")},
            {EKeys::R,TEXT("换弹")},{EKeys::I,TEXT("检视")},{EKeys::One,TEXT("快捷栏一")},
            {EKeys::Two,TEXT("快捷栏二")},{EKeys::Three,TEXT("快捷栏三")},{EKeys::Four,TEXT("暮隼 M-41")},
            {EKeys::Five,TEXT("鸣雷")},{EKeys::Six,TEXT("流岚")},{EKeys::Seven,TEXT("力场符")},
            {EKeys::Eight,TEXT("疾跑符")},{EKeys::Nine,TEXT("跳跃符")},{EKeys::Zero,TEXT("穿墙符")}
        };
        if(Group==0)return Move;
        if(Group==1)return Visit;
        return Gear;
    }

    static const TArray<FKey>& Allowed()
    {
        static const TArray<FKey> Keys=[]
        {
            TArray<FKey> List;
            EKeys::GetAllKeys(List);
            List.RemoveAll([](const FKey& K)
            {
                return !K.IsValid()||!K.IsDigital()||K.IsGamepadKey()||K.IsTouch()||K.IsVirtual()||
                    K==EKeys::Escape||K==EKeys::F1||K==EKeys::Enter||K==EKeys::AnyKey||
                    K==EKeys::MouseScrollUp||K==EKeys::MouseScrollDown||K==EKeys::RightShift||
                    K==EKeys::LeftCommand||K==EKeys::RightCommand;
            });
            return List;
        }();
        return Keys;
    }
}

FKey ACampusGuide::KeyFor(FKey Default) const
{
    if(const auto* Custom=CustomKeys.Find(Default))return *Custom;
    return Default;
}

FString ACampusGuide::KeyLegend(FKey Default) const
{
    const auto K=KeyFor(Default);
    if(K==EKeys::LeftMouseButton)return TEXT("左键");
    if(K==EKeys::RightMouseButton)return TEXT("右键");
    if(K==EKeys::MiddleMouseButton)return TEXT("中键");
    if(K==EKeys::ThumbMouseButton)return TEXT("侧键 1");
    if(K==EKeys::ThumbMouseButton2)return TEXT("侧键 2");
    if(K==EKeys::LeftShift)return TEXT("Shift");
    if(K==EKeys::LeftControl)return TEXT("左 Ctrl");
    if(K==EKeys::RightControl)return TEXT("右 Ctrl");
    if(K==EKeys::SpaceBar)return TEXT("空格");
    if(K==EKeys::Up)return TEXT("上");
    if(K==EKeys::Down)return TEXT("下");
    if(K==EKeys::Left)return TEXT("左");
    if(K==EKeys::Right)return TEXT("右");
    return K.GetDisplayName(false).ToString();
}

void ACampusGuide::WriteBindings(FString& Data) const
{
    using namespace CampusKeys;
    for(int Tab=0;Tab<GroupCount;++Tab)for(const auto& B:Bindings(Tab))
        if(const auto* K=CustomKeys.Find(B.Default))
            Data+=FString::Printf(TEXT("Key.%s=%s\n"),*B.Default.ToString(),*K->ToString());
}

void ACampusGuide::ReadBindings(const TArray<FString>& Data)
{
    using namespace CampusKeys;
    CustomKeys.Reset();
    for(const FString& Line:Data)
    {
        FString Name,Value;
        if(!Line.StartsWith(TEXT("Key."))||!Line.Mid(4).Split(TEXT("="),&Name,&Value))continue;
        const FKey Key{FName(*Value)};
        if(!Allowed().Contains(Key))continue;
        for(int Tab=0;Tab<GroupCount;++Tab)for(const auto& B:Bindings(Tab))
            if(B.Default.ToString()==Name&&B.Default!=Key)CustomKeys.Add(B.Default,Key);
    }
    // Validate after reading the entire table so swapped keys round-trip.
    TSet<FKey> Taken;
    for(int Tab=0;Tab<GroupCount;++Tab)for(const auto& B:Bindings(Tab))
    {
        const FKey Mapped=KeyFor(B.Default);
        if(Taken.Contains(Mapped)){CustomKeys.Reset();return;}
        Taken.Add(Mapped);
    }
}

void ACampusGuide::BindingInput()
{
    using namespace CampusKeys;
    const auto Rows=Bindings(BindingGroup);
    auto Press=[this](FKey Key){return WasInputKeyJustPressed(Key);};
    const bool Leave=Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right);
    const bool Enter=Press(EKeys::Enter)||Press(EKeys::Gamepad_FaceButton_Bottom);
    const auto* Hud=Cast<ACampusHud>(GetHUD());
    const int Click=Hud&&Press(EKeys::LeftMouseButton)?Hud->Hovered:INDEX_NONE;
    if(bListening)
    {
        if(Leave||Click==Back){bListening=false;BindingNote.Reset();MenuTone(2);return;}
        FKey NewKey;
        if(Press(EKeys::RightShift))NewKey=EKeys::LeftShift;
        else for(const auto& K:Allowed())if(Press(K)){NewKey=K;break;}
        if(!NewKey.IsValid())return;
        const auto& Row=Rows[BindingFocus];
        const FKey Old=KeyFor(Row.Default);
        auto Assign=[this](FKey Action,FKey Key)
        {
            if(Action==Key)CustomKeys.Remove(Action);
            else CustomKeys.Add(Action,Key);
        };
        BindingNote=TEXT("已保存");
        if(Old!=NewKey)
        {
            for(int Tab=0;Tab<GroupCount;++Tab)for(const auto& Other:Bindings(Tab))
            {
                if(KeyFor(Other.Default)!=NewKey)continue;
                Assign(Other.Default,Old);
                BindingNote=FString::Printf(TEXT("已与「%s」交换按键"),Other.Label);
            }
            Assign(Row.Default,NewKey);
            SaveBook();
        }
        bListening=false;MenuTone(1);
        return;
    }
    const bool BackOut=Leave||Click==Back||Press(EKeys::RightMouseButton)||Press(EKeys::BackSpace);
    if(bConfirmDefaults)
    {
        if(BackOut){bConfirmDefaults=false;return;}
        if(Enter||Click==Restore)
        {
            CustomKeys.Reset();SaveBook();bConfirmDefaults=false;MenuTone(1);
            BindingNote=TEXT("已恢复全部默认按键");
        }
        return;
    }
    if(BackOut||Press(EKeys::F1))
    {
        bBindings=bPointer=false;
        if(auto* H=Cast<ACampusHud>(GetHUD()))H->Hovered=INDEX_NONE;
        MenuTone(2);return;
    }
    if(Click==Restore||Press(EKeys::Delete)){bConfirmDefaults=true;MenuTone(0);return;}
    const int TabMove=int(Press(EKeys::E)||Press(EKeys::PageDown)||Press(EKeys::Gamepad_RightShoulder))-
        int(Press(EKeys::Q)||Press(EKeys::PageUp)||Press(EKeys::Gamepad_LeftShoulder));
    if(TabMove||(Click>=GroupAction&&Click<GroupAction+GroupCount))
    {
        BindingGroup=TabMove?DreamMenu::Wrap(BindingGroup+TabMove,GroupCount):Click-GroupAction;
        BindingFocus=0;BindingNote.Reset();bPointer=false;MenuTone(0);return;
    }
    const int Vert=int(Press(EKeys::Down)||Press(EKeys::S)||Press(EKeys::Gamepad_DPad_Down))-
        int(Press(EKeys::Up)||Press(EKeys::W)||Press(EKeys::Gamepad_DPad_Up));
    const bool Across=Press(EKeys::Left)||Press(EKeys::A)||Press(EKeys::Right)||Press(EKeys::D)||
        Press(EKeys::Gamepad_DPad_Left)||Press(EKeys::Gamepad_DPad_Right);
    if(Vert||Across)
    {
        BindingFocus=DreamMenu::Wrap(BindingFocus+Vert+(Across?Rows.Num()/2:0),Rows.Num());
        bPointer=false;MenuTone(0);
    }
    if(Rows.IsValidIndex(Click-RowAction))BindingFocus=Click-RowAction;
    if(Enter||Press(EKeys::SpaceBar)||Rows.IsValidIndex(Click-RowAction))
    {
        bListening=true;BindingNote.Reset();MenuTone(1);
    }
}
