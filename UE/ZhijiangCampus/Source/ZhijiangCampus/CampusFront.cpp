#include "CampusFront.h"
#include "DreamGear.h"
#include "CampusGuide.h"
#include "CampusHud.h"
#include "CampusPlaces.h"
#include "CampusMap.h"
#include "CampusWalker.h"
#include "Camera/CameraComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HAL/FileManager.h"


void ACampusGuide::SetPage(ECampusPage Next)
{
    using namespace DreamMenu;
    const auto Old=Page;
    if(bInLakeStudy&&(Next==ECampusPage::Cover||Next==ECampusPage::Film||Next==ECampusPage::Storm))
        SetLakeStudy(false);
    if(Next!=ECampusPage::Album)bMapMode=false;
    const bool BackToSettings=Old==ECampusPage::Album && bAlbumFromSettings && Next==ECampusPage::Guide;
    bAlbumFromSettings=(Next==ECampusPage::Album && Old==ECampusPage::Guide);
    if(bAlbumFromSettings)SavedGuideChoice=Choice;
    if((Old==ECampusPage::Walk||Old==ECampusPage::Cover) && Old!=Next) Previous=Old;
    if(Walker->Gear)
    {
        if(Next!=ECampusPage::Walk&&Walker->Gear->Active()) Walker->Gear->Suspend(Next==ECampusPage::Cover);
        if(Next==ECampusPage::Walk&&!bFree&&!Walker->Gear->Active())Walker->Gear->Resume();
        if(Next==ECampusPage::Cover&&Walker->Gear->Selected)Walker->Gear->Select(0,true);
    }
    Page=Next;
    bBindings=bListening=bConfirmDefaults=false;
    PageTime=FocusAge=DialogAge=0;
    if(Page==ECampusPage::Cover&&Old!=Page)PageTime=.5f;
    FrameStart=0;FrameAverage=0;
    Dialog=EDialog::None;
    bPointer=bHasMouse=false;
    Choice=(Page==ECampusPage::Cover)?HomeChoice:BackToSettings?SavedGuideChoice:0;
    Walker->Halt();
    bShowMouseCursor=Page!=ECampusPage::Walk && Page!=ECampusPage::Film && Page!=ECampusPage::Storm && !bIsTest;
    if(bShowMouseCursor)
    {
        FInputModeGameAndUI Mode;
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        Mode.SetHideCursorDuringCapture(false);
        SetInputMode(Mode);
    }
    else SetInputMode(FInputModeGameOnly());
    const bool Menu=Page==ECampusPage::Cover||Page==ECampusPage::Album||Page==ECampusPage::Guide;
    SetMenuRendering(Menu);
    if(auto* Hud=Cast<ACampusHud>(GetHUD()))Hud->Hovered=INDEX_NONE;
    if(Page==ECampusPage::Cover)
    {
        Walker->SetFreeCamera(true);
        Walker->Place(FVector(-3690,440,182),FRotator(5.8,-20,0));
        Walker->Lens->SetFieldOfView(70);
        bFree=false;
        TravelFade=0;
    }
    if(Page==ECampusPage::Album)
    {
        if(bMapMode)Choice=CampusMap::Here(Walker->GetActorLocation());
        else SetAlbumPage(LastStop/CampusPlaces::PerPage,LastStop%CampusPlaces::PerPage);
    }
    if(Page==ECampusPage::Walk)
    {
        HintTime=0.f;
        // Restart lighting and temporal history behind a short ink fade.
        if(Old!=Page)TravelFade=.21f;
    }
}

void ACampusGuide::SetAlbumPage(int Index,int Selected)
{
    using namespace DreamMenu;
    PageNumber=Wrap(Index,CampusPlaces::Pages);
    Choice=FMath::Clamp(Selected,0,CampusPlaces::PerPage-1);
    FocusAge=0;
    LoadCards();
}

void ACampusGuide::Focus(int Index)
{
    using namespace DreamMenu;
    if(Dialog!=EDialog::None)
    {
        if(ConfirmChoice!=Index){ConfirmChoice=Index;MenuTone(0);}
        return;
    }
    if(Choice==Index)return;
    Choice=Index;
    if(Page==ECampusPage::Cover)HomeChoice=Choice;
    FocusAge=0;
    MenuTone(0);
}

