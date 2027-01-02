#include "DreamStorm.h"
#include "DreamGear.h"
#include "CampusGuide.h"
#include "CampusWalker.h"
#include "CampusHud.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Components/SkyLightComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"

namespace StormLab
{
    float Smooth(float A,float B,float V){return FMath::SmoothStep(0.f,1.f,(V-A)/(B-A));}
    float Strike(float V,float Delay,float Length)
    {
        if(V<Delay)return 0.f;
        float T=V-Delay;
        return Smooth(0.f,.045f,T)*FMath::Exp(-T/Length);
    }
    UPointLightComponent* Light(AActor* Carrier,FVector Point,FLinearColor Hue,float Radius,float Size)
    {
        auto* L=NewObject<UPointLightComponent>(Carrier);
        L->SetMobility(EComponentMobility::Movable);
        L->SetWorldLocation(Point);
        L->SetIntensity(0);L->SetLightColor(Hue);L->SetCastShadows(false);
        L->SetSourceRadius(Size);L->SetAttenuationRadius(Radius);
        L->RegisterComponent();
        return L;
    }
}
FVector UDreamStorm::StartPoint() const {return FVector(19784.7,2645.6,211.8);}
FVector UDreamStorm::WindowPoint() const {return FVector(20031.2,2789.2,104.2);}
void UDreamStorm::Enter(ACampusWalker* Actor)
{
    using namespace DreamGear;
    Pawn=Actor;
    auto* World=Pawn->GetWorld();
    for(TActorIterator<ADirectionalLight> It(World);It;++It)
    {
        It->SetActorRotation(FRotator(-22.,135.,0));
        auto* Source=It->GetLightComponent();
        Source->SetIntensity(.083f);
        Source->SetLightColor(FLinearColor(.27f,.46f,.68f));
    }
    for(TActorIterator<ASkyLight> It(World);It;++It)
    {
        auto* S=It->GetLightComponent();
        S->SetIntensity(.193f);
        S->SetLightColor(FLinearColor(.17f,.31f,.49f));
    }
    for(TActorIterator<AExponentialHeightFog> It(World);It;++It)
    {
        auto* Fog=It->GetComponent();
        Fog->SetFogInscatteringColor(FLinearColor(.008f,.018f,.029f));
        Fog->SetFogDensity(.083f);Fog->SetStartDistance(380.f);Fog->SetFogMaxOpacity(.965f);
    }
    for(TActorIterator<APostProcessVolume> It(World);It;++It)
    {
        auto& S=It->Settings;
        S.AutoExposureBias=-.15f;S.AutoExposureMinBrightness=-.96f;S.AutoExposureMaxBrightness=-.96f;
        S.ColorSaturation=FVector4(.91,.93,.92,.748);
        S.ColorContrast=FVector4(1,1,1,1.03);
        S.VignetteIntensity=.59f;S.BloomIntensity=.32f;
    }
    Watcher=Prop(Pawn,nullptr,TEXT("Watcher"));
    if(Watcher)
    {
        Watcher->SetWorldLocationAndRotation(WindowPoint(),FRotator(0,34,0));
        Watcher->SetWorldScale3D(FVector(1.104));
        Head=Prop(Pawn,Watcher,TEXT("WatcherHead"));
        for(auto* Part:{Watcher.Get(),Head.Get()})
        {
            if(!Part)continue;
            for(int32 Slot=0;Slot<Part->GetNumMaterials();++Slot)
            {
                auto* Material=Paint(Part,FLinearColor::White,0.f,Slot);
                if(!Material)continue;
                Figure.Add(Material);
                const FName Name=Part->GetMaterialSlotNames()[Slot];
                if(Name==TEXT("M_GlassLens"))Lenses=Material;
                if(Name==TEXT("M_WatcherEye"))Eyes=Material;
            }
        }
        Watcher->SetVisibility(false,true);
    }
    Mist=Prop(Pawn,nullptr,TEXT("NightMist"));
    if(Mist)
    {
        Mist->SetWorldLocationAndRotation(FVector(20197,2898,290),FRotator(0,35,0));
        Mist->SetWorldScale3D(FVector(65,447,277));
        // Backscatter belongs behind the transparent lenses even though
        // the curved mesh has a much larger bounding box than the visitor.
        Mist->SetTranslucentSortPriority(-2);
        Horizon=Paint(Mist,FLinearColor(.286f,.526f,.686f),.09f);
    }
    Bolt=Prop(Pawn,nullptr,TEXT("Bolt"));
    if(Bolt)
    {
        Bolt->SetWorldLocation(FVector(20519,2792,759));
        Bolt->SetWorldScale3D(FVector(473,649,773));
        Glare=Paint(Bolt,FLinearColor(.56f,.745f,1.f),0);
        Bolt->SetVisibility(false);
    }
    for(int K=0;K<4;K++)
    {
        auto* R=Prop(Pawn,nullptr,TEXT("Rain"));
        if(!R)continue;
        const bool Far=K>=2;
        R->SetWorldLocation(FVector(Far?20111:19969.5,2279.08+(K%2)*558.17,315.5));
        R->SetWorldScale3D(FVector(1,Far?369:218,Far?214:103.));
        Windows.Add(R);
        R->SetTranslucentSortPriority(Far?-1:1);
        auto* Film=Paint(R,FLinearColor(.426f,.681f,.824f),.089f);
        if(Film)Film->SetScalarParameterValue(TEXT("Age"),float(K));
        Wet.Add(Film);
    }
    Outside=StormLab::Light(Pawn,FVector(20159,2634,386),FLinearColor(.35f,.653f,.872f),764,64);
    Inside=StormLab::Light(Pawn,FVector(19918,2703,352),FLinearColor(.349f,.588f,.766f),586,49);
    Lamp=StormLab::Light(Pawn,FVector(19615,2904,275),FLinearColor(1.f,.329f,.108f),479,16);
    DeskFill=StormLab::Light(Pawn,FVector(19759,2708,298),FLinearColor(.316f,.578f,.936f),459,25);
    Frame(0);
}
void UDreamStorm::Exit()
{
    for(auto& V:Windows)if(IsValid(V))V->DestroyComponent();
    for(auto* V:{Head.Get(),Watcher.Get(),Mist.Get(),Bolt.Get()})if(IsValid(V))V->DestroyComponent();
    for(auto* L:{Outside.Get(),Lamp.Get(),Inside.Get(),DeskFill.Get()})if(IsValid(L))L->DestroyComponent();
    if(!Pawn)return;
    for(TActorIterator<AExponentialHeightFog> It(Pawn->GetWorld());It;++It)
    {
        auto* Fog=It->GetComponent();Fog->SetStartDistance(4200);Fog->SetFogMaxOpacity(.7f);
    }
    for(TActorIterator<APostProcessVolume> It(Pawn->GetWorld());It;++It)
    {
        auto& P=It->Settings;
        P.VignetteIntensity=.23f;P.BloomIntensity=.24f;
        P.ColorSaturation=FVector4(1,1,1,1.06f);P.ColorContrast=FVector4(1,1,1,1.025f);
    }
}
bool UDreamStorm::Valid() const
{
    return IsValid(Watcher)&&IsValid(Head)&&Horizon&&Lenses&&Eyes&&Figure.Num()>=8
        &&Wet.Num()==4&&Outside&&Inside&&Lamp&&DeskFill&&Bolt&&Watcher->IsVisible()==bVisible&&Head->IsVisible()==bVisible;
}
void UDreamStorm::Frame(float Dt,float TargetTime)
{
    using namespace StormLab;
    Seconds=TargetTime<0?Seconds+Dt:TargetTime;
    const float T=Seconds;
    const float Wake=Smooth(1.33f,5.86f,T), Turn=Smooth(3.21f,7.1f,T);
    const float Pause=Smooth(Appear+.21f,Disappear-.086f,T);
    const float Jolt=Strike(T,Appear,.297f)-Strike(T,Disappear,.257f);
    const float Breathe=FMath::Sin(T*1.741f);
    // A look, a pause, then a short involuntary movement at the second tap.
    // All cues derive from sequence time so seeking and replaying agree.
    const float Lean=Smooth(7.72f,8.66f,T);
    const float Reach=Smooth(8.94f,9.21f,T);
    const float Approach=.64f*Lean+.36f*Reach;
    const float Focus=Smooth(5.52f,7.42f,T)+.58f*Smooth(7.36f,9.48f,T)-1.03f*Smooth(Disappear+.19f,After+.44f,T);
    const float Flinch=Strike(T,9.017f,.376f);
    const FVector Start=StartPoint();
    const FVector Sit(19770.8,2605.6,252.61);
    FVector At=FMath::Lerp(Start,Sit,double(Wake))+FVector(-1.3*Breathe-4.*Pause-2.37*Flinch,.82*Breathe-4.6*Jolt,.56*Breathe+2.6*Jolt);
    FRotator Look=FRotator(-17.+19.4*Wake-1.1*Pause+.82*Focus-.37*Breathe+1.25*Jolt,
        75.7-40.64*Turn-.62*FMath::Sin(T*1.23)+.67*Jolt,-17.3*(1-Wake)-2.6*Turn+.64*Breathe-Jolt*.96);
    Pawn->Place(At-FVector(0,0,70),FRotator(Look.Pitch,Look.Yaw,0));
    // Keep the window, hatless crown and watch in frame on ultrawide displays.
    FVector2D Size(1440.,900.);
    if(auto* View=Pawn->GetWorld()->GetGameViewport())View->GetViewportSize(Size);
    const double Aspect=Size.Y>1.?FMath::Max(1.,Size.X/Size.Y/1.778):1.;
    const float Lens=70.f-Wake*6.f-Turn*9.1f-Focus*8.22f-Pause*1.97f+Jolt*2.f;
    Pawn->Lens->SetFieldOfView(float(FMath::RadiansToDegrees(2.*FMath::Atan(Aspect*FMath::Tan(FMath::DegreesToRadians(Lens*.5f))))));
    Pawn->Lens->ClearAdditiveOffset();
    Pawn->Lens->AddAdditiveOffset(FTransform(FRotator(0,0,Look.Roll)),0);
    Blind=1-Smooth(.382f,1.62f,T)+.864f*Smooth(1.62f,1.829f,T)*(1-Smooth(1.83f,2.347f,T));
    Letter=Smooth(After,After+1.304f,T);
    const float F=.279f*Strike(T,3.82f,.466f)+.93f*Strike(T,Appear,.351f)+.226f*Strike(T,7.723f,.413f)+.356f*Strike(T,9.017f,.352f)+.895f*Strike(T,Disappear,.285f);
    FlashAmount=F;
    bVisible=T>=Appear&&T<Disappear;
    if(Horizon)Horizon->SetScalarParameterValue(TEXT("Strength"),.088f+.32f*F+.005f*Breathe+.015f*Approach);
    if(Watcher&&Head)
    {
        if(Watcher->IsVisible()!=bVisible)Watcher->SetVisibility(bVisible,true);
        if(bVisible)
        {
            const float Raise=Smooth(7.94f,8.48f,T);
            const float Tilt=Smooth(8.47f,8.93f,T);
            const float Settle=Smooth(9.14f,9.39f,T);
            const float Tap=Strike(T,8.86f,.119f)+Strike(T,9.022f,.093f);
            // Lean from the clasp, not the origin at floor level. The watch and cuffs
            // stay on the sill as the face comes forward and turns toward the viewer.
            const FQuat Rest=FRotator(0,34.,0).Quaternion();
            const FQuat Body=Rest*FRotator(6.22*Approach+.093*Breathe,-2.15*Approach,-.87*Approach).Quaternion();
            const FVector Sill=FVector(-30.2,-3.48,109.58)*1.104;
            Watcher->SetWorldLocationAndRotation(WindowPoint()+Rest.RotateVector(Sill)-Body.RotateVector(Sill),Body);
            Head->SetRelativeLocationAndRotation(
                FVector(-7.23-3.05*Approach-.57*Tap,-1.79+.86*Raise-.43*Tilt,153.39+.15*Breathe+1.48*Raise-.53*Reach),
                FRotator(12.2-14.91*Raise-4.18*Reach+.83*Tap,
                    -13.74+14.92*Raise+2.33*Tilt-.86*Settle,-9.42+20.16*Tilt+2.14*Tap-.96*Settle));
            for(const auto& M:Figure)
                M->SetScalarParameterValue(TEXT("Strength"),.54f+1.32f*F+.19f*Raise+.086f*Tap);
            if(Lenses)Lenses->SetScalarParameterValue(TEXT("Age"),.08f+.67f*Raise+.22f*Tilt-.18f*Tap);
            if(Eyes)Eyes->SetScalarParameterValue(TEXT("Age"),T);
        }
    }
    if(Bolt)
    {
        Bolt->SetVisibility(F>.39f);
        if(Glare)Glare->SetScalarParameterValue(TEXT("Strength"),2.25f*Smooth(.39f,.81f,F));
    }
    for(int I=0;I<Wet.Num();I++) if(Wet[I])
        Wet[I]->SetScalarParameterValue(TEXT("Strength"),(I>=2?.145f:.246f)*(.32f+1.17f*F));
    Outside->SetIntensity(39.f+F*493.f);
    Inside->SetIntensity(8.f+F*52.f+131.f*(1.f-Turn));
    const float Flicker=1.f-.583f*Strike(T,2.179f,.127f)-.652f*Strike(T,2.418f,.208f);
    DeskFill->SetIntensity((1.f-Turn)*218.f*Flicker+8.f+F*81.f);
    Lamp->SetIntensity((74.f+8.32f*FMath::Sin(T*1.33f))*(.53f+14.1f*(1.f-Turn))*Flicker);
}
void UDreamStorm::Sound(float* Buffer,int N,float Step)
{
    // Band-limited rain, irregular drops on the sill and two rolls of thunder.
    for(int I=0;I<N;I++,AudioAt+=Step)
    {
        const float T=AudioAt;
        const float R=Noise.FRandRange(-1.f,1.f);
        Rain+=(R-Rain)*.133f;Low+=(R-Low)*.019f;High+=(R-High)*.563f;
        Distant+=(R-Distant)*.0065f;
        float S=(High-Rain)*.061f+(.188f+.048f*FMath::Sin(.823f*T))*(Rain-Low)+Distant*.422f;
        if(Drop>1.f)
        {
            Drop=Noise.FRandRange(-.195f,-.033f);
            DropHz=Noise.FRandRange(403.f,1532.f);DropAmp=Noise.FRandRange(.006f,.041f);
        }
        if(Drop>=0)
        {
            S+=FMath::Sin(2*PI*DropHz*(1+Drop*1.38f)*Drop)*FMath::Exp(-Drop*91)*DropAmp;
            if(Drop>.038f)Drop=1.1f;
        }
        Drop+=Step;
        auto Thunder=[&](float Origin,float Amount)
        {
            const float A=T-Origin;if(A<0||A>5.6f)return;
            const float Roll=FMath::Exp(-A*1.06f)*(.62f+.28f*FMath::Sin(A*16.71f)+.188f*FMath::Cos(4.78f*A));
            const float Chest=FMath::Sin(A*2.f*PI*(39+21.f*FMath::Exp(-3.33f*A)));
            const float Echo=FMath::Exp(-FMath::Abs(A-.331f)*6.33f)+FMath::Exp(-FMath::Abs(A-1.53f)*3.98f)*.44f;
            S+=Amount*FMath::Min(1.f,A*233.f)*((Distant*3.77f+Low*1.06f+Chest*.135f)*Roll+
                (High*.235f+Rain*.39f)*FMath::Exp(-A*18.33f)+(.871f*Low+.117f*Rain+Chest*.063f)*Echo);
        };
        Thunder(1.591f,.28f);Thunder(4.488f,.4f);Thunder(Appear+.066f,1.34f);Thunder(Disappear+.037f,.93f);
        // Two short transients on the pane just before the silhouette retreats.
        for(float Origin:{8.861f,9.022f})
        {
            const float A=T-Origin;
            if(A>=0&&A<.16f)
            {
                const float Glass=FMath::Sin(A*2218.f)+.43f*FMath::Sin(A*3669.f);
                S+=(Glass*.059f*FMath::Exp(-A*42.f)+High*.187f*FMath::Exp(-A*97.f))*FMath::Min(1.f,A*652.f);
            }
        }
        const float Breath=FMath::Exp(-FMath::Abs(T-2.454f)*1.832f)+FMath::Exp(-FMath::Abs(T-7.656f)*4.88f);
        Buffer[I]+=(S+Rain*Breath*.141f)*FMath::Min(1.f,T*.92f);
    }
}

