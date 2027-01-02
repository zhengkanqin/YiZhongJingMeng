#include "CampusHud.h"
#include "CampusBag.h"
#include "DreamBook.h"
#include "CampusGuide.h"
#include "CampusDoors.h"
#include "DreamPickup.h"
#include "DreamGear.h"
#include "DreamExam.h"
#include "ExamDesk.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Components/StaticMeshComponent.h"
#include "CampusPlaces.h"
#include "CampusMap.h"
#include "CampusRooms.h"
#include "CampusWalker.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Engine/Canvas.h"
#include "SceneView.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "HAL/FileManager.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "RHIGlobals.h"

namespace CampusInk
{
    FLinearColor Tone(uint32 Color,float A=1.f)
    {
        FLinearColor R=FLinearColor::FromSRGBColor(FColor((Color>>16)&255,(Color>>8)&255,Color&255,255));
        R.A=A;
        return R;
    }
    FLinearColor Alpha(FLinearColor Color,float A){Color.A*=A;return Color;}
    const auto Snow=Tone(0xFAFAF8),Silk=Tone(0xEBE8DE),Muted=Tone(0xBAB9B1);
    const auto Gold=Tone(0xDAB983),Pale=Tone(0xEFCE93),Ember=Tone(0xB63C27);
    const auto China=Tone(0x121312),Ash=Tone(0x1B1B1A);
    using enum EInkFont;
    float Ease(float T){return FMath::SmoothStep(0.f,1.f,T);}
    float LensFocus(const UCanvas* Canvas,float HalfWidth,float Fov)
    {
        // Use the actual projection, including UE's vertical FOV constraint
        // on screens wider or narrower than the camera's authored aspect.
        return Canvas->SceneView?HalfWidth*float(Canvas->SceneView->ViewMatrices.GetViewToClip().M[0][0]):
            HalfWidth/FMath::Tan(FMath::DegreesToRadians(Fov*.5f));
    }
    UTexture2D* Art(const TCHAR* Id)
    {
        const FSoftObjectPath Path(FString::Printf(TEXT("/Game/Campus/UI/%s.%s"),Id,Id));
        return Cast<UTexture2D>(Path.TryLoad());
    }
}
using namespace CampusInk;

void ACampusHud::LoadArt()
{
    FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("SystemRoot"))/TEXT("Fonts");
    FPaths::NormalizeDirectoryName(Root);
    auto Font=[this,&Root](const TCHAR* File,const TCHAR* Alternative)
    {
        const FString A=Root/File, B=Root/Alternative;
        auto& FS=IFileManager::Get();
        const FString Final=FS.FileExists(*A)?A:FS.FileExists(*B)?B:FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf");
        auto* Result=NewObject<UFont>(this);
        Result->FontCacheType=EFontCacheType::Runtime;
        Result->LegacyFontSize=18;
        Result->GetMutableInternalCompositeFont()=FCompositeFont(TEXT("Regular"),Final,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        return Result;
    };
    BodyFont=Font(TEXT("msyh.ttc"),TEXT("simsun.ttc"));
    BrushFont=Font(TEXT("STXINGKA.TTF"),TEXT("simkai.ttf"));
    KaiFont=Font(TEXT("simkai.ttf"),TEXT("simsun.ttc"));
    Numerals=Font(TEXT("BOOKOS.TTF"),TEXT("georgia.ttf"));
    Gate=Art(TEXT("T_NightGate"));Title=Art(TEXT("T_DreamTitle"));Ink=Art(TEXT("T_Ink"));
    bReady=true;
}
void ACampusHud::Box(float X,float Y,float Width,float Height,FLinearColor Color)
{
    if(Color.A>.002f)DrawRect(Color,X*S,Y*S,Width*S,Height*S);
}
void ACampusHud::Line(float X,float Y,float A,float B,FLinearColor Color,float Size)
{
    DrawLine(X*S,Y*S,A*S,B*S,Color,FMath::Max(1.f,Size*S));
}
void ACampusHud::Glyph(const FString& Value,float X,float Y,float Size,FLinearColor Color,bool Center,EInkFont Face,bool Shadow)
{
    if(Value.IsEmpty()||Color.A<.008f)return;
    UFont* Type=Face==EInkFont::Brush?BrushFont.Get():Face==EInkFont::Kai?KaiFont.Get():Face==EInkFont::Numeral?Numerals.Get():BodyFont.Get();
    const float Pt=FMath::Max(6.f,FMath::RoundToFloat(Size*S*.75f));
    FSlateFontInfo Font(Type,Pt);
    FCanvasTextItem Item(FVector2D(FMath::RoundToInt(X*S),FMath::RoundToInt(Y*S)),FText::FromString(Value),Font,Color);
    Item.bCentreX=Center;
    Item.bCentreY=true;
    if(Shadow)Item.EnableShadow(Tone(0x030405,Color.A*.83f),FVector2D(.72f*S,1.5f*S));
    Canvas->DrawItem(Item);
}
void ACampusHud::Script(const FString& Value,float X,float Y,float Size,FLinearColor Color,bool Center)
{
    Glyph(Value,X,Y,Size,Color,Center,EInkFont::Brush,true);
}
void ACampusHud::Tile(float X,float Y,float Width,float Height,float U,float V,float UW,float VH,FLinearColor Color,float Angle)
{
    if(!Ink||Color.A<.002f)return;
    DrawTexture(Ink,X*S,Y*S,Width*S,Height*S,(U+.5f)/1024,(V+.5f)/1024,(UW-1)/1024,(VH-1)/1024,
        Color,BLEND_Translucent,1.f,false,Angle,FVector2D(.5,.5));
}
void ACampusHud::Sweep(float X,float Y,float Width,float Height,FLinearColor Color,int Style,float Angle)
{
    const int Top[]={0,208,336},Size[]={204,122,42};
    if(Ink)Tile(X,Y,Width,Height,0,Top[Style],1024,Size[Style],Color,Angle);
    else Box(X,Y,Width,Height,Color);
}
void ACampusHud::Glow(float X,float Y,float R,FLinearColor Color)
{
    Tile(X-R,Y-R,2*R,2*R,264,640,256,256,Color);
}
void ACampusHud::Diamond(float X,float Y,float Size,FLinearColor Color,float Weight)
{
    Line(X-Size,Y,X,Y-Size,Color,Weight);Line(X,Y-Size,X+Size,Y,Color,Weight);
    Line(X+Size,Y,X,Y+Size,Color,Weight);Line(X,Y+Size,X-Size,Y,Color,Weight);
}
void ACampusHud::Ginkgo(float X,float Y,float Size,float Angle,FLinearColor Color)
{
    Tile(X-Size*.5f,Y-Size*.5f,Size,Size,827,640,192,192,Color,Angle);
}
void ACampusHud::Rule(float X,float Y,float Width,float Opacity)
{
    Tile(X,Y-.65f,Width,1.3f,0,989,1000,31,Alpha(Gold,Opacity));
}
void ACampusHud::Lock(float X,float Y,FLinearColor Color)
{
    const float B=5.3f;
    Line(X-B,Y-1,X+B,Y-1,Color,1.35f);
    Line(X-B,Y-1,X-B+.4f,Y+6,Color,1.3f);Line(X+B,Y-1,X+B-.4f,Y+6,Color,1.3f);
    Line(X-B+.4f,Y+6,X,Y+7.5f,Color,1.25f);Line(X,Y+7.5f,X+B-.4f,Y+6,Color,1.25f);
    Line(X-3.4f,Y-1,X-3.4f,Y-5,Color,1.45f);Line(X+3.4f,Y-1,X+3.4f,Y-5,Color,1.45f);
    Line(X-3.4f,Y-5,X,Y-7,Color,1.45f);Line(X,Y-7,X+3.4f,Y-5,Color,1.45f);
    Line(X,Y+1,X,Y+4,Color,1.4f);
}
void ACampusHud::Seal(float X,float Y,const FString& Label,float Width)
{
    const float High=Width*1.81f;
    Tile(X,Y,Width,High,0,640,256,256,Ember,-3.2f);
    for(int i=0;i<2;i++)Glyph(Label.Mid(i,1),X+Width*(i?.534f:.475f),Y+High*(i?.69f:.3f),Width*.76f,Tone(0xFFF2D7),true,Kai);
}
void ACampusHud::Field(float X,float Y,float Width,float Height,float U,float V,float UW,float VH,FLinearColor Color,float Angle)
{
    if(!FieldInk||Width<=0||Height<=0||Color.A<.002f)return;
    DrawTexture(FieldInk,X*S,Y*S,Width*S,Height*S,(U+.5f)/1024,(V+.5f)/1024,(UW-1)/1024,(VH-1)/1024,
        Color,BLEND_Translucent,1.f,false,Angle,FVector2D(.5,.5));
}
void ACampusHud::Mark(float X,float Y,float Width)
{
    if(Title)DrawTexture(Title,X*S,Y*S,Width*S,Width*.408889f*S,0,0,1,1,FLinearColor::White);
    else Script(TEXT("一中惊梦"),X,Y+.203f*Width,Width*.25f,Snow);
}
void ACampusHud::Backdrop(bool Dim)
{
    const float Ratio=1672.f/941.f;
    const float Width=FMath::Min(W*1.22f,FMath::Max(FMath::Min(W,H*1.983f),H*Ratio));
    const float Height=Width/Ratio;
    const float X=Width<W ? W-Width : (W-Width)*.67f;
    const float Y=(H-Height)*.22f;
    const auto Night=Tone(0x090D0F);
    if(X>0||Y>0||!Gate)Box(0,0,W,H,Night);
    if(Gate)DrawTexture(Gate,X*S,Y*S,Width*S,Height*S,0,0,1,1,
        Dim?Tone(0x777D80):Tone(0xEEEEEE),BLEND_Opaque);
    if(X>0)Tile(X-1,0,Width*.31f,H,0,937,1000,20,Night);
    if(Y>0)
    {
        const float R=Height*.16f;
        Tile(X+(Width-R)*.5f,Y+(R-Width)*.5f,R,Width,0,937,1000,20,Night,90);
        Tile(X+(Width-R)*.5f,Y+Height-(R+Width)*.5f,R,Width,0,963,1000,20,Night,90);
    }
    if(!Dim)
    {
        const float A=Time;
        // A small luminous core follows each lantern in the painting, independent of aspect.
        for(auto UV:{FVector2f(.498f,.497f),FVector2f(.546f,.494f),FVector2f(.831f,.47f),FVector2f(.884f,.468f)})
        {
            const float E=.155f+.046f*FMath::Sin(2.15f*A+30.6f*UV.X)+.018f*FMath::Sin(A*5.2f+61.f*UV.X);
            Glow(X+Width*UV.X,Y+Height*UV.Y,Width*.061f,Tone(0xFF8237,E));
        }
        for(int I=0;I<3;I++)
        {
            float U=.62f+I*.101f+.054f*FMath::Sin(A*.122f+I*4.6f);
            Tile(X+Width*(U-.31f),Y+Height*(.624f+I*.021f),Width*.58f,Height*.163f,0,384,1024,248,Tone(0xD5DADC,.33f),1.1f-I);
        }
        for(int K=0;K<26;K++)
        {
            const float Life=FMath::Frac(A*(.058f+(K%8)*.003f)+K*.38197f);
            const float U=FMath::Frac(K*.618f+.113f)+.022f*FMath::Sin(A*.41f+3.1f*K);
            const float V=.23f+FMath::Frac(K*.231f)*.72f-.174f*Life;
            const float B=FMath::Sin(PI*Life)*(.27f+.3f*FMath::Abs(FMath::Sin(K*5.f+.77f*A)));
            const float Size=(2.2f+K%4)*.67f;
            Tile(W*U,H*V,Size,Size,828,846,60,60,Tone(0xFFDA91,B),K*23.f+A*25.f);
        }
        // Leaves are individually drawn sprites, independent of the static painting.
        for(int K=0;K<6;K++)
        {
            const float T=FMath::Frac(.038f*A+K*.38197f);
            const float U=.39f+.54f*FMath::Frac(K*.48f+.186f)+.045f*FMath::Sin(T*17.f+K);
            const float V=.006f+.87f*T;
            const float C=FMath::Sin(PI*T);
            const float WidthScale=.11f+.89f*FMath::Abs(FMath::Sin(22.f*T+K));
            const float Size=7.f+(K%3)*4;
            Tile(X+Width*U,Y+Height*V,Size*WidthScale,Size,827,640,192,192,Tone(0xE3A554,.8f*C),110.f+T*427.f+K*33.f);
        }
    }
    else
    {
        Box(0,0,W,H,Tone(0x080B0E,.76f));
        Tile(0,0,W,H,528,640,288,288,Tone(0x806749,.058f));
    }
}
bool ACampusHud::Active(int Id,float X,float Y,float Width,float Height,int Select)
{
    if(!bBlocked&&Id>=CampusBag::Cell&&Panel->Page==ECampusPage::Walk&&Panel->Walker->Gear->bWheel)
        BagActions.Add({Id,FBox2D(FVector2D(X,Y),FVector2D(X+Width,Y+Height))});
    if(!bBlocked&&Mx>=X&&Mx<X+Width&&My>=Y&&My<Y+Height)
    {
        Hovered=Id;
        if(Panel->bPointer&&Select>=0)Panel->Focus(Select);
        return Panel->bPointer;
    }
    return false;
}
void ACampusHud::Chevron(float X,float Y,bool Right,FLinearColor Color)
{
    const float A=Right?3.2f:-3.2f;
    Line(X-A,Y-6,X+A,Y,Color,1.4f);Line(X-A,Y+6,X+A,Y,Color,1.4f);
}
void ACampusHud::Action(int Id,const FString& Caption,float X,float Y,float Width,bool Lit,int Select)
{
    const bool Hot=Active(Id,X,Y-23,Width,46,Select);
    const bool Focus=Hot||Lit;
    if(Focus)Sweep(X-13,Y-25,Width+26,51,Tone(0xE7D5B0),0);
    else {Rule(X,Y-22,Width,.41f);Rule(X,Y+22,Width,.41f);}
    Glyph(Caption,X+Width*.5f,Y,21,Focus?China:Silk,true,Kai,!Focus);
}
void ACampusHud::Cover()
{
    using namespace DreamMenu;
    Backdrop(false);
    const float Start=FMath::Max(.068f*W,(W-1784)*.66f);
    const float X=Start+191, Base=(H-900)*.5f;
    const float Intro=Panel->bIsTest?1.f:Ease(Panel->PageTime*2.05f);
    Mark(Start-20,Base+99+(1-Intro)*9,421);
    Seal(Start+412,Base+177,TEXT("枝江"),30);
    const float A=Base+362;
    auto ItemY=[A](int I){return A+I*70.f+(I>=int(EEntry::Settings)?31.f:0.f);};
    for(int I=0;I<Count;I++)Active(Home+I,X-163,ItemY(I)-32,326,64,I);
    const float Pulse=.5f+.5f*FMath::Sin(2.3f*Time);
    for(int I=0;I<Count;I++)
    {
        const auto& Entry=Entries[I];
        const bool Focus=I==Panel->Choice;
        const bool Closed=Entry.Route==ERoute::Reserved;
        float Y=ItemY(I);
        const FString Label(Entry.Label);
        if(Entry.Id==EEntry::Settings)
        {
            Rule(X-127,Y-51,112,.69f);Rule(X+15,Y-51,112,.69f);
            Diamond(X,Y-51,4,Alpha(Gold,.72f));Diamond(X,Y-51,1.25f,Gold);
        }
        if(Focus)
        {
            const float T=Ease(Panel->FocusAge*5.7f);
            const float D=194+T*21;
            Sweep(X-D,Y-41,2*D,82,Tone(0xC29E68,.38f+.084f*Pulse));
            Sweep(X-D+12,Y-36,2*D-18,73,Tone(0xD8C49C,.91f));
            Sweep(X-D-12,Y-29,2*D+16,11,Tone(0xFFDB99,.81f),2,-.8f);
            Sweep(X-D+16,Y+23,2*D-8,10,Tone(0xDFC494,.79f),2,-.68f);
            Glow(X-134,Y,42,Tone(0xFFE7A8,.23f+.16f*Pulse));
            Diamond(X-133,Y,9.3f,China,1.15f);
            Diamond(X-133,Y,4.1f,China,2.6f);
            Line(X-161,Y,X-143,Y,Alpha(China,.75f),1.2f);
            if(!Closed){Diamond(X+133,Y,6.7f,China,1.2f);Line(X+140,Y,X+162,Y,Alpha(China,.75f));}
        }
        const float Span=Label.Len()==2?63.f:41.f;
        auto Color=Focus?Tone(0x161710):Closed?Tone(0xCACBC4):Silk;
        if(Entry.Id==EEntry::Demo)
            Glyph(Label,X,Y-1,Focus?36:33,Color,true,Kai,!Focus);
        else for(int J=0;J<Label.Len();J++)
        {
            const float U=X+(J-(Label.Len()-1)*.5f)*Span;
            Glyph(Label.Mid(J,1),U,Y-1,Focus?36:33,Color,true,Kai,!Focus);
        }
        if(Closed)Lock(X+132,Y,Focus?China:Alpha(Muted,.78f));
    }
    const float F=H-48;
    Glyph(TEXT("V  0 . 5 . 0"),W-97,F,14,Alpha(Silk,.73f),true,Numeral,true);
    if(!Panel->bIsTest && Intro<1)Box(0,0,W,H,Tone(0x050708,(1-Intro)*.89f));
}
void ACampusHud::Modal()
{
    using namespace DreamMenu;
    const bool Exit=Panel->Dialog==EDialog::Quit;
    const float T=Ease(Panel->DialogAge*7.5f);
    const float C=W*.5f,D=H*.5f+(1-T)*10;
    Box(0,0,W,H,Tone(0x030505,.72f*T));
    Sweep(C-550,D-180,1100,364,Tone(0x0B0C0C,.84f),1);
    Sweep(C-467,D-171,934,345,Tone(0x121312,.99f));
    Tile(C-318,D-111,636,220,528,640,288,288,Tone(0xCABB9B,.036f));
    Rule(C-335,D-108,296);Rule(C+39,D-108,296);
    Rule(C-335,D+112,670);
    Ginkgo(C,D-109,36,-17,Gold);
    if(!Exit)
    {
        Script(Entries[Panel->HomeChoice].Label,C,D-52,43,Snow,true);
        Glyph(TEXT("暂未开放"),C,D,23,Muted,true,Kai);
        Action(Cancel,TEXT("返  回"),C-87,D+65,174,true,0);
    }
    else
    {
        Script(TEXT("退出游戏"),C,D-52,43,Snow,true);
        Glyph(TEXT("确定要退出《一中惊梦》吗？"),C,D,22,Muted,true,Kai);
        Active(Cancel,C-199,D+42,174,46,0);
        Active(Confirm,C+25,D+42,174,46,1);
        Action(Cancel,TEXT("取  消"),C-199,D+65,174,Panel->ConfirmChoice==0,0);
        Action(Confirm,TEXT("退  出"),C+25,D+65,174,Panel->ConfirmChoice==1,1);
    }
}