void ACampusGuide::OpenDialog(DreamMenu::EDialog Next)
{
    using namespace DreamMenu;
    Dialog=Next;
    DialogAge=0;
    ConfirmChoice=0;
    bPointer=false;
    if(auto* H=Cast<ACampusHud>(GetHUD()))H->Hovered=INDEX_NONE;
}
void ACampusGuide::OpenEntry(int Index)
{
    using namespace DreamMenu;
    if(Index<0||Index>=Count||Page!=ECampusPage::Cover||Dialog!=EDialog::None)return;
    Choice=HomeChoice=Index;
    switch(Entries[Index].Route)
    {
        case ERoute::Tour:Visit(LastStop);break;
        case ERoute::Storm:BeginStorm();break;
        case ERoute::Demo:BeginBooks();break;
        case ERoute::Reserved:OpenDialog(EDialog::ComingSoon);break;
        case ERoute::Options:SetPage(ECampusPage::Guide);break;
    }
}
void ACampusGuide::Dismiss()
{
    using namespace DreamMenu;
    MenuTone(2);
    if(Dialog!=EDialog::None){OpenDialog(EDialog::None);return;}
    if(Page==ECampusPage::Cover){OpenDialog(EDialog::Quit);return;}
    if(Page==ECampusPage::Album&&bAlbumFromSettings){SetPage(ECampusPage::Guide);return;}
    SetPage(Previous);
}
FString ACampusGuide::ValueLabel(int Row) const
{
    using namespace DreamMenu;
    switch(Rows[Row].Action)
    {
        case 7: return Quality==0?TEXT("流畅"):Quality==1?TEXT("均衡"):TEXT("精细");
        case 17:return MaxFps[RateChoice]?FString::FromInt(MaxFps[RateChoice])+TEXT(" 帧"):TEXT("不限");
        case 18:return bShowFps?TEXT("开"):TEXT("关");
        case 9: return bSound?TEXT("开"):TEXT("关");
        case 11:return LookSpeed<.09f?TEXT("低"):LookSpeed<.135f?TEXT("中"):TEXT("高");
        case 8: return TimeLabel();
        case 13:return bLights?TEXT("开"):TEXT("关");
        case 19:return TEXT("自定义");
    }
    return FString();
}
void ACampusGuide::Adjust(int Action,int Direction)
{
    using namespace DreamMenu;
    switch(Action)
    {
        case 7:ChangeQuality(Wrap(Quality+Direction,3));break;
        case 17:RateChoice=Wrap(RateChoice+Direction,UE_ARRAY_COUNT(MaxFps));UpdateBudget();break;
        case 18:bShowFps=!bShowFps;break;
        case 8:TimeLight(Wrap(TimeOfDay+Direction,4));break;
        case 9:bSound=!bSound;break;
        case 11:
        {
            const float Speeds[]={.068f,.105f,.158f};
            LookSpeed=Speeds[Wrap((LookSpeed<.09f?0:LookSpeed<.135f?1:2)+Direction,3)];
            break;
        }
        case 13:SwitchLamps();break;
        default:return;
    }
    SaveBook();
}
void ACampusGuide::Activate(int Action)
{
    using namespace DreamMenu;
    if(Action==4||Action==Cancel){Dismiss();return;}
    MenuTone(1);
    if(Dialog!=EDialog::None)
    {
        if(Action==Confirm && Dialog==EDialog::Quit)
        {
            if(!bIsTest)UKismetSystemLibrary::QuitGame(GetWorld(),this,EQuitPreference::Quit,false);
            else OpenDialog(EDialog::None);
        }
        return;
    }
    if(Action>=Home&&Action<Home+Count){OpenEntry(Action-Home);return;}
    if(bMapMode&&Action>=CampusMap::AreaAction&&Action<CampusMap::AreaAction+CampusMap::NumAreas)
    {
        const auto& Area=CampusMap::Areas[Action-CampusMap::AreaAction];
        Choice=Area.Stops[0];FocusAge=0;
        return;
    }
    if(Page==ECampusPage::Guide)
    {
        for(int Base:{AdjustLeft,AdjustRight})
            if(Action>=Base&&Action<Base+RowCount)
            {
                Choice=Action-Base;
                if(Rows[Choice].Action==19)
                {
                    bBindings=true;
                    bListening=bConfirmDefaults=bPointer=false;
                    BindingGroup=BindingFocus=0;
                    BindingNote.Reset();
                    if(auto* H=Cast<ACampusHud>(GetHUD()))H->Hovered=INDEX_NONE;
                    return;
                }
                Adjust(Rows[Choice].Action,Base==AdjustLeft?-1:1);
                return;
            }
    }
    switch(Action)
    {
        case 0:OpenEntry(0);break;
        case 1:bMapMode=Page==ECampusPage::Walk;SetPage(ECampusPage::Album);break;
        case 2:if(Page==ECampusPage::Cover)HomeChoice=int(EEntry::Settings);
               SetPage(ECampusPage::Guide);break;
        case 3:OpenDialog(EDialog::Quit);break;
        case 5:case 6:SetAlbumPage(PageNumber+(Action==5?-1:1));break;
        case 7:case 8:case 9:case 11:case 13:case 17:case 18:Adjust(Action,1);break;
        case 10:
        {
            const FString Dir=Folder()/TEXT("Photos");
            IFileManager::Get().MakeDirectory(*Dir,true);
            if(!bIsTest)FPlatformProcess::ExploreFolder(*Dir);
            break;
        }
        case 12:Visit(0);break;
        case 14:bShowMine=!bShowMine;LoadCards();break;
        case 15:
            if(bDemo)EndBooks();
            else {HomeChoice=0;SetPage(ECampusPage::Cover);}
            break;
        case 16:BeginFilm();break;
        default:if(Action>=20&&Action<20+CampusPlaces::Count)Visit(Action-20);break;
    }
}