void ACampusGuide::BeginStorm()
{
    if(!Walker||Storm)return;
    if(Walker->Gear)Walker->Gear->Suspend(true);
    SetPage(ECampusPage::Storm);
    bQuiet=false;bFree=false;
    NoticeTime=TravelFade=HintTime=0;
    Walker->SetFreeCamera(true);
    Walker->Lens->SetRelativeLocation(FVector(0,0,70));
    const int PreviousTime=TimeOfDay;
    TimeLight(1);TimeOfDay=PreviousTime;
    if(bLights){SwitchLamps();bLights=true;}
    for(auto& M:Glass)if(M)M->SetScalarParameterValue(TEXT("Evening"),.009f);
    for(auto& M:MessageBoards)if(M)M->SetScalarParameterValue(TEXT("Glow"),0.f);
    Storm=NewObject<UDreamStorm>(this);
    Storm->Enter(Walker);
    Airflow=0;
}
void ACampusGuide::EndStorm()
{
    if(!Storm)return;
    Storm->Exit();Storm=nullptr;
    Walker->Lens->ClearAdditiveOffset();
    TimeLight(TimeOfDay);
    if(bLights){bLights=false;SwitchLamps();}
    NoticeTime=0;
    HomeChoice=3;
    SetPage(ECampusPage::Cover);
}
void ACampusGuide::StormFrame(float Dt)
{
    if(!Storm)return;
    if(WasInputKeyJustPressed(EKeys::Escape)||WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)||WasInputKeyJustPressed(EKeys::RightMouseButton))
    {
        EndStorm();return;
    }
    if(Storm->Seconds>=UDreamStorm::After)
    {
        if(WasInputKeyJustPressed(EKeys::Enter)||WasInputKeyJustPressed(EKeys::SpaceBar)||WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
        {
            EndStorm();BeginStorm();return;
        }
    }
    Storm->Frame(FMath::Min(.087f,Dt));
}
void ACampusHud::StormOverlay()
{
    auto* V=Panel->Storm.Get();
    if(!V)return;
    auto Shade=[](int R,int G,int B,float A){FLinearColor F=FLinearColor::FromSRGBColor(FColor(R,G,B));F.A=A;return F;};
    const float C=W*.5f,T=V->Seconds;
    Box(0,0,W,H,Shade(8,13,21,.055f));
    if(V->FlashAmount>.006f)Box(0,0,W,H,Shade(182,218,255,V->FlashAmount*.057f));
    for(int I=0;I<2;I++)
    {
        const float A=(I?1.f:-1.f);
        const float L=.056f*H;
        float Size=H*.48f*V->Blind+L;
        Box(0,I?H-Size:0,W,Size,Shade(1,3,5,.99f));
        if(V->Blind>.002)
        {
            const float Start=I?H-Size:Size;
            for(int J=0;J<10;J++)Box(0,Start-A*(J+1)*6.f,W,6.1f,Shade(0,1,2,.87f*(1.f-J*.1f)*V->Blind));
        }
    }
    if(V->Blind>.01f)Box(0,0,W,H,Shade(0,1,2,V->Blind*.882f));
    const float PlaceAlpha=StormLab::Smooth(1.43f,2.76f,T)*(1-StormLab::Smooth(4.062f,5.55f,T));
    if(PlaceAlpha>0)
    {
        const auto Pale=Shade(219,228,226,PlaceAlpha);
        Sweep(19,H-193,544,114,Shade(5,10,17,PlaceAlpha*.68f),1);
        Glyph(TEXT("文华楼    一层"),85,H-158,17,Pale,false,EInkFont::Kai,true);
        Glyph(TEXT("化 学 实 验 室"),82,H-121,30,Pale,false,EInkFont::Kai,true);
    }
    if(V->Letter>0)
    {
        const FLinearColor Pearl=Shade(208,221,224,V->Letter*.896f);
        Glyph(TEXT("雨声未歇"),C,H-54,24,Pearl,true,EInkFont::Kai,true);
    }
}