void ACampusHud::Book()
{
    using namespace CampusPlaces;
    if(Panel->bMapMode){LargeMap();return;}
    Backdrop(true);
    if(!Atlas)Atlas=Art(TEXT("T_Album"));
    const auto Page=Panel->PageNumber;
    const float X=(W-1236)*.5f,Y=(H-808)*.5f;
    const TCHAR* Chapters[]={TEXT("旧日片段"),TEXT("教学楼里"),TEXT("放学路上"),TEXT("重走校园"),TEXT("窗里窗外"),TEXT("拾级而上")};
    static_assert(UE_ARRAY_COUNT(Chapters)==Pages);
    Script(TEXT("地点相册"),X+13,Y+41,54,Snow);
    Seal(X+243,Y+18,TEXT("留影"),23);
    Glyph(FString::Printf(TEXT("已留影    %02d / %02d"),Panel->StampCount(),Count),X+307,Y+47,19,Muted,false,Kai);
    Action(4,TEXT("返回"),X+1083,Y+45,145);
    Rule(X-51,Y+91,1338,.86f);
    Glyph(FString::Printf(TEXT("%02d"),Page+1),X+22,Y+127,21,Gold,false,Numeral);
    Diamond(X+72,Y+127,4,Gold);
    Glyph(Chapters[Page],X+98,Y+127,25,Silk,false,Kai);
    Action(14,Panel->bShowMine?TEXT("查看原景"):TEXT("我的留影"),X+1055,Y+126,174);
    const float A0=X+17, B0=Y+168;
    for(int I=0;I<6;I++)
    {
        const float A=A0+(I%3)*408,B=B0+(I/3)*267;
        Active(20+Page*6+I,A,B,386,247,I);
    }
    for(int I=0;I<6;I++)
    {
        const int Index=Page*6+I;
        const auto& Place=Stops[Index];
        const bool Focus=Panel->Choice==I;
        const float A=A0+(I%3)*408,B=B0+(I/3)*267-(Focus?4.f*Ease(Panel->FocusAge*7.f):0.f);
        const bool Collected=(Panel->StampMask&(1ull<<Index))!=0;
        if(Focus)
        {
            Box(A-2,B-2,390,251,Gold);
            Glow(A+192,B+256,61,Tone(0xFFD299,.128f));
        }
        Box(A,B,386,247,Focus?Tone(0xDBCCA8):Tone(0x202121));
        UTexture2D* Photo=Panel->bShowMine && Panel->Cards.IsValidIndex(Index)?Panel->Cards[Index].Get():nullptr;
        if(Photo)
        {
            const float Ratio=float(Photo->GetSizeX())/FMath::Max(1,Photo->GetSizeY());
            const float Aim=378.f/186.f;
            const float SX=FMath::Min(1.f,Aim/Ratio),SY=FMath::Min(1.f,Ratio/Aim);
            DrawTexture(Photo,(A+4)*S,(B+4)*S,378*S,186*S,.5f-.5f*SX,.5f-.5f*SY,SX,SY,FLinearColor::White,BLEND_Opaque);
        }
        else if(Atlas)
        {
            constexpr float Rows=Count/3.f;
            const float U=float(Index%3)/3.f,V=float(Index/3)/Rows;
            DrawTexture(Atlas,(A+4)*S,(B+4)*S,378*S,186*S,U+.0003f,V+.0003f,1.f/3-.0006f,1.f/Rows-.0006f,FLinearColor::White,BLEND_Opaque);
        }
        else Ginkgo(A+193,B+93,64,-17,Muted);
        if(!Focus)Box(A+4,B+4,378,186,Tone(0x10161A,.17f));
        if(Collected)Seal(A+342,B+12,TEXT("已录"),27);
        const auto C=Focus?China:Silk;
        Glyph(FString::FromInt(I+1),A+30,B+217,20,Focus?China:Gold,true,Numeral);
        Line(A+53,B+207,A+53,B+228,Alpha(C,.38f));
        Glyph(Place.Name,A+76,B+218,23,C,false,Kai);
        if(Focus)Chevron(A+354,B+218,true,China);
        else Glyph(FString::Printf(TEXT("%02d"),Index+1),A+351,B+218,15,Muted,true,Numeral);
    }
    Rule(X-49,Y+711,1334,.76f);
    Action(5,TEXT("上一页"),X+737,Y+761,149);
    for(int I=0;I<Pages;I++)
    {
        const float A=X+912+I*27;
        Diamond(A,Y+761,I==Page?6.5f:4.f,I==Page?Pale:Muted,1.12f);
        if(I==Page)Diamond(A,Y+761,2.7f,Pale,3);
    }
    Action(6,TEXT("下一页"),X+1070,Y+761,149);
}
void ACampusHud::Guide()
{
    using namespace DreamMenu;
    Backdrop(true);
    if(Panel->bBindings){BindingPanel();return;}
    const float X=(W-1228)*.5f,Y=(H-804)*.5f;
    const bool Pause=Panel->Previous==ECampusPage::Walk;
    Script(TEXT("设 置"),X+14,Y+43,58,Snow);
    Seal(X+179,Y+20,TEXT("一中"),24);
    if(Pause)Glyph(TEXT("游览模式"),X+233,Y+50,21,Muted,false,Kai);
    Action(4,Pause?TEXT("继续游览   Esc"):TEXT("返回首页   Esc"),X+1020,Y+44,196);
    Rule(X-43,Y+98,1314,.86f);
    Glyph(TEXT("画面与声音"),X+31,Y+158,26,Gold,false,Kai);
    Glyph(TEXT("游览与操作"),X+687,Y+158,26,Gold,false,Kai);
    Line(X+614,Y+156,X+614,Y+555,Alpha(Gold,.28f));
    Ginkgo(X+614,Y+143,21,-28,Gold);
    for(int I=0;I<LinkCount;I++)Active(LinkAt(I,Pause).Action,X+20+I*244,Y+696,207,46,RowCount+I);
    for(int I=0;I<RowCount;I++)
    {
        const float A=X+17+656*(I/4),B=Y+239+I%4*90;
        const bool Keys=Rows[I].Action==19;
        if(Keys)Active(AdjustRight+I,A,B-32,544,64,I);
        else
        {
            Active(AdjustLeft+I,A,B-32,390,64,I);
            Active(AdjustRight+I,A+390,B-32,154,64,I);
        }
        const bool Focus=Panel->Choice==I;
        const auto C=Focus?China:Silk;
        if(Focus)Sweep(A-38,B-37,633,76,Tone(0xE4D1AA));
        else Rule(A-5,B+42,559,.28f);
        Glyph(Rows[I].Label,A+16,B,25,C,false,Kai);
        Glyph(Panel->ValueLabel(I),A+390,B,24,Focus?China:Pale,true,Kai);
        for(int D:{-1,1})
        {
            if(Keys&&D<0)continue;
            const int Hit=(D<0?AdjustLeft:AdjustRight)+I;
            const bool Hot=Hit==Hovered&&Panel->bPointer;
            Chevron(A+390+D*119,B,D>0,Hot&&Focus?Tone(0xA33923):Focus?China:Muted);
        }
    }
    const TCHAR* Help[]={TEXT("均衡档按负载调节渲染分辨率，精细档保留高质量光影。"),TEXT("游览时生效。菜单最高为 60 帧。"),TEXT("在游览界面显示实际帧率，拍照时自动隐藏。"),TEXT("控制风声、鸟鸣、脚步声与菜单音效。"),TEXT("调整转动视角的速度。"),TEXT("在斜阳、薄暮、晴昼和深夜之间切换。"),TEXT("统一调整室内照明。墙面开关可单独控制房间。"),TEXT("自定义移动、交互和装备使用的键盘与鼠标按键。")};
    static_assert(UE_ARRAY_COUNT(Help)==RowCount);
    if(Panel->Choice<RowCount)
    {
        const bool Adaptive=GRHISupportsDynamicResolution&&Panel->bControlBudget;
        Diamond(X+38,Y+615,4,Gold);
        Glyph(Panel->Choice==0&&!Adaptive?TEXT("流畅档降低渲染开销，精细档保留高质量光影。"):Help[Panel->Choice],X+58,Y+615,19,Muted,false,Kai);
    }
    Rule(X-43,Y+670,1314,.75f);
    for(int I=0;I<LinkCount;I++)
    {
        const int K=RowCount+I;
        const auto Link=LinkAt(I,Pause);
        Action(Link.Action,Link.Label,X+20+I*244,Y+719,207,Panel->Choice==K,K);
    }
    Glyph(TEXT("W / S   选择       A / D   调整       Enter   确认"),X+27,Y+788,16,Muted);
    Glyph(TEXT("更改自动保存"),X+1086,Y+788,18,Muted,false,Kai);
}
void ACampusHud::BindingPanel()
{
    using namespace CampusKeys;
    const float X=(W-1228)*.5f,Y=(H-804)*.5f;
    const bool Listen=Panel->bListening,Reset=Panel->bConfirmDefaults;
    const int Group=Panel->BindingGroup;
    const auto Rows=Bindings(Group);
    Script(TEXT("按键绑定"),X+14,Y+43,54,Snow);
    Seal(X+256,Y+21,TEXT("操作"),23);
    Action(Back,Listen||Reset?TEXT("取消   Esc"):TEXT("返回设置   Esc"),X+1020,Y+44,196);
    Rule(X-43,Y+98,1314,.86f);
    for(int Tab=0;Tab<GroupCount;Tab++)
    {
        const float A=X+19+Tab*272;
        const bool Hot=Active(GroupAction+Tab,A,Y+118,231,57);
        const bool On=Tab==Group;
        if(On)Sweep(A-17,Y+119,270,60,Tone(0xE4D1AA));
        Glyph(Groups[Tab],A+115,Y+146,23,On?China:Hot?Pale:Silk,true,Kai);
    }
    Glyph(TEXT("Q / E   切换分类"),X+1027,Y+146,17,Muted);
    const int Half=Rows.Num()/2;
    for(int I=0;I<Rows.Num();++I)
    {
        const auto& B=Rows[I];
        const float A=X+22+654*(I/Half),D=Y+227+60*(I%Half);
        if(Active(RowAction+I,A,D-26,535,52)&&!Listen&&!Reset&&Panel->BindingFocus!=I)
        {
            Panel->BindingFocus=I;
            Panel->MenuTone(0);
        }
        const bool On=Panel->BindingFocus==I;
        const bool Changed=Panel->KeyFor(B.Default)!=B.Default;
        if(On)Sweep(A-32,D-29,615,59,Listen?Tone(0xA33720):Tone(0xE6D6B5));
        else Rule(A,D+28,542,.22f);
        const auto Color=On&&!Listen?China:Silk;
        if(Changed)Diamond(A+3,D,3.5f,On&&!Listen?Ember:Gold,2.f);
        Glyph(B.Label,A+20,D,22,Color,false,Kai);
        const auto Label=Listen&&On?FString(TEXT("请按新键")):Panel->KeyLegend(B.Default);
        Glyph(Label,A+431,D,Label.Len()>9?15:20,On?Color:Changed?Pale:Silk,true,Body);
    }
    Rule(X-43,Y+661,1314,.75f);
    const FString Note=Reset?TEXT("再次确认将恢复全部按键，按 Esc 取消。"):
        Listen?TEXT("按下键盘按键或鼠标按钮。若按键已占用，两项操作将交换按键。"):
        Panel->BindingNote.IsEmpty()?FString(TEXT("单击操作或按回车修改。已改动的操作会显示菱形标记。")):Panel->BindingNote;
    Glyph(Note,X+32,Y+716,20,Listen||Reset?Pale:Silk,false,Kai);
    if(!Listen)Action(Restore,Reset?TEXT("确认恢复"):TEXT("恢复默认"),X+1013,Y+716,198,Reset);
    Glyph(TEXT("方向键   选择       Enter   修改       Delete   恢复默认"),X+30,Y+787,16,Muted);
    Glyph(TEXT("更改自动保存"),X+1086,Y+787,18,Muted,false,Kai);
}
void ACampusHud::InteractKey(float X,float Y)
{
    const FString Key=Panel->KeyLegend(EKeys::E);
    const bool Wide=Key.Len()>1;
    const float Pulse=.5f+.5f*FMath::Sin(Time*3.7f);
    Glow(X,Y,44,Alpha(China,.84f));
    const float Radius=Wide?FMath::Clamp(Key.Len()*8.f+23,46.f,112.f):37.f;
    Sweep(X-Radius,Y-23,Radius*2,47,Tone(0x0B1112,.95f),0,-4.f);
    if(Wide)
    {
        Rule(X-Radius+12,Y-20,Radius*2-24,.78f);
        Rule(X-Radius+12,Y+20,Radius*2-24,.78f);
    }
    else
    {
        Diamond(X,Y,22,Alpha(China,.89f),3.6f);
        Diamond(X,Y,22,Alpha(Pale,.83f+.17f*Pulse),1.55f);
    }
    Glyph(Key,X,Y-.5f,Wide?17:22,Snow,true,Body,true);
}