void ACampusGuide::MenuInput()
{
    using namespace DreamMenu;
    if(Page==ECampusPage::Guide&&bBindings){BindingInput();return;}
    auto Press=[this](FKey K){return WasInputKeyJustPressed(K);};
    const bool Click=Press(EKeys::LeftMouseButton);
    const bool Back=Press(EKeys::Escape)||Press(EKeys::BackSpace)||Press(EKeys::RightMouseButton)||Press(EKeys::Gamepad_FaceButton_Right);
    const bool Enter=Press(EKeys::Enter)&&!IsInputKeyDown(EKeys::LeftAlt)&&!IsInputKeyDown(EKeys::RightAlt);
    const bool Accept=Enter||Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom);
    const bool Up=Press(EKeys::Up)||Press(EKeys::W)||Press(EKeys::Gamepad_DPad_Up);
    const bool Down=Press(EKeys::Down)||Press(EKeys::S)||Press(EKeys::Gamepad_DPad_Down);
    const bool Left=Press(EKeys::Left)||Press(EKeys::A)||Press(EKeys::Gamepad_DPad_Left);
    const bool Right=Press(EKeys::Right)||Press(EKeys::D)||Press(EKeys::Gamepad_DPad_Right);
    const bool Prev=Press(EKeys::Q)||Press(EKeys::PageUp)||Press(EKeys::Gamepad_LeftShoulder);
    const bool Next=Press(EKeys::E)||Press(EKeys::PageDown)||Press(EKeys::Gamepad_RightShoulder);
    const bool Nav=Up||Down||Left||Right||Next||Prev||Accept||Back;
    if(Nav)bPointer=false;
    if(Click)
    {
        if(auto* Hud=Cast<ACampusHud>(GetHUD());Hud&&Hud->Hovered!=INDEX_NONE)
        {
            const int Hit=Hud->Hovered;
            bPointer=true;
            if(!Nav){Activate(Hit);return;}
        }
    }
    if(Back){Dismiss();return;}
    if(Dialog!=EDialog::None)
    {
        if(Dialog==EDialog::Quit&&(Left||Right||Up||Down))Focus(1-ConfirmChoice);
        if(Accept)Activate(ConfirmChoice?Confirm:Cancel);
        return;
    }
    if(Press(EKeys::M)||(Page==ECampusPage::Album&&bMapMode&&Press(KeyFor(EKeys::M))))
    {
        if(Page==ECampusPage::Album)Dismiss();else Activate(1);
        return;
    }
    if(Press(EKeys::F1)){if(Page==ECampusPage::Guide)Dismiss();else Activate(2);return;}
    if(Page==ECampusPage::Cover)
    {
        if(Press(EKeys::C)){Activate(16);return;}
        if((Down||Right||Next)!=(Up||Left||Prev))Focus(Wrap(Choice+((Down||Right||Next)?1:-1),Count));
        if(Accept)Activate(Home+Choice);
        return;
    }
    if(Page==ECampusPage::Album)
    {
        if(bMapMode)
        {
            using namespace CampusMap;
            int Row=0;
            const int Area=AreaFor(Choice,&Row);
            const auto& A=Areas[Area];
            if(Left||Right||Prev||Next)Focus(Areas[Wrap(Area+((Left||Prev)?-1:1),NumAreas)].Stops[0]);
            else if(Up||Down)Focus(A.Stops[Wrap(Row+(Down?1:-1),A.Count)]);
            if(Accept)Activate(20+Choice);
            return;
        }
        if(Press(EKeys::L)){Activate(14);return;}
        const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
        for(int I=0;I<6;I++) if(Press(Digits[I])){Activate(20+PageNumber*6+I);return;}
        if(Prev||Next){Activate(Prev?5:6);return;}
        const int Index=Wrap(PageNumber*6+Choice+int(Right)-int(Left)+3*(int(Down)-int(Up)),CampusPlaces::Count);
        if(PageNumber!=Index/6){SetAlbumPage(Index/6,Index%6);MenuTone(0);}
        else Focus(Index%6);
        if(Accept)Activate(20+Index);
        return;
    }
    if(Page==ECampusPage::Guide)
    {
        const FKey Shortcuts[]={EKeys::G,EKeys::B,EKeys::T,EKeys::F};
        const int Indices[]={0,3,5,6};
        for(int I=0;I<4;I++)if(Press(Shortcuts[I])){Choice=Indices[I];Activate(Rows[Choice].Action);return;}
        if(Down||Up||Next||Prev)Focus(Wrap(Choice+((Down||Next)?1:-1),Total));
        if(Choice<RowCount)
        {
            if(Left||Right||Accept) Activate((Left?AdjustLeft:AdjustRight)+Choice);
        }
        else
        {
            if(Left||Right)Focus(RowCount+Wrap(Choice-RowCount+(Left?-1:1),LinkCount));
            if(Accept)Activate(LinkAt(Choice-RowCount,Previous==ECampusPage::Walk).Action);
        }
    }
}
