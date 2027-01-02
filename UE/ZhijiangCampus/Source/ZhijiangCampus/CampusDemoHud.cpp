#include "CampusHud.h"
#include "CampusGuide.h"
#include "CampusWalker.h"
#include "DreamBook.h"
#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

namespace CampusInk
{
    FLinearColor Tone(uint32 Color,float A);
}

void ACampusHud::DemoOverlay()
{
    using CampusInk::Tone;
    using enum EInkFont;
    const auto* Walker=Panel->Walker.Get();
    const auto* Gear=Walker->Gear.Get();
    const auto& Spirits=Panel->Monsters;
    const float C=W*.5f,D=H*.5f;
    const auto Paper=Tone(0xF8F4E9,1),GoldInk=Tone(0xECCA91,1);
    const auto Shade=Tone(0x070D10,.82f);
    const auto Mode=Panel->bFree?TEXT("暂停"):Panel->bFreeze?TEXT("冻结"):
        Panel->bDummy?TEXT("固定靶"):TEXT("书灵");
    const FString Count=Spirits.IsEmpty()?FString(TEXT("空场")):
        FString::Printf(TEXT("%s  %d"),Mode,Spirits.Num());

    // Leave the map and score at the top right and centre. Free flight has
    // no inventory input, so show the bound return key instead.
    const FString Key=Panel->KeyLegend(Panel->bFree?EKeys::V:EKeys::Tab);
    const float KeyWidth=FMath::Clamp(Key.Len()*12.f+15.f,47.f,125.f);
    Sweep(-97,13,493+KeyWidth,72,Shade,1);
    Diamond(39,49,6.4f,GoldInk,1.5f);
    Diamond(39,49,2.f,GoldInk,2.f);
    Glyph(TEXT("测试 DEMO"),58,48,19,Paper,false,Body,true);
    Line(176,39,176,58,Tone(0xECCA91,.48f));
    Glyph(Count,193,48,18,GoldInk,false,Kai,true);
    const float K=288.f;
    Box(K,36,KeyWidth,25,Tone(0xECCA91,.17f));
    Line(K,61,K+KeyWidth,61,Tone(0xECCA91,.68f));
    Glyph(Key,K+KeyWidth*.5f,48,FMath::Min(16.f,1.33f*KeyWidth/FMath::Max(1,Key.Len())),Paper,true,Body,true);
    Glyph(Panel->bFree?TEXT("落地"):TEXT("场景"),K+KeyWidth+10,48,17,Paper,false,Body,true);
    if(Spirits.IsEmpty()||Panel->bFree)return;

    // One readout follows the player's aim. A fresh hit takes precedence,
    // and a charging book behind the player can warn of an incoming attack.
    const ADreamBook* FocusBook=nullptr;
    const ADreamBook* ImpactBook=nullptr;
    float Durations[ADreamBook::Count]={};
    float Best=-1.f;
    bool Offscreen=false;
    const FVector Eye=Walker->Lens->GetComponentLocation();
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(BookOverlaySight),false,Walker);
    for(const auto& Entry:Spirits)
    {
        const auto* Spirit=Entry.Get();
        if(!IsValid(Spirit))continue;
        float& Duration=Durations[Spirit->Subject];
        Duration=FMath::Max(Duration,Spirit->Status);
        if(Spirit->Impact>0&&(!ImpactBook||ImpactBook->Impact<Spirit->Impact))ImpactBook=Spirit;
        const FVector At=Spirit->GetActorLocation();
        FVector2D Pixel;
        const bool Seen=Panel->ProjectWorldLocationToScreen(At,Pixel,true)&&
            Pixel.X>=0&&Pixel.Y>=0&&Pixel.X<W*S&&Pixel.Y<H*S;
        const bool Casting=Spirit->Down<=0&&Spirit->Age>=ADreamBook::Wind&&
            Spirit->Age<ADreamBook::Release&&!Gear->IsInvisible();
        if((!Seen&&!Casting&&(Spirit->Recoil<=0||Panel->bFreeze))||Gear->SmokeBlind>.62f)continue;
        const float Error=Seen?float(FVector2D::Distance(Pixel/S,FVector2D(C,D))):W;
        const float Priority=(Seen?4.f/(1.f+Error*.009f):0.f)+(Casting?1.4f:0.f)+
            (Panel->bFreeze?0.f:Spirit->Recoil*27.f);
        if(Priority<=Best||GetWorld()->LineTraceTestByChannel(Eye,At,ECC_Pawn,Query))continue;
        FocusBook=Spirit;
        Offscreen=!Seen;
        Best=Priority;
    }

    if(ImpactBook)
    {
        const float Pulse=ImpactBook->Impact/.59f;
        const float Side=float((ImpactBook->GetActorLocation()-Eye).GetSafeNormal().Dot(Walker->Lens->GetRightVector()));
        const float Strength=.37f*Pulse*Pulse;
        Glow(0,D,H*.78f,Tone(ImpactBook->Leaf().Color,Strength*(1-.82f*Side)));
        Glow(W,D,H*.78f,Tone(ImpactBook->Leaf().Color,Strength*(1+.82f*Side)));
    }
    if(Durations[0]>0)
    {
        const float InkAlpha=FMath::SmoothStep(0.f,1.f,Durations[0]);
        for(int I=0;I<6;I++)
            Sweep(C-412+176*FMath::Cos(3.1f*I),D-138+108*FMath::Sin(5.4f*I),824,272,
                Tone(0x090713,.49f*InkAlpha),0,28.f*I);
    }
    float Row=103;
    if(FocusBook)
    {
        const auto& Info=FocusBook->Leaf();
        const auto Accent=Tone(Info.Color,1);
        const bool Down=FocusBook->Down>0;
        const bool Windup=FocusBook->Age>=ADreamBook::Wind&&FocusBook->Age<ADreamBook::Release;
        const bool Firing=FocusBook->Age>=ADreamBook::Release&&!FocusBook->bEvaded&&!FocusBook->bStruck;
        const bool Alert=!Down&&!Panel->bFreeze&&!Gear->IsInvisible()&&(Windup||Firing);
        const float Health=FMath::Clamp(FocusBook->HP*.01f,0.f,1.f);
        const float Hit=Panel->bFreeze?0.f:FocusBook->Recoil/.26f;
        const auto StateText=Down?TEXT("重聚"):Panel->bFreeze?TEXT("冻结"):
            Panel->bDummy?TEXT("固定靶"):Gear->IsInvisible()?TEXT("失去目标"):
            Windup?TEXT("蓄势"):FocusBook->bStruck?TEXT("已出招"):
            FocusBook->bEvaded?TEXT("已躲避"):Firing?TEXT("出招"):TEXT("追击");
        const auto Highlight=FMath::Lerp(Accent,Paper,.43f+Hit*.56f);
        Sweep(-94,74,613,Alert?125:94,Shade,1);
        Line(39,97,39,142,Accent,2.4f);
        Glyph(FString::Printf(TEXT("%s · %s"),Info.Name,Info.Spell),55,108,22,Highlight,false,Kai,true);
        Glyph(StateText,260,109,17,Alert?GoldInk:Paper,true,Body,true);
        const auto Reading=Down?FString::Printf(TEXT("%.1f s"),FocusBook->Down):
            FString::Printf(TEXT("%.0f / 100"),FocusBook->HP);
        Glyph(Reading,353,109,17,Paper,true,Numeral,true);
        Field(53,129,318,13,0,517,1024,96,Tone(0xC2B9A1,.34f));
        if(Health>0)Field(53,129,318*Health,13,0,517,1024*Health,96,Highlight);
        if(Spirits.Num()>1&&!Down&&!Offscreen&&!Gear->ThroughScope())
        {
            FVector2D MarkAt;
            if(Panel->ProjectWorldLocationToScreen(FocusBook->GetActorLocation()+FVector(0,0,57),MarkAt,true))
            {
                MarkAt/=S;
                if(MarkAt.X>420&&MarkAt.X<W-285&&MarkAt.Y>106&&MarkAt.Y<H-217&&
                    FVector2D::DistSquared(MarkAt,FVector2D(C,D))>135.*135.)
                {
                    Diamond(MarkAt.X,MarkAt.Y,5,Shade,4.f);
                    Diamond(MarkAt.X,MarkAt.Y,5,Highlight,1.8f);
                }
            }
        }
        Row=181;
        if(Alert)
        {
            const float Progress=FMath::Clamp((FocusBook->Age-ADreamBook::Wind)/
                (ADreamBook::Release-ADreamBook::Wind),0.f,1.f);
            Line(58,145,58+305*Progress,145,GoldInk,1.5f);
            const TCHAR* Side=(FocusBook->GetActorLocation()-Eye).Dot(Walker->Lens->GetRightVector())>0?
                TEXT("右侧"):TEXT("左侧");
            Glyph(Offscreen?FString::Printf(TEXT("%s  ·  %s"),Side,Info.Counter):FString(Info.Counter),
                55,164,17,Paper,false,Body,true);
            Row+=30;
        }
        // Keep target practice feedback exclusive to the existing reticle.
        if(Hit>0&&Gear->HitFlash<=0&&!Gear->TargetUp()&&!Offscreen)
        {
            const auto Flash=Tone(Down?0xFF795E:0xFFDFAB,Hit);
            const float Gap=10+6*(1-Hit);
            for(int X:{-1,1})for(int Y:{-1,1})
                Line(C+X*Gap,D+Y*Gap,C+X*(Gap+7),D+Y*(Gap+7),Flash,2.2f);
        }
    }
    // Multiple books of the same subject share a single countdown. Movement
    // restrictions remain active until the last matching spell has expired.
    for(int I=0;I<ADreamBook::Count;I++)
    {
        if(Durations[I]<=0)continue;
        const auto& Info=ADreamBook::SubjectInfo(I);
        const auto Tint=Tone(Info.Color,1);
        Sweep(-81,Row-22,535,45,Tone(0x080A10,.81f),1);
        Diamond(40,Row,4.3f,Tint,2.f);
        Glyph(Info.Affliction,54,Row,18,FMath::Lerp(Tint,Paper,.34f),false,Kai,true);
        Glyph(Info.Effect,114,Row,16,Paper,false,Body,true);
        Glyph(FString::Printf(TEXT("%.1f s"),Durations[I]),340,Row,16,GoldInk,true,Numeral,true);
        Line(54,Row+12,54+40*Durations[I]/Info.Duration,Row+12,Tint,1.3f);
        Row+=33;
    }
}