void ACampusHud::BookOverlay()
{
    auto* Spirit=Panel->Books.Get();
    const auto& Info=Spirit->Leaf();
    const float X=W*.5f,Y=H*.5f,T=Spirit->Age;
    const float Left=Spirit->Status;
    const auto Accent=Tone(Info.Color),Light=FMath::Lerp(Accent,Pale,.38f);
    const bool Trial=Spirit->bTrial;
    if(Spirit->Impact>0)Box(0,0,W,H,Alpha(Accent,.28f*Spirit->Impact));
    if(Spirit->Cursed(0))
    {
        const float A=Ease(Left/Info.Duration*1.4f);
        for(int I=0;I<7;I++)
            Sweep(X-510+170*FMath::Cos(I*3.2f),Y-193+83*FMath::Sin(I*5.3f),912,384,
                Tone(0x120D11,A*.48f),0,31*I);
    }
    const bool Casting=T>=ADreamBook::Wind&&T<ADreamBook::Release;
    const TCHAR* ActionName=Spirit->Down>0?TEXT("散页重聚"):Spirit->bEvaded?TEXT("未命中"):
        Spirit->bStruck?TEXT("命中"):Casting?TEXT("蓄势"):T>=ADreamBook::Release?TEXT("出招"):TEXT("巡游");
    const float Fill=Casting?(T-ADreamBook::Wind)/(ADreamBook::Release-ADreamBook::Wind):Spirit->HP*.01f;
    Sweep(-116,5,615,Trial?171:281,Tone(0x080B12,.81f),0);
    if(Trial)
    {
        const bool Range=Spirit->Test==ADreamBook::ETest::Range;
        const bool Dummy=Spirit->Test==ADreamBook::ETest::Dummy;
        Glyph(TEXT("Enter   回到演示       Esc   返回校园"),W-229,49,18,Silk,true,Body,true);
        Glyph(Range?TEXT("F1   切换到试战"):Dummy?TEXT("F1   切换到空场"):TEXT("F1   切换到固定靶"),W-223,85,18,Pale,true,Body,true);
        if(Range)
        {
            Glyph(TEXT("测试 DEMO    /    空场"),46,49,25,Silk,false,Kai,true);
            Glyph(Panel->KeyLegend(EKeys::N)+TEXT("   放置或收回练习靶"),46,86,19,Pale,false,Body,true);
            return;
        }
        Glyph(FString::Printf(TEXT("%s  ·  %s"),Info.Name,Info.Spell),46,49,28,Silk,false,Kai,true);
        Glyph(Dummy?TEXT("固定靶  ·  击倒后自动重生"):Info.Counter,46,86,19,Pale,false,Body,true);
    }
    else
    {
        for(int I=0;I<25;I++)
        {
            Box(0,H-(I+1)*9,W,9.1f,Tone(0x060911,.94f*Ease(1-I*.04f)));
            Box(0,I*6,W,6.1f,Tone(0x060911,.61f*Ease(1-I*.04f)));
            Box(I*17,0,17.1f,H,Tone(0x060911,.88f*Ease(1-I*.037f)));
        }
        Sweep(-69,126,504,341,Tone(0x060911,.73f),0);
        Glyph(TEXT("测试 DEMO     /     书灵图鉴"),63,58,20,Pale,false,Body,true);
        Script(Info.Name,59,131,78,Silk);
        Seal(229,99,TEXT("书灵"),32);
        Rule(63,191,296,.65f);
        Glyph(Info.Spell,63,236,35,Light,false,Kai,true);
        Glyph(Info.Counter,63,280,22,Silk,false,Body,true);
        Glyph(FString::Printf(TEXT("%s   ·   %.1f 秒"),Info.Affliction,Info.Duration),63,337,26,Light,false,Kai,true);
        Glyph(Info.Effect,63,377,21,Silk,false,Body,true);
        Glyph(TEXT("Esc   返回校园"),W-128,57,20,Silk,true,Body,true);
        Glyph(FString::Printf(TEXT("0%d    /    09"),Spirit->Subject+1),W-126,116,26,Light,true,Numeral,true);
        for(int I=0;I<ADreamBook::Count;I++)
        {
            const bool Pick=Spirit->Subject==I;
            Diamond(X+(I-4)*29,H-107,Pick?6:3.7,Pick?Light:Alpha(Silk,.6f),Pick?3:1);
        }
        Glyph(FString::Printf(TEXT("←  →   切换学科         左键拖动   旋转         空格   %s         R   重播         Enter   进入试战"),Spirit->bFrozen?TEXT("继续"):TEXT("暂停")),X,H-51,21,Silk,true,Body,true);
    }
    const float Row=Trial?56.f:H-178;
    Sweep(X-207,Row-26,414,75,Tone(0x080A13,.76f),1);
    const FString State=Trial?FString::Printf(TEXT("%s    ·    %.0f / 100"),Spirit->Test==ADreamBook::ETest::Dummy?TEXT("固定靶"):ActionName,Spirit->HP):
        FString::Printf(TEXT("%s    ·    %s"),ActionName,Info.Spell);
    Glyph(State,X,Row,22,Silk,true,Kai,true);
    Box(X-128,Row+22,256,3,Tone(0x08090D,.74f));
    if(Fill>.001f)Box(X-128,Row+22,256*Fill,3,Casting?Pale:Accent);
    if(Left>0)
    {
        const float At=Trial?123.f:H-214;
        Sweep(X-260,At-32,520,73,Tone(0x080A12,.96f),1);
        Glyph(FString::Printf(TEXT("%s    %.1f s    %s"),Info.Affliction,Left,Info.Effect),X,At,21,Light,true,Body,true);
    }
}

void ACampusHud::Walk()
{
    if(!Panel->bInLakeStudy)MiniMap();
    const auto Target=Panel->FindInteraction();
    FVector2D Screen;
    const auto* Gear=Panel->Walker->Gear.Get();
    const bool MarkItems=Gear->Aim<.35f&&Gear->SmokeBlind<.35f;
    const bool Pickup=Target.Kind==FCampusInteraction::Pickup;
    if(!Pickup&&MarkItems)
    {
        const auto Hint=Panel->FindPickup(true);
        if(Hint.Kind==FCampusInteraction::Pickup&&Panel->ProjectWorldLocationToScreen(Hint.Anchor,Screen,true))
        {
            const float X=Screen.X/S,Y=Screen.Y/S-20;
            const float A=.78f+.19f*FMath::Sin(3.f*Time);
            Glow(X,Y,21,Alpha(China,.66f));
            Diamond(X,Y,6.5f,Alpha(China,A),3.7f);
            Diamond(X,Y,6.5f,Alpha(Pale,A),1.7f);
            Diamond(X,Y,1.6f,Alpha(Snow,A),1.75f);
        }
    }
    if(Target.Kind!=FCampusInteraction::None&&(!Pickup||MarkItems)&&Panel->ProjectWorldLocationToScreen(Target.Anchor,Screen,true))
    {
        const float X=Screen.X/S,Y=Screen.Y/S;
        if(X>26&&X<W-26&&Y>0&&Y<H)
        {
            // Leave the object and aiming reticle visible. At the top of the
            // view hang the badge below the point instead of clipping it.
            const auto* Prop=Pickup?Panel->NearLoot.FindChecked(Target.Index).Get():nullptr;
            float Above=Y-20,Below=Y+20;
            if(Prop)
            {
                // Project the oriented bounds so a vertical sword, broom or
                // shotgun stays readable under the brushwork at close range.
                const auto& Box=Prop->LocalItemBounds();
                for(int Corner=0;Corner<8;++Corner)
                {
                    const FVector Local(Corner&1?Box.Max.X:Box.Min.X,Corner&2?Box.Max.Y:Box.Min.Y,Corner&4?Box.Max.Z:Box.Min.Z);
                    FVector2D Edge;
                    if(!Panel->ProjectWorldLocationToScreen(Prop->GetActorTransform().TransformPosition(Local),Edge,true))continue;
                    Above=FMath::Min(Above,float(Edge.Y/S)-6);
                    Below=FMath::Max(Below,float(Edge.Y/S)+6);
                }
            }
            const float Dir=Above<90.f&&Below<H-100.f?1.f:-1.f;
            const float StartY=Dir>0?Below:Above;
            const float At=FMath::Clamp(StartY+Dir*(Prop?56.f:38.f),36.f,H-36.f);
            Line(X,StartY,X,At-Dir*22,Alpha(China,.78f),3);
            Line(X,StartY,X,At-Dir*22,Pale,1.25f);
            Diamond(X,StartY,2.1f,Pale,1.7f);
            if(Prop)
            {
                const int Slot=Prop->Slot;
                const bool Full=Gear->Stock[Slot]>=DreamGear::StackLimit(Slot);
                const FString Name=DreamGear::Item(Slot).Name;
                const FString Key=Panel->KeyLegend(EKeys::E);
                const float KeyR=Key.Len()>1?FMath::Clamp(Key.Len()*8.f+23,46.f,112.f):37.f;
                const float Half=KeyR+Name.Len()*10.f+61.f;
                const float Start=FMath::Clamp(X-Half,8.f,W-2*Half-8.f);
                Sweep(Start-36,At-34,2*Half+72,73,Tone(0x070C0D,.94f),1);
                InteractKey(Start+KeyR,At);
                Glyph(Full?TEXT("已满"):TEXT("拾取"),Start+2*KeyR+24,At,19,Full?Tone(0xFF9875):Pale,true,Kai,true);
                Glyph(Name,Start+2*KeyR+64,At,22,Silk,false,Kai,true);
            }
            else InteractKey(X,At);
        }
    }
    if(Panel->NoticeTime>0)
    {
        const float O=Ease(Panel->NoticeTime*3.f);
        const float D=Panel->HintTime>0?H-181:H-144;
        const float B=FMath::Clamp(float(Panel->Notice.Len()*22+156),393.f,1000.f);
        Sweep((W-B)*.5f,D-30,B,62,Tone(0x020507,.84f*O),1);
        Glyph(Panel->Notice,W*.5f,D,21,Alpha(Silk,O),true,Kai,true);
    }
}

