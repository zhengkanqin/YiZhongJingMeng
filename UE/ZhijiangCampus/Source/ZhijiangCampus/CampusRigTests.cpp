#include "CampusGuide.h"
#include "CampusWalker.h"
#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"

using namespace DreamGear;

namespace
{
    constexpr float ReloadFractions[]={.057f,.116f,.226f,.329f,.466f,.576f,.639f,.752f,.848f,.947f};
    int RigSlot(int Stage)
    {
        if(Stage<640)return Kite+(Stage-600)/10;
        if(Stage<648)return Kite+(Stage-640)/2;
        if(Stage==648||Stage==649)return Stage==648?Pulse:Veil;
        if(Stage<654)return Kite+Stage-650;
        if(Stage==654||Stage==655)return Stage==654?Mist:Pulse;
        if(Stage==656||Stage==657)return Rook;
        if(Stage==658||Stage==659)return Reed;
        if(Stage<663)return Mist;
        if(Stage==663)return Ward;
        if(Stage==664)return Kite;
        return Reed;
    }
}
// Opt-in regression poses. Feed fixed simulation times through gameplay so captures
// remain reproducible on the editor, the shipping build, and slower GPUs.
void ACampusGuide::RigStage(int Stage)
{
    Visit(3);
    Walker->Place(FVector(-2310,-21140,99.08),FRotator(-3,12,0));
    auto* G=Walker->Gear.Get();
    const int I=RigSlot(Stage);
    G->Select(I,true);
    HintTime=NoticeTime=TravelFade=G->WheelHint=0;
    if(Gun(I))G->Ammo[I]=Item(I).Capacity;
    if(Stage<640)
    {
        G->Ammo[I]=0;
        G->Reload();
    }
    else if(Stage<650)G->InspectItem();
    else if(Stage<654)G->Practice();
    else if(Stage==656||Stage==657)
    {
        G->Ammo[I]=1;
        G->Trigger(true,true);
        if(Stage==657)G->Reload();
    }
    else if(Stage==658||Stage==659)
    {
        G->Ammo[I]=4;
        G->Reload();
    }
    else if(Stage==663)G->CastRune(Ward);
    else if(Stage==664)TimeLight(1);
    else if(Stage==665)TimeLight(2);
    else if(Stage==666)TimeLight(0);
}
void ACampusGuide::RigTick(int Stage,int Frames)
{
    auto* G=Walker->Gear.Get();
    const int I=RigSlot(Stage);
    const float Fraction=float(TourFrames)/Frames;
    float Time=.61f;
    if(Stage<640)Time=ReloadFractions[Stage%10]*(Item(I).Reload+.32f);
    else if(Stage<650)Time=(Stage%2?.679f:.265f)*1.82f;
    else if(Stage==654)Time=2.86f;
    else if(Stage==655)Time=1.89f;
    else if(Stage==657)Time=2.32f;
    else if(Stage==658||Stage==659)Time=2.41f;
    else if(Stage>=660&&Stage<=662)Time=1.39f;
    else if(Stage==663)Time=.237f;
    const float Step=Time/Frames;
    if(Stage>=650&&Stage<=653&&TourFrames==Frames-1)G->Trigger(true,true);
    if((Stage==654||Stage==655)&&TourFrames==2){G->Trigger(true,true);G->Trigger(false,false);}
    if((Stage==658||Stage==659)&&TourFrames==FMath::RoundToInt(Frames*(Stage==658?.263f:.631f)))G->Equip(Kite);
    if(Stage>=660&&Stage<=662)G->Trigger(TourFrames==1,Stage==660||Fraction<(Stage==661?.845f:.661f));
    if(Stage==666)G->BeginAim(true);
    if(Stage==667&&TourFrames==1)G->Equip(Kite);
    if(Stage==668&&TourFrames==1)G->Equip(Empty);
    if(Stage==669&&TourFrames==1)G->Equip(Mist);
    G->Update(Step,this,false,bSound,82.f,false);
    G->MoveCamera(Step,FVector2D::ZeroVector,0,false,false);
}
bool ACampusGuide::RigAudit(int Stage) const
{
    const auto* G=Walker->Gear.Get();
    if(!G||!G->Active()||Page!=ECampusPage::Walk||!G->CheckMeshes())return false;
    if(Stage==668)return G->Selected==Empty&&!G->Changing();
    if(!G->StableHold())return false;
    const int I=RigSlot(Stage);
    if(Stage<640)
    {
        const auto P=ReloadFractions[Stage%10];
        return G->DryReload()&&FMath::IsNearlyEqual(G->ReloadProgress(),P,.003f)&&G->ContactOK()
            &&G->Ammo[I]==(P<.733f?0:Item(I).Capacity);
    }
    if(Stage<650)return G->InspectTime()>0&&(!Gun(I)||G->ContactOK());
    if(Stage<654)return G->Shots==1&&G->Ammo[I]==Item(I).Capacity-1&&
        G->CountFX(FDreamDebris::Casing)==(I==Rook?0:1);
    switch(Stage)
    {
        case 654:return G->CountFX(FDreamDebris::Fog)>0&&!G->CountFX(FDreamDebris::Canister);
        case 655:return G->CountFX(FDreamDebris::Wave)>0&&!G->CountFX(FDreamDebris::Canister);
        case 656:return G->Ammo[I]==0&&!G->ReloadLeft;
        case 657:return G->Ammo[I]==Item(I).Capacity&&!G->ReloadLeft&&G->ContactOK();
        case 658:case 659:return G->Selected==Kite&&!G->ReloadLeft&&G->Ammo[I]==(Stage==658?4:Item(I).Capacity);
        case 660:return G->Charge()>1.f;
        case 661:case 662:return G->Charge()==0&&G->CountFX(FDreamDebris::Canister)>0;
        case 663:return G->Remaining[Ward]>0.f;
        case 666:return G->Aim>.99f&&G->SightError()<.035f;
        case 667:return G->Selected==Kite&&!G->Changing();
        case 669:return G->Selected==Mist&&!G->Changing();
        default:return G->Selected==I;
    }
}
