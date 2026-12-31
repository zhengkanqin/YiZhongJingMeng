#include "CampusHud.h"
#include "CampusGuide.h"
#include "DreamGear.h"
#include "DreamExam.h"
#include "CampusPlaces.h"
#include "CampusWalker.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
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
void ACampusHud::Key(const FString& Label,float X,float Y,float Width,const FString& Caption)
{
    const auto Edge=Tone(0xD3CAB6,.76f);
    const float Left=X,Right=X+Width;
    Box(Left,Y-12,Width,24,Tone(0x101214,.7f));
    for(int D:{-1,1})
    {
        Line(Left+3,Y+12*D,Right-3,Y+12*D,Edge);
        Line(Left,Y+9*D,Left+3,Y+12*D,Edge);
        Line(Right-3,Y+12*D,Right,Y+9*D,Edge);
    }
    Line(Left,Y-9,Left,Y+9,Edge);Line(Right,Y-9,Right,Y+9,Edge);
    Glyph(Label,X+Width*.5f,Y-.3f,15,Silk,true,Body);
    Glyph(Caption,X+Width+11,Y,19,Silk,false,Kai,true);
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
    auto ItemY=[A](int I){return A+I*70.f+(I==Count-1?31.f:0.f);};
    for(int I=0;I<Count;I++)Active(Home+I,X-163,ItemY(I)-32,326,64,I);
    const float Pulse=.5f+.5f*FMath::Sin(2.3f*Time);
    for(int I=0;I<Count;I++)
    {
        const auto& Entry=Entries[I];
        const bool Focus=I==Panel->Choice;
        const bool Closed=Entry.Route==ERoute::Reserved;
        float Y=ItemY(I);
        const FString Label(Entry.Label);
        if(I==Count-1)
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
        for(int J=0;J<Label.Len();J++)
        {
            const float U=X+(J-(Label.Len()-1)*.5f)*Span;
            Glyph(Label.Mid(J,1),U,Y-1,Focus?36:33,Color,true,Kai,!Focus);
        }
        if(Closed)Lock(X+132,Y,Focus?China:Alpha(Muted,.78f));
    }
    const float F=H-48;
    Key(TEXT("W / S"),56,F,57,TEXT("选择"));
    Key(TEXT("Enter"),195,F,57,TEXT("确认"));
    Key(TEXT("Esc"),337,F,44,TEXT("退出"));
    Glyph(TEXT("V  0 . 4 . 0"),W-97,F,14,Alpha(Silk,.73f),true,Numeral,true);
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
    Backdrop(true);
    if(!Atlas)Atlas=Art(TEXT("T_Album"));
    const auto Page=Panel->PageNumber;
    const float X=(W-1236)*.5f,Y=(H-808)*.5f;
    const TCHAR* Chapters[]={TEXT("旧日片段"),TEXT("教学楼里"),TEXT("放学路上"),TEXT("重走校园"),TEXT("窗里窗外"),TEXT("拾级而上")};
    static_assert(UE_ARRAY_COUNT(Chapters)==Pages);
    Script(TEXT("地点相册"),X+13,Y+41,54,Snow);
    Seal(X+243,Y+18,TEXT("留影"),23);
    Glyph(FString::Printf(TEXT("已留影    %02d / %02d"),Panel->StampCount(),Count),X+307,Y+47,19,Muted,false,Kai);
    Action(4,TEXT("返回  Esc"),X+1083,Y+45,145);
    Rule(X-51,Y+91,1338,.86f);
    Glyph(FString::Printf(TEXT("%02d"),Page+1),X+22,Y+127,21,Gold,false,Numeral);
    Diamond(X+72,Y+127,4,Gold);
    Glyph(Chapters[Page],X+98,Y+127,25,Silk,false,Kai);
    Action(14,Panel->bShowMine?TEXT("L  查看原景"):TEXT("L  我的留影"),X+1055,Y+126,174);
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
    Key(TEXT("1 – 6"),X+16,Y+761,58,TEXT("前往地点"));
    Key(TEXT("P"),X+212,Y+761,32,TEXT("游览时留影"));
    Action(5,TEXT("Q  上一页"),X+737,Y+761,149);
    for(int I=0;I<Pages;I++)
    {
        const float A=X+912+I*27;
        Diamond(A,Y+761,I==Page?6.5f:4.f,I==Page?Pale:Muted,1.12f);
        if(I==Page)Diamond(A,Y+761,2.7f,Pale,3);
    }
    Action(6,TEXT("下一页  E"),X+1070,Y+761,149);
}
void ACampusHud::Guide()
{
    using namespace DreamMenu;
    Backdrop(true);
    const float X=(W-1228)*.5f,Y=(H-804)*.5f;
    const bool Pause=Panel->Previous==ECampusPage::Walk;
    Script(TEXT("设 置"),X+14,Y+43,58,Snow);
    Seal(X+179,Y+20,TEXT("一中"),24);
    if(Pause)Glyph(TEXT("游览模式"),X+233,Y+50,21,Muted,false,Kai);
    Action(4,Pause?TEXT("继续游览   Esc"):TEXT("返回首页   Esc"),X+1020,Y+44,196);
    Rule(X-43,Y+98,1314,.86f);
    Glyph(TEXT("画面与操作"),X+28,Y+145,25,Gold,false,Kai);
    Glyph(TEXT("游览按键"),X+752,Y+145,25,Gold,false,Kai);
    Line(X+690,Y+146,X+690,Y+620,Alpha(Gold,.36f));
    Ginkgo(X+690,Y+123,23,-28,Gold);
    const float A=X+20;
    for(int I=0;I<LinkCount;I++)Active(LinkAt(I,Pause).Action,X+20+I*244,Y+696,207,46,RowCount+I);
    for(int I=0;I<RowCount;I++)
    {
        const float B=Y+207+I*60;
        Active(AdjustLeft+I,A-5,B-27,365,54,I);
        Active(AdjustRight+I,A+360,B-27,245,54,I);
    }
    for(int I=0;I<RowCount;I++)
    {
        const float B=Y+207+I*60;
        const bool Focus=Panel->Choice==I;
        const auto C=Focus?China:Silk;
        if(Focus)Sweep(A-61,B-34,742,67,Tone(0xE4D1AA));
        else Rule(A-9,B+29,638,.22f);
        Glyph(Rows[I].Label,A+17,B,24,C,false,Kai);
        Glyph(Rows[I].Key,A+214,B,16,Focus?Ash:Muted,true,Numeral);
        Glyph(Panel->ValueLabel(I),A+441,B,23,Focus?China:Pale,true,Kai);
        for(int D:{-1,1})
        {
            const int Hit=(D<0?AdjustLeft:AdjustRight)+I;
            const bool Hot=Hit==Hovered && Panel->bPointer;
            Chevron(A+441+D*120,B,D>0,Hot?Tone(0xA33923):Focus?China:Muted);
        }
    }
    const TCHAR* Keys[]={TEXT("W A S D"),TEXT("Shift / Ctrl / 空格"),TEXT("鼠标  /  方向键"),TEXT("右键  /  滚轮"),TEXT("E  /  Q"),TEXT("V   ·   Q / E"),TEXT("M  /  Home"),TEXT("P  /  H"),TEXT("Tab  /  X"),TEXT("N / R / I")};
    const TCHAR* Descs[]={TEXT("移动"),TEXT("快走 / 蹲下 / 跳跃"),TEXT("转动视角"),TEXT("拉近  /  调焦"),TEXT("互动 / 桌旁开关吊扇"),TEXT("自由镜头 · 下降 / 上升"),TEXT("相册  /  回到校门"),TEXT("拍照  /  隐藏界面"),TEXT("切换装备 / 空手"),TEXT("练习靶 / 换弹 / 检视")};
    for(int I=0;I<10;I++)
    {
        const float B=Y+207+I*43;
        Glyph(Keys[I],X+752,B,17,Muted);
        Glyph(Descs[I],X+979,B,20,Silk,false,Kai);
    }
    const TCHAR* Help[]={TEXT("均衡档按负载调节渲染分辨率，精细档保留高质量光影。"),TEXT("游览时生效。菜单最高为 60 帧。"),TEXT("在游览界面显示实际帧率，拍照时自动隐藏。"),TEXT("控制风声、鸟鸣、脚步声与菜单音效。"),TEXT("调整转动视角的速度。"),TEXT("在斜阳、薄暮和晴昼之间切换。"),TEXT("切换校园内的照明。")};
    if(Panel->Choice<RowCount)
    {
        const bool Adaptive=GRHISupportsDynamicResolution && Panel->bControlBudget;
        Glyph(Panel->Choice==0&&!Adaptive?TEXT("流畅档降低渲染开销，精细档保留高质量光影。"):Help[Panel->Choice],A+16,Y+636,16,Muted);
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
void ACampusHud::Walk()
{
    const FVector Pos=Panel->Walker->GetActorLocation();
    const int Near=CampusPlaces::Nearest(Pos,1550);
    const auto InkBG=Tone(0x040809,.78f);
    const FString Region=CampusPlaces::Label(Pos);
    const float Span=FMath::Max(190.f,Region.Len()*21.f+58.f);
    Tile(-1,16,Span+90,102,0,937,1000,20,Tone(0x080B0D,.42f));
    Sweep(-65,20,Span+189,80,InkBG,1);
    Ginkgo(52,59,29,-23,Pale);
    Glyph(Region,78,57,25,Snow,false,Kai,true);
    Line(79,82,124,82,Alpha(Gold,.83f));
    Glyph(Panel->TimeLabel(),137,82,18,Pale,false,Kai,true);
    const int Room=Panel->RoomNumber();
    const bool Desk=!Panel->bFree && Panel->AtDesk();
    if(Panel->bFree||Room>=0||Panel->AtBoard()||Desk)
    {
        const FString Fan=Room>=0&&Panel->Running[Room]?TEXT("关闭吊扇"):TEXT("打开吊扇");
        const FString Caption=Panel->bFree?TEXT("返回步行"):Desk?TEXT("坐下答题"):Room>=0?Fan
            :(Panel->bBoard?TEXT("关闭电子屏"):TEXT("打开电子屏"));
        Sweep(-54,95,Room>=0&&!Panel->bFree?484:346,57,InkBG,1);
        Key(Panel->bFree?TEXT("V"):TEXT("E"),44,123,29,Caption);
        if(Room>=0&&!Panel->bFree)
        {
            if(Desk)Key(TEXT("Q"),205,123,29,Fan);
            else Glyph(TEXT("靠近课桌可答题"),198,123,17,Pale,false,Kai,true);
        }
    }
    if(Panel->HintTime>0&&(!Panel->Walker->Gear->Selected||Panel->bFree))
    {
        const bool Free=Panel->bFree;
        const float D=H-49;
        const float Left=W*.5f-(Free?427:480);
        Sweep(Left-156,D-43,(Free?854:960)+310,86,Tone(0x010305,.89f),1);
        if(Free)
        {
            Key(TEXT("WASD"),Left,D,65,TEXT("飞行"));Key(TEXT("Q"),Left+162,D,30,TEXT("下降"));
            Key(TEXT("E"),Left+291,D,30,TEXT("上升"));Key(TEXT("Shift"),Left+420,D,57,TEXT("加速"));
            Key(TEXT("V"),Left+576,D,30,TEXT("返回步行"));Key(TEXT("P"),Left+747,D,30,TEXT("拍照"));
        }
        else
        {
            Key(TEXT("WASD"),Left,D,65,TEXT("移动"));Key(TEXT("Shift"),Left+156,D,57,TEXT("快走"));
            Key(TEXT("M"),Left+303,D,31,TEXT("相册"));Key(TEXT("Tab"),Left+426,D,44,TEXT("装备"));
            Key(TEXT("V"),Left+544,D,31,TEXT("自由镜头"));Key(TEXT("P"),Left+722,D,31,TEXT("拍照"));Key(TEXT("Esc"),Left+845,D,45,TEXT("设置"));
        }
    }
    if(Near>=0)
    {
        const bool Done=(Panel->StampMask&(1ull<<Near))!=0;
        const float X=W-173;
        Sweep(X-78,21,291,69,InkBG,1);
        if(Done)Glyph(TEXT("已留影"),X+58,55,21,Pale,true,Kai,true);
        else Key(TEXT("P"),X,56,32,TEXT("留影收录"));
    }
    if(Panel->NoticeTime>0)
    {
        const float O=Ease(Panel->NoticeTime*3.f);
        const float D=Panel->HintTime>0?H-113:H-54;
        const float B=FMath::Clamp(float(Panel->Notice.Len()*22+156),393.f,1000.f);
        Sweep((W-B)*.5f,D-30,B,62,Tone(0x020507,.84f*O),1);
        Glyph(Panel->Notice,W*.5f,D,21,Alpha(Silk,O),true,Kai,true);
    }
}

void ACampusHud::GearIcon(int Slot,float X,float Y,float K,FLinearColor Color)
{
    using namespace DreamGear;
    auto Stroke=[&](float A,float B,float C,float D,float Width=1.64f){Line(X+A*K,Y+B*K,X+C*K,Y+D*K,Color,Width*K);};
    auto Fill=[&](float A,float B,float C,float D){Box(X+A*K,Y+B*K,C*K,D*K,Color);};
    if(Gun(Slot))
    {
        if(Rifle(Slot))
        {
            Fill(-17,-4,33,5);Fill(-24,-2,8,5);
            Stroke(-23,-2,-23,6,2);Stroke(-10,0,-12,7,3);Stroke(-3,0,0,8,4);
            Fill(15,-3,10,2);Stroke(10,-3,9,-6,1.5);
            Fill(-13,-8,Slot==Dusk?13:6,3);
            if(Slot==Dusk){Fill(21,-4,7,4);Fill(-2,-9,3,5);}
        }
        else
        {
            Fill(-15,-7,Slot==Kite?28:33,6);
            Stroke(-7,-1,-10,11,6);Stroke(-14,-2,-6,-2,2);
            Stroke(-3,3,2,3,1);Stroke(2,-1,2,3,1);
            if(Slot==Rook){Fill(-14,-10,4,3);Fill(13,-9,3,2);}
        }
    }
    else if(Throwable(Slot))
    {
        Stroke(-7,-9,-7,9,2);Stroke(-7,9,7,9,2);Stroke(7,9,7,-9,2);Stroke(7,-9,-7,-9,2);
        for(int j=-1;j<=1;j++)Stroke(-4,j*4,4,j*4,1.32f);
        Fill(-4,-13,8,4);Diamond(X-8*K,Y-11*K,3*K,Color,1.2f*K);
    }
    else if(Rune(Slot))
    {
        Diamond(X,Y,14*K,Color,1.31f*K);
        const TCHAR* Seals[]={TEXT("御"),TEXT("疾"),TEXT("跃"),TEXT("隐")};
        Glyph(Seals[Slot-Ward],X,Y,16*K,Color,true,Kai);
    }
    else Ginkgo(X,Y,27*K,-27,Color);
}
void ACampusHud::GearList()
{
    using namespace DreamGear;
    auto* G=Panel->Walker->Gear.Get();
    const float C=W*.5f,D=H*.5f;
    Box(0,0,W,H,Tone(0x030609,.72f));
    Box(C-516,D-319,1032,636,Tone(0x121615,.834f));
    Line(C-492,D-300,C+492,D-300,Alpha(Gold,.33f));
    Line(C-492,D+299,C+492,D+299,Alpha(Gold,.33f));
    Sweep(C-808,D-371,1616,759,Tone(0x060a0d,.975f));
    Sweep(C-711,D-317,1422,684,Tone(0x0d1113,.955f),1);
    Glyph(TEXT("随 身 之 物"),C,D-254,43,Snow,true,Brush,true);
    Rule(C-316,D-218,276,.67f);Rule(C+40,D-218,276,.67f);
    Ginkgo(C,D-218,36,-20,Gold);
    const TCHAR* KeyNames[]={TEXT("X"),TEXT("1"),TEXT("2"),TEXT("3"),TEXT("4"),TEXT("5"),TEXT("6"),TEXT("7"),TEXT("8"),TEXT("9"),TEXT("0")};
    for(int I=0;I<DreamGear::Count;I++)
    {
        const int J=I-1;
        const float X=I?C+((J/5)*2-1)*222:C,Y=I?D-151+(J%5)*57.f:D+148;
        const bool Hover=Mx>=X-204&&Mx<X+204&&My>=Y-25&&My<Y+25;
        if(Hover)
        {
            Hovered=700+I;
            if(Panel->bPointer&&G->WheelIndex!=I){G->WheelIndex=I;Panel->MenuTone(0);}
        }
        const bool Lit=I==G->WheelIndex;
        if(Lit)
        {
            Box(X-191,Y-22,382,44,Tone(0xD8C9A8));
            Sweep(X-226,Y-27,452,58,Tone(0xE6D6B5));
            Diamond(X-187,Y,3,China,1.5f);
        }
        else Rule(X-186,Y+25,377,.249f);
        const FLinearColor InkColor=Lit?China:Silk;
        Glyph(KeyNames[I],X-169,Y,20,Lit?China:Gold,true,Numeral);
        GearIcon(I,X-111,Y,1.024f,Lit?China:Rune(I)?Hue(I):Muted);
        Glyph(Item(I).Name,X-62,Y,24,InkColor,false,Kai,!Lit);
        Glyph(Item(I).Category,X+124,Y,16,Lit?Tone(0x514435):Muted,true,Kai);
        if(G->Selected==I){Diamond(X+168,Y,6,Lit?Ember:Gold,1.4f);Diamond(X+168,Y,2,Lit?Ember:Gold,2);}
    }
    const int Slot=G->WheelIndex;
    Glyph(Item(Slot).Detail,C,D+211,21,Pale,true,Kai,true);
    Glyph(TEXT("数字键直接切换     ·     滚轮选择     ·     左键或回车确认     ·     Tab 关闭"),C,D+266,17,Muted,true,Body,true);
}
void ACampusHud::GearPanel()
{
    using namespace DreamGear;
    auto* G=Panel->Walker->Gear.Get();
    if(!G||!G->Active()||Panel->bFree)return;
    if(G->bWheel){GearList();return;}
    const int Slot=G->Selected;
    const float C=W*.5f,D=H*.5f;
    const bool Weapon=Gun(Slot),Cast=Throwable(Slot);
    const float Hit=FMath::Clamp(G->HitFlash*3.05f,0.f,1.f);
    const float Progress=G->ReloadProgress();
    const bool Ready=!G->Changing()&&!G->ReloadLeft&&!G->InspectTime()&&!G->IsPhasing();
    const bool Blocked=Weapon&&G->Obstructed();
    const auto Warm=Tone(0xff996b);
    if(Slot==Dusk&&G->Aim>.89f)
    {
        float A=Ease((G->Aim-.89f)*10.f);
        // Scope aperture is 2.029 cm in radius, 32.86 cm ahead of the eye.
        const float R=.966f*W*.5f*2.029f/(32.86f*FMath::Tan(FMath::DegreesToRadians(G->ViewFov()*.5f)));
        Box(C-1.7f,D-1.7f,3.4f,3.4f,Tone(0x1a1311,.94f*A));
        Box(C-.94f,D-.94f,1.88f,1.88f,Tone(0xff5834,.96f*A));
        for(int I=0;I<4;I++)
        {
            const float Angle=I*PI*.5f;
            const float X=FMath::Cos(Angle),Y=FMath::Sin(Angle);
            Line(C+X*8,D+Y*8,C+X*R,D+Y*R,Tone(0x14150f,.89f*A),1.12f);
            Line(C+X*R*.764f,D+Y*R*.764f,C+X*R,D+Y*R,Tone(0x14150f,.86f*A),2.88f);
            for(int J=1;J<=4;J++)
            {
                const float P=J*R*.164f;
                Line(C+P*X-3*Y,D+P*Y+3*X,C+P*X+3*Y,D+P*Y-3*X,Tone(0x0e0e0a,.81f*A),1.f);
            }
        }
    }
    if(Weapon||Cast)
    {
        const float F=1.f-G->Aim, Space=6.26f+G->Spread*3.19f;
        if(F>.012f&&Ready&&!Blocked)
        {
            for(int j=0;j<4;j++)
            {
                const float X=FMath::Cos(j*PI*.5f),Y=FMath::Sin(j*PI*.5f);
                Line(C+Space*X,D+Space*Y,C+(Space+8)*X,D+(Space+8)*Y,Tone(0x111111,F*.58f),3.05f);
                Line(C+Space*X,D+Space*Y,C+(Space+8)*X,D+(Space+8)*Y,Alpha(Snow,F*.9f),1.25f);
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
            for(int X:{-1,1})for(int Y:{-1,1})
                Line(C+8*X,D+8*Y,C+15*X,D+15*Y,Alpha(Pale,Hit),2.1f);
            Glyph(FString::Printf(TEXT("+%d"),G->LastPoints),C+38,D-26-(1-Hit)*28,25,Alpha(Pale,Hit),true,Numeral,true);
        }
    }
    if(G->TargetUp())
    {
        Sweep(C-238,21,476,59,Tone(0x070808,.84f),1);
        Glyph(FString::Printf(TEXT("练习靶    %d 环   ·   命中 %d / %d    ·    N 收起"),G->Score,G->Hits,G->Shots),C,50,19,Silk,true,Kai,true);
    }
    if(Slot>0)
    {
        const float L=31,Y=H-69;
        const auto KeyColor=Weapon&&G->Ammo[Slot]<=FMath::Max(1,Item(Slot).Capacity/5)?Warm:Pale;
        Sweep(L-46,Y-49,394,100,Tone(0x07090b,.807f),1);
        Box(L-8,Y-39,303,79,Tone(0x080a0b,.58f));
        Line(L-8,Y-39,L+295,Y-39,Alpha(Gold,.56f));
        GearIcon(Slot,L+25,Y-5,1.123f,G->Accent);
        Glyph(Item(Slot).Name,L+60,Y-13,21.6f,Silk,false,Kai,true);
        FString Label=Weapon?TEXT("R 换弹    I 检视"):Cast?TEXT("按住左键蓄力，松开投出"):G->IsPhasing()?TEXT("再次使用可解除"):TEXT("左键施符");
        if(Weapon)
        {
            if(G->ReloadLeft>0)
            {
                Label=Progress<.219f?TEXT("松开握把"):Progress<.365f?TEXT("取出弹匣"):Progress<.564f?TEXT("更换弹匣"):
                    Progress<.738f?TEXT("推入弹匣"):G->DryReload()&&Progress<.886f?
                    (Rifle(Slot)?TEXT("释放枪机"):TEXT("释放套筒")):TEXT("握持复位");
            }
            else if(Blocked)Label=TEXT("离墙太近");
            else if(!G->Ammo[Slot])Label=TEXT("空仓   ·   R 换弹");
        }
        if(Rune(Slot)&&G->Cooldown[Slot]>0&&!G->Remaining[Slot])Label=FString::Printf(TEXT("冷却   %.1f 秒"),G->Cooldown[Slot]);
        if(G->InspectTime()>0)Label=TEXT("I 收起检视");
        if(G->IsPhasing()&&Slot!=Veil)Label=TEXT("穿行中    0 选择穿墙符");
        if(G->Changing())Label=TEXT("切换中");
        Glyph(Label,L+60,Y+15,16.5f,Blocked||(!G->Ammo[Slot]&&Weapon&&!G->ReloadLeft)?Warm:Silk,false,Kai,true);
        if(Weapon)
        {
            const int Capacity=Item(Slot).Capacity;
            Glyph(FString::Printf(TEXT("%02d"),G->Ammo[Slot]),L+219,Y-3,36,KeyColor,true,Numeral,true);
            Glyph(FString::Printf(TEXT("/ %02d"),Capacity),L+264,Y+1,17,Silk,true,Numeral,true);
            if(G->ReloadLeft>0)
            {
                Box(L+3,Y+33,281,3.f,Alpha(Gold,.21f));
                Box(L+3,Y+33,281*Progress,3.f,Pale);
                Box(L+3+.733f*281,Y+30,1.62f,8,Silk);
            }
            else
            {
                const float Spacing=281.f/Capacity;
                for(int i=0;i<Capacity;i++)
                    Box(L+3+i*Spacing,Y+33,Spacing-1.6f,2.83f,i<G->Ammo[Slot]?Alpha(KeyColor,.89f):Alpha(Muted,.29f));
            }
        }
        else if(Cast&&G->Charge()>0)
        {
            const float Fill=FMath::Min(1.f,G->Charge());
            Box(C-48,D+35,96,5.4f,Tone(0x070709,.78f));
            Box(C-47,D+36,94*Fill,3.2f,Fill<1?Pale:Hue(Slot));
        }
    }
    int r=0;
    for(int I=Ward;I<=Veil;I++)if(G->Remaining[I]>0)
    {
        const float Y=H-(Slot?152.f:74.f)-r++*45.f;
        Sweep(-34,Y-29,287,58,Tone(0x0c0d12,.83f),1);
        GearIcon(I,46,Y,.927f,Hue(I));
        Glyph(FString::Printf(TEXT("%s   %.1f"),Item(I).Name,G->Remaining[I]),74,Y,18,Silk,false,Kai,true);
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
    if(G->WheelHint>0&&Slot!=Empty&&Panel->NoticeTime<=0&&!Panel->HintTime)
    {
        const FString GuideText=Gun(Slot)?TEXT("左键开火    右键瞄准    N 练习靶    Tab 装备    X 空手"):FString(Item(Slot).Detail)+TEXT("     ·     X 空手");
        Sweep(C-354,H-83,708,69,Tone(0x080809,.82f),1);
        Glyph(GuideText,C,H-49,19,Silk,true,Kai,true);
    }
}

void ACampusHud::Meter()
{
    if(!Panel->bShowFps||Panel->FrameAverage<1.f||Panel->bQuiet)return;
    Sweep(W-189,77,220,46,Tone(0x030404,.68f),1);
    Glyph(FString::Printf(TEXT("%.0f FPS"),Panel->FrameAverage),W-102,100,17,Pale,true,Numeral,true);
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
            Glyph(TEXT("左右键  切换      空格  在此游览      H  隐藏文字      Esc  返回"),W-578,H-78,17,Silk,false,Body,true);
        }
    }
    if(Shade.A>.005f)Box(0,0,W,H,Shade);
}
void ACampusHud::ExamOverlay()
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
        const bool Hot=Mx>=L&&Mx<L+Width&&My>=T&&My<T+Height;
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
    Box(0,0,W,H,Tone(0x080E10,.63f));
    for(int I=5;I>0;I--)Box(X-I*5,Y-I*3+10,1126+I*10,756+I*8,Tone(0x060703,.085f));
    Box(X+8,Y+7,1126,756,Tone(0xBCB39E));
    Box(X+4,Y+4,1126,756,Tone(0xE7DFC9));
    Box(X,Y,1126,756,Paper);
    Box(X,Y,13,756,Jade);
    for(int J=0;J<70;J++)Line(X+37,Y+15+J*10.4f,X+37,Y+19+J*10.4f,Hair);
    for(int I=0;I<4;I++)Box(X+24,Y+48+I*219,19,3,Tone(0x979383));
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
        const bool Hot=Hit(IndexBase+I,U-24,V-22,48,44);
        const bool Here=Index==I;
        const bool Filled=Panel->ExamSelected[I]!=INDEX_NONE;
        const bool Correct=Panel->ExamSelected[I]==Panel->ExamQuestions[I].Correct;
        const auto Color=Graded?(Correct?Jade:Rust):Jade;
        Box(U-22,V-18,44,36,Here?Color:Hot?Tone(0xE5DAC1):Filled?Alpha(Color,.115f):Tone(0xEEE9DC));
        Glyph(FString::Printf(TEXT("%02d"),I+1),U,V-1,18,Here?Paper:Filled?Color:Faded,true,Numeral);
        if(Here||Filled)Line(U-20,V+23,U+20,V+23,Color,Here?2.45f:1.21f);
    }
    Label(Q.Stem,L,Y+219,26,InkBlack,End-L);
    for(int I=0;I<4;++I)
    {
        const bool Selected=Answer==I,Right=Graded&&I==Q.Correct;
        const float O=Y+293+I*71;
        const bool Hot=!Graded&&Hit(OptionBase+I,L,O-31,End-L,62);
        const auto Color=Graded&&Selected&&!Right?Rust:Jade;
        const bool Lit=Selected||Right;
        const float Pulse=Panel->ExamFlash/.25f;
        Box(L,O-30,End-L,60,Lit?Alpha(Color,.112f+.042f*Pulse):Hot?Tone(0xEAE1CB):Tone(0xF3EEDC,.9f));
        if(Lit||Hot)Box(L,O-30,4,60,Color);
        Box(L+18,O-18,36,36,Lit?Color:Hot?Tone(0xD4C9AE):Tone(0xE4DCC6));
        Glyph(FString::Chr(TCHAR('A'+I)),L+36,O,21,Lit?Paper:InkBlack,true,Numeral);
        Label(Q.Options[I],L+75,O,21,Lit?Color:InkBlack,End-L-220);
        if(Graded&&Lit)
        {
            Glyph(Right?TEXT("正确答案"):TEXT("你的选择"),End-84,O,17,Color,true,Kai);
            MarkAnswer(End-28,O,Right,9);
        }
        else if(Selected){MarkAnswer(End-35,O,true,11);}
    }
    V=Y+590;
    if(Graded)
    {
        Glyph(TEXT("解析"),L,V,24,Rust,false,Brush);
        Label(Q.Explanation,L+68,V,20,InkBlack,End-L-68);
    }
    else if(Panel->ExamWarning>0.f)
        Glyph(TEXT("本题还没有作答，请先选一个答案。"),L,V,21,Rust,false,Body);
    else
        Glyph(RetryMode?TEXT("只需订正错题。已答对的题目保留得分，选项顺序可能变化。"):
            TEXT("点击选项或按 1 - 4、A - D 作答。交卷前可点击题号检查和改答。"),L,V,19,Faded,false,Kai);
    Line(L,Y+645,End,Y+645,Hair);
    auto Button=[&](int Id,float U,float Width,const TCHAR* Name,bool Main=false)
    {
        const bool Hot=Hit(Id,U,Y+668,Width,55);
        Box(U,Y+668,Width,55,Main?(Hot?Tone(0x367768):Jade):Hot?Tone(0xDFD3B7):Tone(0xEDE5D1));
        Glyph(Name,U+Width*.5f,Y+695,19,Main?Paper:InkBlack,true,Body);
    };
    Button(Close,L,188,Graded?TEXT("收好试卷  Esc"):TEXT("离开座位  Esc"));
    if(Graded)
    {
        Button(Fresh,L+201,158,TEXT("再练一套  N"));
        if(Panel->ExamCorrect<Count)
        {
            Button(Retry,L+372,164,TEXT("错题订正  R"));
            Button(Miss,End-211,211,TEXT("下一道错题  Tab"),true);
        }
        else
            Button(Next,End-211,211,TEXT("查看下一题"),true);
        Button(Back,End-430,94,TEXT("上一题"));
        if(Panel->ExamCorrect<Count)Button(Next,End-321,94,TEXT("下一题"));
        else Glyph(TEXT("左右键翻页"),End-274,Y+696,16,Faded,true,Kai);
    }
    else
    {
        if(Panel->ExamNeighbour(-1)!=INDEX_NONE)Button(Back,End-396,158,TEXT("上一题  Q"));
        Button(Next,End-220,220,AtEnd?(RetryMode?TEXT("检查订正  Enter"):TEXT("交卷  Enter")):TEXT("下一题  Enter"),true);
    }
}
void ACampusHud::DrawHUD()
{
    Super::DrawHUD();
    Panel=Cast<ACampusGuide>(PlayerOwner);
    Hovered=INDEX_NONE;
    if(!Canvas||!Panel||!Panel->Walker||!Panel->bStarted)return;
    const double Start=Panel->bIsTest?FPlatformTime::Seconds():0.;
    if(!bReady)LoadArt();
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
            if(!Panel->bQuiet&&!Panel->Walker->Gear->bWheel){Walk();Meter();}
            if(!Panel->bQuiet||Panel->Walker->Gear->bWheel)GearPanel();
            if(Panel->TravelFade>0)Box(0,0,W,H,Tone(0x090A0A,.98f*Ease(Panel->TravelFade/.42f)));
            if(Panel->PhotoFlash>0)Box(0,0,W,H,Tone(0xFFF7E4,.31f*Panel->PhotoFlash/.18f));
            break;
    }
    if(bBlocked){bBlocked=false;Modal();}
    if(Panel->bIsTest){Panel->HudUsec+=(FPlatformTime::Seconds()-Start)*1.e6;Panel->HudFrames++;}
}