void ACampusHud::PlayerArrow(float X,float Y,float Scale)
{
    const float A=Panel->GetControlRotation().Yaw;
    Glow(X,Y,22*Scale,Tone(0x56DFC5,.48f));
    Field(X-14*Scale,Y-14*Scale,28*Scale,28*Scale,396,606,122,119,Tone(0x071517),A);
    Field(X-11.3f*Scale,Y-11.3f*Scale,22.6f*Scale,22.6f*Scale,396,606,122,119,Tone(0xC2FFF2),A);
}
void ACampusHud::MiniMap()
{
    using namespace CampusMap;
    if(!Chart||!Chart->GetResource())return;
    const float X=W-130.f,Y=129.f,R=92.f;
    const auto P=Panel->Walker->GetActorLocation();
    const FVector2D Pos=UV(P);
    const double Range=Panel->bFree?146.:82.;
    // A local, north-up crop of the chart. Never render a second 3D scene.
    const FVector2D Radius(Range/Width,Range/Height);
    const FVector2D Center(FMath::Clamp(Pos.X,Radius.X,1.-Radius.X),FMath::Clamp(Pos.Y,Radius.Y,1.-Radius.Y));
    const FVector2D Origin(X,Y);
    Glow(X,Y,172,Tone(0x030706,.8f));
    constexpr int Steps=72;
    TArray<FCanvasUVTri> Tris;
    Tris.SetNumUninitialized(Steps);
    FVector2D A(1,0);
    for(int I=0;I<Steps;I++)
    {
        float Sn,Cs;
        FMath::SinCos(&Sn,&Cs,float(I+1)*(2*PI/Steps));
        const FVector2D B(Cs,Sn);
        auto& T=Tris[I];
        T.V0_Pos=Origin*S;T.V1_Pos=(Origin+A*R)*S;T.V2_Pos=(Origin+B*R)*S;
        T.V0_UV=Center;T.V1_UV=Center+A*Radius;T.V2_UV=Center+B*Radius;
        T.V0_Color=FLinearColor::White;T.V1_Color=T.V2_Color=FLinearColor(.78f,.82f,.82f,.945f);
        A=B;
    }
    FCanvasTriangleItem Disc(Tris,Chart->GetResource());
    Disc.BlendMode=SE_BLEND_Translucent;
    Canvas->DrawItem(Disc);
    Field(X-114,Y-114,228,228,0,740,280,280,Tone(0x101314,.95f));
    Field(X-112,Y-112,224,224,0,740,280,280,Tone(0xD9C09B,.87f),-11.f);
    Field(X-108,Y-108,216,216,0,740,280,280,Tone(0x121815,.82f));
    Glyph(TEXT("北"),X,Y-101,15,Snow,true,Kai,true);
    const auto Offset=[&](FVector2D V){return ((V-Center)/Radius)*R;};
    FVector2D You=Offset(Pos);
    const double Limit=R-9.;
    if(You.SizeSquared()>Limit*Limit)You=You.GetSafeNormal()*Limit;
    for(const auto& Area:Areas)
    {
        const FVector2D D=Offset(UV(Area.Center()));
        if(D.SizeSquared()>FMath::Square(R-12.f)||(D-You).SizeSquared()<250.)continue;
        Diamond(X+D.X,Y+D.Y,3.4f,China,3.1f);
        Diamond(X+D.X,Y+D.Y,3.4f,Pale,1.4f);
    }
    PlayerArrow(X+You.X,Y+You.Y,1.03f);
}

void ACampusHud::LargeMap()
{
    using namespace CampusMap;
    Backdrop(true);
    Box(0,0,W,H,Tone(0x070F10,.68f));
    const float C=W*.5f,D=H*.5f;
    const float X=C-630.f,Y=D-308.f,U=880.f,V=672.f,L=C+292.f;
    const auto P=Panel->Walker->GetActorLocation();
    const int Chosen=FMath::Clamp(Panel->Choice,0,CampusPlaces::Count-1);
    const int Region=AreaFor(Chosen);
    const auto& Area=Areas[Region];
    auto MapPoint=[&](const FVector& At)
    {
        const FVector2D T=UV(At);
        return FVector2D(X+U*FMath::Clamp(T.X,.014,.986),Y+V*FMath::Clamp(T.Y,.02,.98));
    };
    Script(TEXT("校园地图"),X,D-365,49,Snow);
    Seal(X+212,D-387,TEXT("枝江"),23);
    Glyph(CampusPlaces::Label(P),X+303,D-362,19,Silk,false,Kai,true);
    PlayerArrow(X+279,D-362,.84f);
    Action(4,TEXT("返回"),C+491,D-365,139);
    Rule(X-26,Y-14,1314,.87f);
    if(Chart)DrawTexture(Chart,X*S,Y*S,U*S,V*S,0,0,1,1,Tone(0xF9F4E5),BLEND_Opaque);
    Tile(X,Y,U,V,528,640,288,288,Tone(0x9E8B62,.092f));
    const FVector2D You=MapPoint(P);
    for(int I=0;I<NumAreas;I++)
    {
        const auto& Node=Areas[I];
        const auto Dot=MapPoint(Node.Center());
        const float RowWidth=FCString::Strlen(Node.Name)*19+30;
        const bool Near=FMath::Abs(You.X-Dot.X)<RowWidth*.5+12&&FMath::Abs(You.Y-Dot.Y)<28.;
        const float LX=Dot.X,LY=Dot.Y+(Near?(Dot.Y>Y+V-58?-35.f:35.f):0.f);
        const bool Hot=Active(AreaAction+I,LX-RowWidth*.5f,LY-19,RowWidth,38);
        const bool Lit=I==Region||Hot;
        if(Near)Line(Dot.X,Dot.Y,LX,LY,Tone(0xE6D9B2),1.f);
        Sweep(LX-.74f*RowWidth,LY-23,RowWidth*1.55f,46,Tone(0x040807,.94f),0);
        if(Lit)Sweep(LX-.70f*RowWidth,LY-21,RowWidth*1.47f,42,Tone(0xE8D4A8));
        Glyph(Node.Name,LX,LY,19,Lit?China:Silk,true,Kai,!Lit);
    }
    const auto To=MapPoint(CampusPlaces::Stops[Chosen].Origin());
    if((You-To).Size()>21.)
    {
        Glow(To.X,To.Y,21,Alpha(Gold,.48f));
        Diamond(To.X,To.Y,7,China,4);Diamond(To.X,To.Y,7,Pale,2);
        Diamond(To.X,To.Y,2,Snow,2);
    }
    PlayerArrow(You.X,You.Y,1.24f);
    Glyph(TEXT("北"),X+29,Y+23,18,Silk,true,Kai,true);
    Glyph(TEXT("50 m"),X+54,Y+V-36,14,Silk,true,Numeral,true);
    Box(X+14,Y+V-23,80,2,Silk);Box(X+14,Y+V-29,1,8,Silk);Box(X+93,Y+V-29,1,8,Silk);
    Script(Area.Name,L,Y+40,40,Snow);
    const auto& Dest=CampusPlaces::Stops[Chosen];
    Glyph(Dest.Caption,L,Y+88,16.5f,Muted,false,Kai);
    Rule(L-9,Y+115,355,.68f);
    for(int I=0;I<Area.Count;I++)
    {
        const int Stop=Area.Stops[I];
        const float B=Y+147.f+I*39.2f;
        const bool Hot=Active(20+Stop,L,B-19,333,38,Stop);
        const bool Selected=Chosen==Stop||Hot;
        if(Selected)Sweep(L-31,B-21,411,42,Tone(0xDCC8A4));
        Diamond(L+15,B,4,Selected?China:Gold,1.5f);
        Glyph(CampusPlaces::Stops[Stop].Name,L+39,B,20,Selected?China:Silk,false,Kai);
        if(Panel->StampMask&(1ull<<Stop))Ginkgo(L+290,B,20,-23,Selected?China:Gold);
    }
    Rule(L-9,Y+V-85,355);
    Action(20+Chosen,TEXT("前  往"),L+33,Y+V-41,267,true);
}

void ACampusHud::GearIcon(int Slot,float X,float Y,float K,FLinearColor Color)
{
    if(Slot<0||Slot>=DreamGear::Count)return;
    if(Slot==DreamGear::Rook)
    {
        // Preserve the narrow gap between the paired barrels at hotbar scale.
        for(float V:{-7.4f,-2.8f})
        {
            Line(X-5*K,Y+V*K,X+25*K,Y+V*K,Color,3.25f*K);
            Line(X+25*K,Y+(V-2.1f)*K,X+25*K,Y+(V+2.1f)*K,Color,1.4f*K);
        }
        Box(X-17*K,Y-9*K,12*K,10*K,Color);
        Box(X+2*K,Y+.2f*K,15*K,2.4f*K,Color);
        Line(X-13*K,Y-3*K,X-21*K,Y+11*K,Color,7.8f*K);
        Line(X-17*K,Y+6*K,X-8*K,Y+6*K,Color,1.6f*K);
        Line(X-8*K,Y+6*K,X-4*K,Y,Color,1.6f*K);
        Line(X-11*K,Y-1*K,X-12*K,Y+3*K,Color,1.5f*K);
        return;
    }
    // The atlas ends at the torch. Draw the open eye with a crescent pupil
    // at the requested size, keeping the same diamond as the other charms.
    static_assert(DreamGear::Torch==15);
    if(Slot==DreamGear::EnergyCharm)
    {
        Diamond(X,Y,15*K,Color,1.2f*K);
        Glyph(TEXT("元"),X,Y,16*K,Color,true,Kai);
        return;
    }
    if(DreamGear::Food(Slot))
    {
        auto Stroke=[&](float A,float B,float U,float V,float Weight=1.4f)
        {
            Line(X+A*K,Y+B*K,X+U*K,Y+V*K,Color,Weight*K);
        };
        if(Slot==DreamGear::Noodles)
        {
            Stroke(-14,-3,14,-3);Stroke(-7,9,7,9);Stroke(-6,11,6,11);
            for(int Sign:{-1,1}){Stroke(14*Sign,-3,12*Sign,4);Stroke(12*Sign,4,7*Sign,9);}
            Stroke(-2,-3,12,-14);Stroke(3,-3,16,-14);
            for(int I:{-8,-4}){Stroke(I,-6,I-1,-9);Stroke(I-1,-9,I,-12);}
        }
        else if(Slot==DreamGear::Chips)
        {
            for(int A:{-1,1})
            {
                Stroke(-10,12*A,10,12*A,2);Stroke(-9,9*A,9,9*A);
                Stroke(10*A,-12,8*A,0);Stroke(8*A,0,10*A,12);
            }
            Diamond(X,Y,5*K,Color,K);Stroke(-6,1,6,-1,2);
        }
        else
        {
            Stroke(-6,-12,6,-12,2);Stroke(-6,12,6,12,2);
            for(int A:{-1,1})
            {
                Stroke(6*A,-12,8*A,-9);Stroke(8*A,-9,8*A,9);Stroke(8*A,9,6*A,12);
            }
            if(Slot>=DreamGear::Pepsi)
            {
                for(int I=0;I<14;++I)
                    Stroke(5*FMath::Cos(PI*I/7),5*FMath::Sin(PI*I/7),5*FMath::Cos(PI*(I+1)/7),5*FMath::Sin(PI*(I+1)/7),1);
                Stroke(-5,1,5,-1,2);
            }
            else{Stroke(-8,4,-3,0,2);Stroke(-3,0,3,1,2);Stroke(3,1,8,-4,2);}
            if(Slot==DreamGear::CokeZero||Slot==DreamGear::PepsiZero)Stroke(-6,8,6,8,1.7f);
        }
        return;
    }
    if(Slot==DreamGear::NightSight)
    {
        Diamond(X,Y,13.5f*K,Color,K);
        for(int Side:{-1,1})
        {
            const float V=Side*K;
            Line(X-7.7f*K,Y,X-3.6f*K,Y+3.55f*V,Color,1.4f*K);
            Line(X-3.6f*K,Y+3.55f*V,X,Y+4.35f*V,Color,1.4f*K);
            Line(X,Y+4.35f*V,X+3.6f*K,Y+3.55f*V,Color,1.4f*K);
            Line(X+3.6f*K,Y+3.55f*V,X+7.7f*K,Y,Color,1.4f*K);
        }
        Line(X-.7f*K,Y-2.35f*K,X-1.8f*K,Y+.55f*K,Color,1.7f*K);
        Line(X-1.8f*K,Y+.55f*K,X+.43f*K,Y+1.86f*K,Color,2.f*K);
        Line(X+.43f*K,Y+1.86f*K,X+2.43f*K,Y+.62f*K,Color,1.35f*K);
        return;
    }
    Field(X-32*K,Y-16*K,64*K,32*K,(Slot%4)*256,(Slot/4)*128,256,128,Color);
}
void ACampusHud::GearList()
{
    using namespace DreamGear;
    using namespace CampusBag;
    const auto* G=Panel->Walker->Gear.Get();
    const float C=W*.5f,D=H*.5f;
    const bool Testing=G->BagTab==Scenes;
    Box(0,0,W,H,Tone(0x06090B,.75f));
    Sweep(C-869,D-439,1779,890,Tone(0x091011,.99f));
    Box(C-647,D-377,1294,754,Tone(0x101717,.88f));
    Tile(C-647,D-377,1294,754,528,640,288,288,Tone(0xAD966C,.072f));
    Script(TEXT("背 包"),C-600,D-319,55,Snow);
    Seal(C-462,D-347,TEXT("一中"),29);
    const TCHAR* Pages[]={TEXT("随身物品"),TEXT("创造"),TEXT("场景")};
    for(int I=0;I<(Panel->bDemo&&!Panel->Books?3:2);++I)
    {
        const float X=C-266+I*175;
        const bool Hot=Active(PageKey+I,X-83,D-352,166,66),Current=G->BagTab==I;
        if(Current)Sweep(X-106,D-351,212,65,Pale,0);
        else if(Hot)Glow(X,D-319,103,Alpha(Gold,.15f));
        Glyph(Pages[I],X,D-319,25,Current?China:Hot?Pale:Silk,true,Kai);
    }
    Action(CloseBag,TEXT("返回"),C+482,D-319,124);
    Rule(C-616,D-267,1232,.85f);Rule(C-616,D+286,1232,.85f);
    if(Testing)SceneList();
    else BagGrid();
    if(G->FeedbackLeft>0)Glyph(G->Feedback,C-598,D+330,19,Pale,false,Kai,true);
    else if(G->BagTab==Pack)
    {
        int Filled=0;
        for(int I=0;I<BagCells;++I)Filled+=G->CellItem(I)!=Empty;
        Glyph(FString::Printf(TEXT("%02d / %02d"),Filled,BagCells),C-598,D+330,20,Gold,false,Numeral);
        Rule(C-498,D+330,137,.38f);
        if(Filled)Rule(C-498,D+330,137.f*Filled/BagCells,1.f);
    }
    Glyph(FString::Printf(TEXT("生命 %.0f    能量 %d / %d"),G->Health,G->Energy,G->MaxEnergy),
        C+399,D+330,20,Pale,true,Kai,true);
    if(Panel->bBagDragging&&G->BagTab==Pack)
    {
        const int ItemId=G->CellItem(Panel->BagDragFrom);
        if(!ItemId||Mx<0||My<0)return;
        const float X=FMath::Clamp(Mx+9,57.f,W-57),Y=FMath::Clamp(My-14,46.f,H-46);
        Glow(X,Y,92,Alpha(China,.87f));
        Box(X-54,Y-36,108,72,Tone(0x141E20,.96f));
        Rule(X-54,Y-36,108,.98f);Rule(X-54,Y+36,108,.98f);
        GearIcon(ItemId,X,Y,1.5f,Rune(ItemId)||Food(ItemId)?Hue(ItemId):Pale);
        if(G->Stock[ItemId]>1)Glyph(FString::FromInt(G->Stock[ItemId]),X+43,Y-22,16,Silk,true,Numeral);
    }
}

void ACampusHud::BagGrid()
{
    using namespace DreamGear;
    using namespace CampusBag;
    auto* G=Panel->Walker->Gear.Get();
    const float C=W*.5f,D=H*.5f;
    const bool Catalog=G->BagTab==Creative;
    const bool Drag=Panel->bBagDragging;
    const int N=Catalog?int(DreamGear::Count):BagCells;
    for(int I=0;I<N;++I)
    {
        // Catalog entries have stable item IDs. A pack cell has no meaning
        // beyond the stack the player put there, including the very first one.
        if(Catalog&&I==0)continue;
        const int Id=Catalog?I:G->CellItem(I);
        const int Position=Catalog?I-1:I;
        const float X=C-549+(Position%BagColumns)*131.f,Y=D-186+(Position/BagColumns)*130.f;
        const bool Hot=Active(Cell+I,X-65.5f,Y-65,131,130);
        if(Hot&&HoverCell!=I){HoverCell=I;CellEntered=Time;}
        if(Hot&&Panel->BagDragFrom==INDEX_NONE&&G->WheelIndex!=I&&Time-CellEntered>=.14f)
        {
            G->WheelIndex=I;
            if(Id)Panel->MenuTone(0);
        }
        const bool Source=Drag&&Panel->BagDragFrom==I;
        const bool Drop=Drag&&Hot&&!Source;
        const bool Selected=!Drag&&G->WheelIndex==I;
        const bool Lit=Drop||(Selected&&Id);
        const auto Accent=Lit?China:Silk;
        Box(X-61,Y-60,122,120,Lit?Tone(0xE7D5B0):Tone(0x273535,Id&&!Source?.78f:.43f));
        Rule(X-61,Y+59,122,Lit?.96f:Id?.37f:.18f);
        if(Lit)
        {
            Tile(X-61,Y-60,122,120,528,640,288,288,Tone(0x50401E,.17f));
            Box(X-61,Y-60,122,3,Gold);
        }
        else if(Selected||Hot||Source)
        {
            const auto Edge=Alpha(Gold,Source?.45f:.92f);
            for(int A:{-1,1})for(int B:{-1,1})
            {
                Line(X+A*61,Y+B*60,X+A*46,Y+B*60,Edge,1.5f);
                Line(X+A*61,Y+B*60,X+A*61,Y+B*45,Edge,1.5f);
            }
        }
        if(!Id||Source)continue;
        const int CountHeld=G->Stock[Id];
        GearIcon(Id,X,Y-9,1.55f,Lit?China:Rune(Id)||Food(Id)?Hue(Id):Silk);
        Glyph(Item(Id).Name,X,Y+34,18,Accent,true,Kai);
        if(!Catalog&&CountHeld>1)
            Glyph(FString::Printf(TEXT("×%d"),CountHeld),X+39,Y-44,16,Lit?China:Pale,true,Numeral);
        if(Catalog)continue;
        if(Id==G->Selected)Diamond(X-45,Y-44,5,Lit?Ember:Gold,2);
        for(int J=0;J<3;++J)if(G->Quick[J]==Id)
            Glyph(FString::FromInt(J+1),X-29,Y-44,16,Lit?China:Gold,true,Numeral);
    }
    const int Slot=Catalog?FMath::Clamp(G->WheelIndex,0,int(DreamGear::Count)-1):G->CellItem(G->WheelIndex);
    const float X=C+408;
    Line(C+190,D-232,C+190,D+252,Alpha(Gold,.34f));
    if(Slot)
    {
        const auto& Info=Item(Slot);
        const int Limit=StackLimit(Slot);
        Glyph(FString::Printf(TEXT("%s    ·    %d / %d"),Info.Category,G->Stock[Slot],Limit),X,D-225,19,Gold,true,Kai);
        Glow(X,D-144,138,Alpha(Hue(Slot),.24f));
        Field(X-83,D-227,166,166,0,740,280,280,Alpha(Gold,.14f),-7.f);
        GearIcon(Slot,X,D-144,3.08f,Rune(Slot)||Food(Slot)?Hue(Slot):Pale);
        Script(Info.Name,X,D-57,36,Snow,true);
        Glyph(Info.Detail,X,D-9,17,Silk,true,Kai);
        if(Catalog)
        {
            if(G->Stock[Slot]<Limit)
            {
                Action(Confirm,TEXT("添加一件"),X-169,D+83,155,true);
                Action(Secondary,TEXT("补满"),X+14,D+83,155);
            }
            else Glyph(TEXT("已满"),X,D+83,20,Gold,true,Kai);
        }
        else
        {
            FString Status;
            if(Gun(Slot))Status=FString::Printf(TEXT("弹药  %d / %d"),G->Ammo[Slot],Info.Capacity);
            else if(Rune(Slot)&&G->Remaining[Slot]>0)Status=FString::Printf(TEXT("剩余 %.1f 秒"),G->Remaining[Slot]);
            else if(Rune(Slot)&&G->Cooldown[Slot]>0)Status=FString::Printf(TEXT("冷却 %.1f 秒"),G->Cooldown[Slot]);
            else if(Slot==Torch)Status=G->TorchOn()?TEXT("已点亮"):TEXT("已关闭");
            Glyph(Status,X,D+26,18,Muted,true,Kai);
            const bool Use=Food(Slot)||Rune(Slot);
            Action(Confirm,TEXT("取出"),X-171,D+83,Use?103:157,true);
            if(Use)Action(Secondary,Food(Slot)?TEXT("食用"):TEXT("施符"),X-51,D+83,102);
            Action(Discard,TEXT("移出"),X+(Use?68:14),D+83,Use?103:157);
        }
    }
    else
    {
        Ginkgo(X-25,D-75,178,-31,Alpha(Gold,.105f));
        Ginkgo(X+61,D-34,89,12,Alpha(Gold,.078f));
    }
    if(Catalog)return;
    Rule(X-187,D+136,374,.5f);
    Glyph(TEXT("快捷栏"),X,D+163,18,Gold,true,Kai);
    for(int I=0;I<3;++I)
    {
        const float A=X+(I-1)*114.f,Y=D+220;
        const bool Hot=Active(QuickKey+I,A-53,Y-32,106,64);
        const int Bound=G->Quick[I];
        Box(A-52,Y-31,104,62,Hot?Pale:Tone(0x33403B,.87f));
        if(G->CellFor(Bound)!=INDEX_NONE)
            GearIcon(Bound,A+7,Y,1.05f,Hot?China:Bound==Slot?Pale:Silk);
        Glyph(FString::FromInt(I+1),A-39,Y-15,16,Hot?China:Pale,true,Numeral);
    }
}

void ACampusHud::SceneList()
{
    using namespace CampusBag;
    auto* G=Panel->Walker->Gear.Get();
    const float C=W*.5f,D=H*.5f;
    const auto& Info=ADreamBook::SubjectInfo(Panel->SceneSubject);
    const auto Light=FMath::Lerp(Tone(Info.Color),Silk,.22f);
    const TCHAR* Verbs[]={TEXT("添加一个怪物到场上"),TEXT("切换下一个学科"),TEXT("怪物行为"),
        TEXT("暂停怪物行动"),TEXT("清空场上怪物"),TEXT("进入书灵图鉴")};
    const FString Detail[]={FString(Info.Name)+TEXT("书灵"),TEXT("共九科"),Panel->bDummy?TEXT("固定靶"):TEXT("追击"),
        Panel->bFreeze?TEXT("已暂停"):TEXT("行动中"),FString::Printf(TEXT("%d 只"),Panel->Monsters.Num()),TEXT("演示与试战")};
    static_assert(UE_ARRAY_COUNT(Verbs)==ScenarioRows&&UE_ARRAY_COUNT(Detail)==ScenarioRows);
    Glyph(TEXT("场 景 列 表"),C-596,D-218,25,Gold,false,Kai);
    for(int I=0;I<ScenarioRows;++I)
    {
        const float X=C-596,Y=D-149+I*73.f;
        const bool Hot=Active(Scenario+I,X-13,Y-34,630,68);
        if(Hot)G->SceneRow=I;
        const bool On=G->SceneRow==I;
        if(On)Sweep(X-90,Y-36,778,74,Pale,0);
        else Rule(X,Y+36,585,.34f);
        Glyph(FString::Printf(TEXT("%02d"),I+1),X+24,Y,19,On?Ember:Gold,true,Numeral);
        Glyph(I==3&&Panel->bFreeze?TEXT("恢复怪物行动"):Verbs[I],X+70,Y,24,On?China:Silk,false,Kai);
        Glyph(Detail[I],X+484,Y,20,On?China:Pale,true,Kai);
        Chevron(X+572,Y,true,On?China:Gold);
    }
    const float X=C+332;
    Line(C+50,D-230,C+50,D+240,Alpha(Gold,.42f));
    Glyph(TEXT("选 择 书 灵"),X,D-215,24,Gold,true,Kai);
    for(int I=0;I<ADreamBook::Count;++I)
    {
        const float A=X+(I%3-1)*155,B=D-139+I/3*65;
        const bool Hot=Active(SubjectKey+I,A-72,B-28,144,56),Selected=Panel->SceneSubject==I;
        const auto& Entry=ADreamBook::SubjectInfo(I);
        const auto Color=Tone(Entry.Color);
        Box(A-71,B-27,142,54,Selected?Alpha(Color,.24f):Tone(0x344140,.61f));
        if(Hot||Selected)Line(A-71,B+27,A+71,B+27,Color,2);
        Diamond(A-43,B,Selected?7:5,Color,Selected?3:1.5f);
        Glyph(Entry.Name,A+11,B,22,Hot||Selected?Snow:Silk,true,Kai);
    }
    Glow(X,D+99,126,Alpha(Light,.14f));
    Script(Info.Spell,X,D+92,37,Light,true);
    Glyph(Info.Counter,X,D+144,20,Silk,true,Kai,true);
    Glyph(FString::Printf(TEXT("%s   %.1f 秒    %s"),Info.Affliction,Info.Duration,Info.Effect),X,D+200,19,Light,true,Kai,true);
}
void ACampusHud::Scope(float Aim)
{
    const float C=W*.5f,D=H*.5f;
    const float A=Ease((Aim-.82f)/.14f);
    if(A<=0)return;
    // Match the bore while bringing up the rifle, then expand to the exit pupil.
    const float R=FMath::Min(W,H)*FMath::Lerp(.146f,.433f,Ease((Aim-.952f)/.048f));
    const FVector2D Center(C*S,D*S);
    const float Outer=FMath::Sqrt(C*C+D*D)+3.f;
    struct FRim { float Radius; FLinearColor Color; };
    const FRim Rim[]={
        {R*.53f,Tone(0x18333D,0)},    {R*.86f,Tone(0x16313A,.066f)},
        {R*.96f,Tone(0x071923,.23f)}, {R*.994f,Tone(0x03090A,.63f)},
        {R,Tone(0x65969C,.55f)},      {R+1.6f,Tone(0x050B0E)},
        {R+6,Tone(0x080D10)},         {R+8,Tone(0x364345)},
        {R+10,Tone(0x101517)},        {R+19,Tone(0x030406)},
        {R+21,Tone(0x242728)},        {R+23,Tone(0x080A0C)},
        {R+36,Tone(0x020305)},        {Outer,Tone(0x020305)}
    };
    // One triangle batch for the tinted glass, bevels and opaque surround.
    constexpr int Sides=144;
    TArray<FCanvasUVTri> Mesh;
    Mesh.Reserve(2*Sides*(UE_ARRAY_COUNT(Rim)-1));
    FVector2D Prev(S,0);
    for(int I=1;I<=Sides;++I)
    {
        float Sn,Cs;
        FMath::SinCos(&Sn,&Cs,I*(2.f*PI/Sides));
        const FVector2D Dir=FVector2D(Cs,Sn)*S;
        for(int J=1;J<UE_ARRAY_COUNT(Rim);++J)
        {
            const auto& Inner=Rim[J-1];
            const auto& Edge=Rim[J];
            const auto P=Center+Prev*Inner.Radius,Q=Center+Prev*Edge.Radius;
            const auto U=Center+Dir*Inner.Radius,V=Center+Dir*Edge.Radius;
            auto& First=Mesh.AddDefaulted_GetRef();
            First.V0_Pos=P;First.V1_Pos=Q;First.V2_Pos=V;
            First.V0_Color=Alpha(Inner.Color,A);First.V1_Color=First.V2_Color=Alpha(Edge.Color,A);
            auto& Next=Mesh.AddDefaulted_GetRef();
            Next.V0_Pos=P;Next.V1_Pos=V;Next.V2_Pos=U;
            Next.V0_Color=Next.V2_Color=First.V0_Color;Next.V1_Color=First.V1_Color;
        }
        Prev=Dir;
    }
    FCanvasTriangleItem Glass(Mesh,GWhiteTexture);
    Glass.BlendMode=SE_BLEND_Translucent;
    Canvas->DrawItem(Glass);
    const auto Etch=Panel->TimeOfDay==3?Tone(0xD78B4B,A*.74f):Tone(0x0C1011,A*.94f);
    const float Focus=LensFocus(Canvas,C,Panel->Walker->Lens->FieldOfView);
    const float Tick=Focus*.005f;
    for(int I=0;I<4;++I)
    {
        const float X=FMath::Cos(I*PI*.5f),Y=FMath::Sin(I*PI*.5f);
        Line(C+X*6,D+Y*6,C+X*R,D+Y*R,Etch,1.18f);
        Line(C+X*R*.72f,D+Y*R*.72f,C+X*R,D+Y*R,Etch,4.6f);
        // Each full graduation subtends five milliradians in the world lens.
        for(int K=1;K<=14;++K)
        {
            const float P=Tick*K*.5f;
            if(P>R*.68f)break;
            const float L=K%4==0?8.5f:K%2==0?5.5f:2.8f;
            Line(C+P*X-L*Y,D+P*Y+L*X,C+P*X+L*Y,D+P*Y-L*X,Etch,1.25f);
            if(I==1&&K%4==0)
                Glyph(FString::FromInt(K*5/2),C+24,D+P,12,Etch,true,Numeral);
        }
    }
    Box(C-2.35f,D-2.35f,4.7f,4.7f,Etch);
    Box(C-1.45f,D-1.45f,2.9f,2.9f,Tone(0xFF542F,A));
    Glow(C,D,12,Tone(0xFF4723,A*.32f));
    Glyph(TEXT("8×"),C+R*.48f,D+R*.64f,18,Alpha(Pale,A),true,Numeral,true);
}
void ACampusHud::GearPanel()
{
    using namespace DreamGear;
    auto* G=Panel->Walker->Gear.Get();
    if(!G||!G->Active()||Panel->bFree)return;
    if(G->bWheel){GearList();return;}
    const float L=38.f,HealthY=H-89.f,Length=275.f,Health=G->HealthRatio();
    const float Alert=Health<.28f?.5f+.5f*FMath::Sin(Time*5.3f):0.f;
    // A fixed paper grain and a clipped vermilion stroke. Only the wet leading edge moves.
    Sweep(L-102,HealthY-38,480,121,Tone(0x090B0D,.48f),1);
    Field(L-5,HealthY-7,Length+14,34,0,517,1024,96,Tone(0x111210,.91f),-.7f);
    Field(L,HealthY-3,Length,25,0,517,1024,96,Tone(0xDBC7A7,.68f));
    Field(L,HealthY-2,Length,23,0,517,1024,96,Tone(0x2B1615,.92f));
    if(Health>.001f)
    {
        const float Clip=.056f+Health*.944f;
        Field(L,HealthY-2,Length*Clip,23,0,517,1024*Clip,96,Tone(0xAC2520));
        Field(L,HealthY,Length*Clip,12,0,517,1024*Clip,96,Tone(0xEE5940,.88f));
        Field(L,HealthY+1,Length*Clip,5.4f,0,517,1024*Clip,96,Tone(0xFFC598,.51f));
        if(Alert>0)Glow(L+Length*Clip,HealthY+7,30,Tone(0xEF4938,.57f*Alert));
    }
    for(int I=0;I<UDreamGear::MaxEnergy;I++)
    {
        const float X=L+15+I*27.f;
        const bool Full=I<G->Energy;
        const float Pulse=Full?0.f:FMath::Sin(G->Exhausted/.48f*PI);
        Field(X-3,HealthY+20,29,29,128*I,609,128,126,Tone(0x090909,.84f));
        Field(X,HealthY+22,23,23,128*I,609,128,126,Full?FLinearColor::White:Alpha(Snow,.16f+.45f*Pulse));
    }
    if(G->Selected==Racket)
    {
        const float T=G->RacketProgress();
        GearIcon(Racket,L+122,HealthY+34,.73f,T>=1?Snow:Hue(Racket));
        Field(L+143,HealthY+30,132,8,0,517,1024,96,Alpha(Silk,.25f));
        if(T>0)Field(L+143,HealthY+30,132*T,8,0,517,1024*T,96,T>=1?Snow:Hue(Racket));
    }
    const bool HasQuickItem=G->Stock[G->Quick[0]]||G->Stock[G->Quick[1]]||G->Stock[G->Quick[2]];
    if(!G->ThroughScope()&&HasQuickItem)
    {
        const float QuickY=H-62.f,QuickC=W*.5f;
        Sweep(QuickC-196,QuickY-37,392,77,Tone(0x06090A,.82f),1);
        for(int I=0;I<3;I++)
        {
            const int QuickSlot=G->Quick[I];
            const float X=QuickC+(I-1)*86.f;
            const bool Current=G->Selected==QuickSlot&&QuickSlot!=Empty;
            if(Current)
            {
                Glow(X,QuickY,59,Alpha(Gold,.34f));
                Field(X-38,QuickY+19,79,8,0,517,1024,96,Pale);
            }
            if(I)Box(X-43,QuickY-8,1,16,Alpha(Gold,.29f));
            if(!QuickSlot||!G->Stock[QuickSlot])continue;
            GearIcon(QuickSlot,X,QuickY+1,Current?1.07f:.91f,Tone(0x060606,.9f));
            GearIcon(QuickSlot,X,QuickY-1,Current?1.07f:.91f,!G->HasItem(QuickSlot)?Alpha(Silk,.33f):Current?Pale:Alpha(Silk,.88f));
            if(Rune(QuickSlot)||Food(QuickSlot)||G->Stock[QuickSlot]>1)
                Glyph(FString::FromInt(G->Stock[QuickSlot]),X+24,QuickY+6,16,Pale,true,Numeral,true);
        }
    }
    const int Slot=G->Selected;
    const float C=W*.5f,D=H*.5f;
    const bool Weapon=Gun(Slot),Cast=Throwable(Slot),Blade=Melee(Slot);
    const float Hit=FMath::Clamp(G->HitFlash*3.05f,0.f,1.f);
    const float Progress=G->ReloadProgress();
    const bool Ready=!G->Changing()&&!G->ReloadLeft&&!G->InspectTime()&&!G->IsPhasing();
    const bool Blocked=Weapon&&G->Obstructed();
    const auto Warm=Tone(0xff996b);
    if(Food(Slot)||Rune(Slot))
    {
        const float X=W-151.f,Y=H-63.f;
        Sweep(X-170,Y-55,344,104,Tone(0x080A0A,.83f),1);
        Glyph(FString::Printf(TEXT("%s   × %d"),Item(Slot).Name,G->Stock[Slot]),X,Y-15,21,Silk,true,Kai,true);
        const FString Cmd=Food(Slot)?Panel->KeyLegend(EKeys::RightMouseButton)+TEXT("  食用"):
            Panel->KeyLegend(EKeys::LeftMouseButton)+(G->IsPhasing()&&Slot==Veil?TEXT("  解除"):TEXT("  施符"));
        if(G->EatProgress()>0)Field(X-84,Y+13,168*G->EatProgress(),9,0,517,1024*G->EatProgress(),96,Pale);
        else Glyph(Cmd,X,Y+16,18,Pale,true,Kai,true);
    }
    if(G->FeedbackLeft>0&&Panel->NoticeTime<=0)
    {
        const float A=Ease(G->FeedbackLeft*4.f);
        Sweep(C-282,H-168,564,58,Tone(0x080A0A,.84f*A),1);
        Glyph(G->Feedback,C,H-140,20,Alpha(Silk,A),true,Kai,true);
    }
    if(Weapon||Cast||Blade)
    {
        const float F=1.f-G->Aim;
        if(Weapon&&(F>.012f||Slot==Rook)&&Ready&&!Blocked)
        {
            const float Focus=LensFocus(Canvas,C,Panel->Walker->Lens->FieldOfView);
            const float Space=Focus*FMath::Tan(FMath::DegreesToRadians(G->ShotHalfAngle()));
            if(Slot==Rook)
            {
                // A broken circle still shows the shot cone over the bead in ADS.
                const float Opacity=.46f+F*.44f;
                for(int J=0;J<32;++J)
                {
                    if(J%8==0)continue;
                    const float U=J*PI/16.f,V=(J+1)*PI/16.f;
                    const float X0=C+Space*FMath::Cos(U),Y0=D+Space*FMath::Sin(U);
                    const float X1=C+Space*FMath::Cos(V),Y1=D+Space*FMath::Sin(V);
                    Line(X0,Y0,X1,Y1,Tone(0x111111,Opacity*.59f),2.8f);
                    Line(X0,Y0,X1,Y1,Alpha(Snow,Opacity),1.3f);
                }
            }
            else for(int j=0;j<4;j++)
            {
                const float X=FMath::Cos(j*PI*.5f),AxisY=FMath::Sin(j*PI*.5f);
                Line(C+Space*X,D+Space*AxisY,C+(Space+8)*X,D+(Space+8)*AxisY,Tone(0x111111,F*.58f),3.05f);
                Line(C+Space*X,D+Space*AxisY,C+(Space+8)*X,D+(Space+8)*AxisY,Alpha(Snow,F*.9f),1.25f);
            }
            Box(C-1.25,D-1.25,2.5,2.5,Alpha(Snow,F));
        }
        if(G->TargetUp()&&G->LastResult>0&&G->LastPoints==0)
        {
            const float A=Ease(FMath::Min(G->LastResult/.28f,1.f));
            Glyph(TEXT("脱靶"),C,D-53,18,Alpha(Silk,A),true,Kai,true);
        }
        if(Hit>0)
        {
            for(int X:{-1,1})for(int AxisY:{-1,1})
                Line(C+8*X,D+8*AxisY,C+15*X,D+15*AxisY,Alpha(Pale,Hit),2.1f);
            Glyph(FString::Printf(TEXT("+%d"),G->LastPoints),C+38,D-26-(1-Hit)*28,25,Alpha(Pale,Hit),true,Numeral,true);
            if(Slot==Rook&&G->TargetUp()&&G->PlateHits>0)
            {
                Sweep(C-99,D-124,198,42,Tone(0x080A0A,.83f*Hit),1);
                Glyph(FString::Printf(TEXT("弹丸命中 %d / %d"),G->PlateHits,RookPellets),C,D-103,19,Alpha(Snow,Hit),true,Kai,true);
            }
        }
    }
    if(G->TargetUp())
    {
        Sweep(C-178,21,356,57,Tone(0x070808,.71f),1);
        Glyph(FString::Printf(TEXT("%d 环    ·    命中 %d / %d"),G->Score,G->Hits,G->Shots),C,50,19,Silk,true,Kai,true);
    }
    if(Weapon&&G->Aim<.93f)
    {
        const float A=1.f-G->Aim,X=W-108.f,B=H-67.f;
        const auto Color=G->Ammo[Slot]<=FMath::Max(1,Item(Slot).Capacity/5)?Warm:Snow;
        Sweep(X-121,B-48,279,98,Tone(0x080A0A,.68f*A),1);
        Glyph(FString::Printf(TEXT("%02d"),G->Ammo[Slot]),X-29,B-5,38,Alpha(Color,A),true,Numeral,true);
        Glyph(FString::Printf(TEXT("/  %02d"),Item(Slot).Capacity),X+26,B+1,19,Alpha(Silk,A),true,Numeral,true);
        const float Ratio=G->ReloadLeft>0?Progress:float(G->Ammo[Slot])/Item(Slot).Capacity;
        Field(X-62,B+19,115,6,0,517,1024,96,Alpha(Muted,.52f*A));
        Field(X-62,B+19,115*Ratio,6,0,517,1024*Ratio,96,Alpha(G->ReloadLeft>0?Pale:Color,A));
    }
    if(Cast&&G->Charge()>0)
    {
        const float Fill=FMath::Min(1.f,G->Charge());
        Field(C-56,D+34,112,10,0,517,1024,96,China);
        Field(C-56,D+34,112*Fill,10,0,517,1024*Fill,96,Fill<1?Pale:Hue(Slot));
    }
    int ActiveCount=0;
    for(int I:Runes)if(G->Remaining[I]>0||(I==Slot&&G->Cooldown[I]>0)||(I==NightSight&&G->HasNightSight()))
    {
        const float X=L+38+44*ActiveCount++;
        const float Fraction=G->Remaining[I]/RuneDuration(I);
        Glow(X,HealthY-27,31,Tone(0x090B0C,.83f));
        const bool Sight=I==NightSight&&G->HasNightSight();
        GearIcon(I,X,HealthY-27,.96f,Fraction>0||Sight?Hue(I):Muted);
        if(Sight)Glyph(Fraction>0?FString::Printf(TEXT("%d 秒"),FMath::CeilToInt(G->Remaining[I])):TEXT("夜视"),
            X,HealthY-53,16,Snow,true,Kai,true);
        if(Fraction>0)Field(X-16,HealthY-11,32*Fraction,4,0,517,1024*Fraction,96,Hue(I));
    }
    if(G->TorchOn())
    {
        const float X=L+38+44*ActiveCount;
        Glow(X,HealthY-27,31,Tone(0x090B0C,.83f));
        GearIcon(Torch,X,HealthY-27,.96f,Hue(Torch));
    }
    if(G->RunePulse>0)
    {
        const float Op=FMath::Sin(G->RunePulse*PI);
        Glow(C,D,106,Alpha(Hue(G->RuneIndex),.136f*Op));
        GearIcon(G->RuneIndex,C,D,1.814f+G->RunePulse,Alpha(Hue(G->RuneIndex),Op));
    }
    if(G->IsPhasing()||G->ShieldFlash>0)
    {
        const float K=G->IsPhasing()?.274f:G->ShieldFlash*.535f;
        for(float P:{0.f,W})Glow(P,D,H*.837f,Alpha(Hue(G->IsPhasing()?Veil:Ward),K));
    }
    if(G->PulseFlash>.01f)Box(0,0,W,H,Alpha(Hue(Pulse),G->PulseFlash*.215f));
}

void ACampusHud::Meter()
{
    if(!Panel->bShowFps||Panel->FrameAverage<1.f||Panel->bQuiet)return;
    Glyph(FString::Printf(TEXT("%.0f FPS"),Panel->FrameAverage),W-66,H-19,14,Silk,true,Numeral,true);
}
void ACampusHud::Film()
{
    const float K=Panel->CutAge;
    const auto Shade=Tone(0x080808,FMath::Clamp(Panel->CutAlpha,0.f,1.f));
    if(!Panel->bQuiet)
    {
        Sweep(-226,H-209,962,272,Tone(0x0B0A0A,.81f),1);
        if(Panel->Clip==0)
        {
            Mark(65,H-171,286);
            Glyph(TEXT("枝 江 一 中    /    游 览 模 式"),83,H-44,18,Silk,false,Kai,true);
        }
        else
        {
            Glyph(FString::Printf(TEXT("%02d"),Panel->Clip+1),67,H-87,23,Pale,false,Numeral,true);
            Line(115,H-106,115,H-70,Gold,1.3f);
            Script(Panel->ClipLabel,141,H-87,39,Snow);
        }
        if(Panel->Clip==0||K<2.8f)
        {
            Sweep(W-754,H-116,898,76,Tone(0x090908,.81f),1);
            Glyph(TEXT("实时取景"),W-578,H-78,17,Silk,false,Body,true);
        }
    }
    if(Shade.A>.005f)Box(0,0,W,H,Shade);
}
void ACampusHud::ExamOverlay()
{
    using namespace DreamExam;
    if(!Panel->ExamSheet||!Panel->ExamPrint||!Panel->CoverPrint)return;
    const bool Closed=Panel->Study==EStudyPhase::Closed;
    const FVector2D Pointer=ExamDesk::Unproject(Panel->ExamSheet->GetRelativeTransform(),W,H,Mx,My,Closed);
    if(Closed)Hovered=ExamDesk::CoverAction(Pointer);
    if(!Panel->bCoverPrinted||(Closed&&(Hovered==Open)!=Panel->bHoverCover))PrintCover(Pointer);
    if(Closed||Panel->Study==EStudyPhase::Sitting)
    {
        if(Closed)
        {
            const FVector2D Key=ExamDesk::Project(Panel->ExamSheet->GetRelativeTransform(),W,H,856,676,true);
            InteractKey(Key.X,Key.Y);
        }
        return;
    }
    if(!Panel->ExamQuestions.IsValidIndex(Panel->ExamIndex))return;
    // A still page is only printed once. The cached hit zones stay in paper
    // coordinates, even when the camera is easing in or the window resizes.
    Hovered=ExamDesk::ActionAt(PaperZones,Pointer);
    uint32 Hash=GetTypeHash(Panel->ExamQuestions[Panel->ExamIndex].Stem);
    auto Mix=[&](int V){Hash=HashCombineFast(Hash,GetTypeHash(V));};
    Mix(Panel->ExamIndex);Mix(Panel->bExamDone);Mix(Panel->RetryQuestions);
    Mix(int(Panel->Study));
    Mix(FMath::RoundToInt(Panel->SheetTurn*60.f));
    Mix(Panel->ExamWarning>0);Mix(FMath::RoundToInt(Panel->ExamFlash*60.f));
    for(const int Answer:Panel->ExamSelected)Mix(Answer);
    for(const auto& Text:Panel->ExamQuestions[Panel->ExamIndex].Options)Mix(GetTypeHash(Text));
    if(!Panel->bPaperPrinted||PrintHash!=Hash||Hovered!=LastPrintHover)
    {
        UCanvas* Surface=nullptr;
        FVector2D Size;
        FDrawToRenderTargetContext Context;
        UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Panel->ExamPrint,Surface,Size,Context);
        if(!Surface)return;
        {
            TGuardValue<TObjectPtr<UCanvas>> TargetCanvas(Canvas,TObjectPtr<UCanvas>(Surface));
            TGuardValue<float> UIScale(S,float(Size.X/ExamDesk::Width));
            TGuardValue<float> UWidth(W,ExamDesk::Width),UHeight(H,ExamDesk::Height);
            TGuardValue<float> PointerX(Mx,float(Pointer.X)),PointerY(My,float(Pointer.Y));
            Hovered=INDEX_NONE;
            PaperZones.Reset();
            PrintExam();
        }
        UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
        PrintHash=Hash;LastPrintHover=Hovered;
        Panel->bPaperPrinted=true;
    }
}
void ACampusHud::PrintCover(const FVector2D& Pointer)
{
    UCanvas* Surface=nullptr;
    FVector2D Size;
    FDrawToRenderTargetContext Context;
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Panel->CoverPrint,Surface,Size,Context);
    if(!Surface)return;
    {
        TGuardValue<TObjectPtr<UCanvas>> Target(Canvas,TObjectPtr<UCanvas>(Surface));
        TGuardValue<float> Scale(S,float(Size.X/ExamDesk::Width));
        const auto Dark=Tone(0x153D37),Teal=Tone(0x43645A),Red=Tone(0x963A25);
        const bool Hot=Panel->Study==EStudyPhase::Closed&&ExamDesk::CoverAction(Pointer)==DreamExam::Open;
        Panel->bHoverCover=Hot;
        Box(0,0,1126,756,Tone(0xE9E1C5));
        for(int I=0;I<18;++I)Sweep(-30,43*I-16,1220,83,Alpha(Teal,.028f),1,I%2?.85f:-1.56f);
        Box(0,0,42,756,Dark);
        Box(50,0,3,756,Teal);
        for(int I=0;I<58;++I)Line(77,8+I*13,77,14+I*13,Alpha(Teal,.57f),1.46f);
        for(int I=0;I<4;I++)Glyph(FString(TEXT("装订线内")).Mid(I,1),24,325+I*37,17,Silk,true,Kai);
        Ginkgo(826,367,509,-26,Alpha(Dark,.057f));
        Ginkgo(205,578,286,36,Alpha(Dark,.053f));
        const int Room=CampusRooms::Find(Panel->SeatTarget);
        Glyph(Room>=0?CampusRooms::Label(Room):TEXT("枝江一中"),117,79,23,Teal,false,Kai);
        Glyph(TEXT("校内练习卷"),1006,79,22,Teal,true,Kai);
        Line(115,111,1076,111,Teal,1.4f);
        Line(115,117,1076,117,Teal);
        Glyph(TEXT("枝 江 一 中"),589,213,47,Dark,true,Kai);
        Glyph(TEXT("综合练习卷"),576,341,102,Dark,true,Brush);
        Seal(874,290,TEXT("随堂"),38);
        Line(359,428,538,428,Teal,1.7f);
        Line(633,428,812,428,Teal,1.7f);
        Ginkgo(585,423,53,-18,Teal);
        Glyph(TEXT("单项选择      八 题      满分一百分"),586,493,26,Teal,true,Kai);
        Line(118,620,1075,620,Teal);
        Glyph(TEXT("离座"),167,677,24,Teal,true,Kai);
        Sweep(789,641,280,69,Hot?Red:Dark,1,-2.2f);
        Glyph(TEXT("翻开试卷"),946,676,27,Silk,true,Kai);
        Chevron(1015,676,true,Silk);
    }
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
    Panel->bCoverPrinted=true;
}
void ACampusHud::PrintExam()
{
    using namespace DreamExam;
    if(!Panel->ExamQuestions.IsValidIndex(Panel->ExamIndex))return;
    const int Index=Panel->ExamIndex;
    const auto& Q=Panel->ExamQuestions[Index];
    const bool Graded=Panel->bExamDone;
    const bool RetryMode=Panel->RetryQuestions!=0;
    const bool AtEnd=Panel->ExamNeighbour(1)==INDEX_NONE;
    const int Answer=Panel->ExamSelected[Index];
    const auto InkBlack=Tone(0x222824),Faded=Tone(0x68665B),Paper=Tone(0xF9F4E6);
    const auto Rust=Tone(0xA2392A),Jade=Tone(0x21564C),Hair=Tone(0xD2C8B1);
    const float C=W*.5f,D=H*.5f;
    const float X=C-563,Y=D-378,R=C+563;
    auto Hit=[&](int Id,float L,float T,float Width,float Height)
    {
        PaperZones.Add({Id,FBox2D(FVector2D(L,T),FVector2D(L+Width,T+Height))});
        const bool Hot=PaperZones.Last().Bounds.IsInsideOrOn(FVector2D(Mx,My));
        if(Hot)Hovered=Id;
        return Hot;
    };
    auto Label=[&](const FString& Text,float L,float T,float Size,FLinearColor Color,float MaxWidth)
    {
        // Leave room for mixed Latin/CJK strings and the longer answer explanations.
        float Units=0;
        for(TCHAR Ch:Text)Units+=Ch<128?(Ch==' '? .33f:.62f):1.03f;
        Glyph(Text,L,T,FMath::Min(Size,MaxWidth/FMath::Max(1.f,Units)),Color,false,Body);
    };
    auto MarkAnswer=[&](float U,float V,bool Right,float Size)
    {
        if(Right)
        {
            Line(U-Size,V,U-.25f*Size,V+.62f*Size,Jade,2.4f);
            Line(U-.25f*Size,V+.62f*Size,U+Size,V-.77f*Size,Jade,2.4f);
        }
        else
        {
            Line(U-Size,V-Size,U+Size,V+Size,Rust,2.1f);
            Line(U-Size,V+Size,U+Size,V-Size,Rust,2.1f);
        }
    };
    Box(X,Y,1126,756,Paper);
    for(int I=0;I<10;I++)
        Sweep(X-31,Y+I*78,1190,109,Alpha(Faded,.019f),1,I%2?-.526f:.74f);
    Box(X,Y,11,756,Jade);
    for(int J=0;J<70;J++)Line(X+37,Y+15+J*10.4f,X+37,Y+19+J*10.4f,Hair);
    const float L=X+69,End=R-56;
    Ginkgo(End-22,Y+337,385,14,Alpha(Jade,.038f));
    Glyph(TEXT("枝江一中"),L,Y+57,39,InkBlack,false,Brush);
    Line(L+174,Y+37,L+174,Y+77,Hair);
    const TCHAR* Heading=RetryMode?(Graded?TEXT("综合练习    /    订正结果"):TEXT("综合练习    /    错题订正")):
        Graded?TEXT("综合练习    /    试卷讲评"):TEXT("综合练习    /    单项选择");
    Glyph(Heading,L+195,Y+58,22,Faded,false,Kai);
    if(Graded)
    {
        Glyph(FString::FromInt(Panel->ExamScore),End-332,Y+54,54,Rust,true,Numeral);
        const FString ScoreText=RetryMode?FString::Printf(TEXT("分    初次 %d 分"),Panel->InitialScore):
            FString::Printf(TEXT("分    答对 %d / 8 题"),Panel->ExamCorrect);
        Glyph(ScoreText,End-270,Y+56,21,Rust,false,Kai);
        Seal(End-28,Y+28,TEXT("已阅"),30);
    }
    else
    {
        int Done=0;
        int Total=0;
        for(int I=0;I<Count;I++)
            if(Panel->EditableQuestion(I)){++Total;Done+=Panel->ExamSelected[I]>=0;}
        const FString Progress=RetryMode?FString::Printf(TEXT("已改  %d / %d    ·    初次 %d 分"),Done,Total,Panel->InitialScore):
            FString::Printf(TEXT("已答  %d / %d    ·    满分 100 分"),Done,Total);
        Glyph(Progress,End-180,Y+56,19,Faded,true,Kai);
        Seal(End-28,Y+28,TEXT("随堂"),30);
    }
    Line(L,Y+98,End,Y+98,Jade,1.75f);
    Line(L,Y+103,End,Y+103,Jade);
    float V=Y+146;
    Box(L,V-18,94,36,Jade);
    Glyph(Q.Subject,L+47,V,19,Paper,true,Kai);
    Glyph(FString::Printf(TEXT("第 %d 题    /    %d 分"),Index+1,Points(Index)),L+116,V,21,InkBlack,false,Kai);
    for(int I=0;I<Count;++I)
    {
        const float U=End-7*58-22+I*58;
        if(!Panel->EditableQuestion(I))
        {
            Box(U-22,V-18,44,36,Tone(0xECE9DD));
            MarkAnswer(U,V,true,8);
            continue;
        }
        const bool Hot=Hit(IndexBase+I,U-28.9f,V-28,57.8f,56);
        const bool Here=Index==I;
        const bool Filled=Panel->ExamSelected[I]!=INDEX_NONE;
        const bool Correct=Panel->ExamSelected[I]==Panel->ExamQuestions[I].Correct;
        const auto Color=Graded?(Correct?Jade:Rust):Jade;
        if(Here||Hot)Sweep(U-29,V-21,59,45,Here?Color:Tone(0xE5DAC1),1,-2.f);
        Glyph(FString::Printf(TEXT("%02d"),I+1),U,V-1,21,Here?Paper:Filled?Color:Faded,true,Numeral);
        if(Filled)Line(U-15,V+22,U+15,V+21,Color,Here?2.45f:1.64f);
    }
    Label(Q.Stem,L,Y+219,29,InkBlack,End-L);
    for(int I=0;I<4;++I)
    {
        const bool Selected=Answer==I,Right=Graded&&I==Q.Correct;
        const float O=Y+ExamDesk::LineY(I);
        const bool Hot=!Graded&&Hit(OptionBase+I,L-21,O-35.4f,End-L+38,70.8f);
        const auto Color=Graded&&Selected&&!Right?Rust:Jade;
        const bool Lit=Selected||Right;
        Line(L+12,O+34,End-6,O+34,Hair,1.f);
        if(Hot||Lit)Sweep(L-21,O-26,End-L+38,57,Alpha(Color,Hot?.117f:.068f),0,-.26f);
        Glyph(FString::Chr(TCHAR('A'+I)),L+36,O,24,InkBlack,true,Numeral);
        Label(Q.Options[I],L+75,O,25,Lit?Color:InkBlack,End-L-247);
        if(Selected)
        {
            const auto Blue=Tone(0x17365D);
            const double Progress=Graded?1.:ExamDesk::InkProgress(Panel->ExamFlash);
            FVector2D P;
            for(int J=0;J<=32;++J)
            {
                const float T=J*.212f;
                FVector2D Qp(L+36+23.2*FMath::Cos(T)+1.86*FMath::Sin(T*2),O+20.7*FMath::Sin(T-.16));
                if(J>0)Line(P.X,P.Y,Qp.X,Qp.Y,Blue,1.96f+.571f*FMath::Cos(T));
                P=Qp;
            }
            if(!Graded&&Progress>.0)
            {
                auto A=ExamDesk::Mark(I,0.),B=ExamDesk::Mark(I,FMath::Min(.31,Progress)),E=ExamDesk::Mark(I,Progress);
                Line(A.X,A.Y,B.X,B.Y,Blue,2.9f);
                if(Progress>.31)Line(B.X,B.Y,E.X,E.Y,Blue,2.56f);
            }
        }
        if(Graded&&Lit)
        {
            Glyph(Right?TEXT("正确答案"):TEXT("你的选择"),End-84,O,17,Color,true,Kai);
            MarkAnswer(End-28,O,Right,9);
        }
    }
    V=Y+590;
    if(Graded)
    {
        Glyph(TEXT("解析"),L,V,24,Rust,false,Brush);
        Label(Q.Explanation,L+68,V,23,InkBlack,End-L-68);
    }
    else if(Panel->ExamWarning>0.f)
        Glyph(TEXT("本题还没有作答，请先选一个答案。"),L,V,21,Rust,false,Body);
    else
    {
        Glyph(TEXT("答题栏"),L,V,21,Faded,false,Kai);
        for(int I=0;I<Count;++I)
        {
            const float U=L+132+I*72;
            const bool Hot=Panel->EditableQuestion(I)&&Hit(IndexBase+I,U-39,V-27,71,54);
            if(Hot)Sweep(U-43,V-22,82,47,Alpha(Jade,.12f),1);
            Line(U-21,V+18,U+21,V+18,Hot?Jade:Hair,Hot?2.f:1.f);
            Glyph(FString::FromInt(I+1),U-29,V-8,14,Faded,true,Numeral);
            if(Panel->ExamSelected[I]!=INDEX_NONE)
                Glyph(FString::Chr(TCHAR('A'+Panel->ExamSelected[I])),U,V,24,Tone(0x17365D),true,Kai);
        }
    }
    Line(L,Y+645,End,Y+645,Hair);
    auto Button=[&](int Id,float U,float Width,const TCHAR* Name,bool Main=false)
    {
        const bool Hot=Hit(Id,U-6,Y+661,Width+12,69);
        if(Main||Hot)Sweep(U-6,Y+665,Width+12,62,Main?(Hot?Tone(0x367768):Jade):Tone(0xDFD3B7),1,-1.74f);
        Glyph(Name,U+Width*.5f,Y+695,22,Main?Paper:InkBlack,true,Kai);
    };
    Button(Close,L,188,Graded?TEXT("收好试卷"):TEXT("离开座位"));
    if(Graded)
    {
        Button(Fresh,L+201,158,TEXT("再练一套"));
        if(Panel->ExamCorrect<Count)
        {
            Button(Retry,L+372,164,TEXT("错题订正"));
            Button(Miss,End-211,211,TEXT("下一道错题"),true);
        }
        else
            Button(Next,End-211,211,TEXT("查看下一题"),true);
        Button(Back,End-430,94,TEXT("上一题"));
        if(Panel->ExamCorrect<Count)Button(Next,End-321,94,TEXT("下一题"));
        else Glyph(TEXT("试卷已讲评"),End-274,Y+696,16,Faded,true,Kai);
    }
    else
    {
        if(Panel->ExamNeighbour(-1)!=INDEX_NONE)Button(Back,End-396,158,TEXT("上一题"));
        Button(Next,End-220,220,AtEnd?(RetryMode?TEXT("检查订正"):TEXT("交卷")):TEXT("下一题"),true);
    }
    // Let a soft shadow cross the page without moving the printed hit targets.
    if(Panel->SheetTurn>0)
    {
        const float T=Panel->SheetTurn/.26f;
        const float Edge=Panel->PageTurn>0?W*T:W*(1.f-T);
        Sweep(Edge-150,-4,300,H+8,Alpha(InkBlack,.076f*FMath::Sin(PI*T)),1);
    }
}
void ACampusHud::DrawHUD()
{
    Super::DrawHUD();
    Panel=Cast<ACampusGuide>(PlayerOwner);
    BagActions.Reset();
    Hovered=INDEX_NONE;
    if(!Canvas||!Panel)return;
    if(!bReady)LoadArt();
    if(!Panel->bStarted)
    {
        S=FMath::Max(.15f,FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/900.f));
        W=Canvas->SizeX/S;H=Canvas->SizeY/S;
        Box(0,0,W,H,Tone(0x060A0C,1.f));
        const float C=W*.5f,D=H*.5f;
        Glow(C,D-36,88,Tone(0x75C9D4,.10f));
        Script(TEXT("一中惊梦"),C,D-38,48,Snow,true);
        Line(C-124,D+17,C+124,D+17,Alpha(Gold,.55f),1.2f);
        Glyph(TEXT("正在唤醒校园"),C,D+58,19,Muted,true,Kai);
        return;
    }
    if(!Panel->Walker)return;
    if(!FieldInk)FieldInk=Art(TEXT("T_FieldInk"));
    if(!Chart)Chart=Art(TEXT("T_CampusChart"));
    const double Start=Panel->bIsTest?FPlatformTime::Seconds():0.;
    if(Panel->bPhotoReadback && Panel->Page==ECampusPage::Walk)return;
    S=FMath::Max(.15f,FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/900.f));
    W=Canvas->SizeX/S;H=Canvas->SizeY/S;
    Mx=My=-100;
    if(Panel->bShowMouseCursor&&Panel->GetMousePosition(Mx,My))
    {
        if(Panel->bHasMouse && (FMath::Abs(Mx-Panel->LastMouseX)>.1f||FMath::Abs(My-Panel->LastMouseY)>.1f))Panel->bPointer=true;
        Panel->bHasMouse=true;Panel->LastMouseX=Mx;Panel->LastMouseY=My;Mx/=S;My/=S;
    }
    if(Panel->bIsTest)TestPointer();
    Time=GetWorld()->GetTimeSeconds();
    bBlocked=Panel->Dialog!=DreamMenu::EDialog::None;
    switch(Panel->Page)
    {
        case ECampusPage::Cover:Cover();break;
        case ECampusPage::Storm:StormOverlay();break;
        case ECampusPage::Exam:ExamOverlay();break;
        case ECampusPage::Album:Book();break;
        case ECampusPage::Guide:Guide();break;
        case ECampusPage::Film:Film();break;
        case ECampusPage::Walk:
            if(Panel->Walker->Gear->SmokeBlind>0)
                Box(0,0,W,H,Panel->Walker->Gear->SmokeVeil());
            if(Panel->Books&&!Panel->Walker->Gear->bWheel)
            {
                BookOverlay();
                if(!Panel->Books->bTrial)break;
            }
            else if(!Panel->bQuiet&&!Panel->Walker->Gear->bWheel)
            {
                Walk();Meter();
                if(Panel->bDemo&&!Panel->Books)DemoOverlay();
            }
            if(Panel->Walker->Gear->Selected==DreamGear::Dusk)Scope(Panel->Walker->Gear->Aim);
            if(!Panel->bQuiet||Panel->Walker->Gear->bWheel)GearPanel();
            if(Panel->TravelFade>0)Box(0,0,W,H,Tone(0x090A0A,.98f*Ease(Panel->TravelFade/.42f)));
            if(Panel->PhotoFlash>0)Box(0,0,W,H,Tone(0xFFF7E4,.31f*Panel->PhotoFlash/.18f));
            break;
    }
    if(Hovered<CampusBag::Cell||Hovered>=CampusBag::Cell+DreamGear::BagCells)HoverCell=INDEX_NONE;
    if(bBlocked){bBlocked=false;Modal();}
    if(Panel->bIsTest){Panel->HudUsec+=(FPlatformTime::Seconds()-Start)*1.e6;Panel->HudFrames++;}
}
