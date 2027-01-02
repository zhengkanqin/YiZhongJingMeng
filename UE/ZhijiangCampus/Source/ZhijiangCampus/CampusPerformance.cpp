#include "CampusGuide.h"
#include "CampusFront.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "DynamicResolutionState.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/PointLight.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#include "Scalability.h"

void ACampusGuide::SetupPerformance()
{
    if(!GEngine)return;
    MenuViewport=GetWorld()->GetGameViewport();
    if(MenuViewport.IsValid())bOriginalRenderFlag=MenuViewport->bDisableWorldRendering;
    InitialCap=GEngine->GetMaxFPS();
    bPreviousDynamic=GEngine->GetDynamicResolutionUserSetting();
    bControlBudget=GetWorld()->WorldType==EWorldType::Game;
    bReference=bIsTest && FParse::Param(FCommandLine::Get(),TEXT("CampusBaseline"));
    if(bReference)return;

    for(TActorIterator<AActor> It(GetWorld());It;++It)
    {
        if(auto* L=Cast<APointLight>(*It))
        {
            if(L->ActorHasTag(TEXT("HallLight")))
            {
                auto* Bulb=L->GetLightComponent();
                Bulb->SetMaxDistanceFadeRange(1550.f);
                Bulb->SetMaxDrawDistance(6100.f);
            }
            continue;
        }
    }
}

void ACampusGuide::SetMenuRendering(bool bMenu)
{
    if(!MenuViewport.IsValid())return;
    // Canvas/HUD remains active. No duplicate scene capture and no background
    // rendering while any of the opaque menus is up. PIE only owns its own viewport.
    const bool Suppress=bMenu && !bReference && GetWorld()->GetNumPlayerControllers()==1;
    const bool Changed=bHideWorld!=Suppress;
    bHideWorld=Suppress;
    MenuViewport->bDisableWorldRendering=bHideWorld||bOriginalRenderFlag;
    if(Changed)UpdateBudget();
}
void ACampusGuide::UpdateBudget()
{
    if(!GEngine||!bControlBudget)return;
    const int Chosen=DreamMenu::MaxFps[RateChoice];
    const bool Menu=bHideWorld;
    const int Limit=Menu?60:Chosen;
    GEngine->SetMaxFPS(float(Limit));
    const bool Auto=!bReference&&!Menu&&Quality==1&&GRHISupportsDynamicResolution;
    GEngine->SetDynamicResolutionUserSetting(Auto);
}
void ACampusGuide::RestoreBudget()
{
    if(auto* Window=MenuViewport.Get())Window->bDisableWorldRendering=bOriginalRenderFlag;
    if(GEngine && bControlBudget)
    {
        GEngine->SetMaxFPS(InitialCap);
        GEngine->SetDynamicResolutionUserSetting(bPreviousDynamic);
    }
    bControlBudget=false;
}

void ACampusGuide::ChangeQuality(int Index)
{
    Quality=FMath::Clamp(Index,0,2);
    auto Levels=Scalability::GetQualityLevels();
    Levels.SetFromSingleQualityLevel(Quality+1);
    Levels.ResolutionQuality=Quality==0?72.f:Quality==1?85.f:100.f;
    Levels.ViewDistanceQuality=3;
    Levels.TextureQuality=3;
    Levels.FoliageQuality=3;
    // TSR history at 200% allocates 4x the history pixels. The upper preset keeps it.
    Levels.AntiAliasingQuality=bReference?3:Quality+1;
    // Keep reflections on the lake. Matte surfaces and moving
    // foliage use the much cheaper indirect specular path in the balanced preset.
    const bool Balanced=Quality==1&&!bReference;
    if(Balanced)Levels.ReflectionQuality=2;
    Scalability::SetQualityLevels(Levels);
    if(!bReference)
    {
        // Keep the main canopy and its shadow intact at every preset. Only the
        // fine leaf layer and grass tips fade as their screen coverage drops.
        // The opposite shore of Wisdom Lake is almost 90 m from the footpath.
        static constexpr int LeafRange[]={7000,11700,14600};
        static constexpr int LawnRange[]={1370,1900,2350};
        for(TActorIterator<AActor> It(GetWorld());It;++It)
        {
            auto* Inst=Cast<UInstancedStaticMeshComponent>(It->GetRootComponent());
            if(!Inst||!Inst->GetStaticMesh())continue;
            const FString Name=Inst->GetStaticMesh()->GetName();
            if(Name.StartsWith(TEXT("SM_Leaves")))
            {
                Inst->SetWorldPositionOffsetDisableDistance(2400+900*Quality);
                Inst->SetCullDistances(LeafRange[Quality]*2/3,LeafRange[Quality]);
            }
            else if(Name.StartsWith(TEXT("SM_Lawn")))
                Inst->SetCullDistances(LawnRange[Quality]*2/3,LawnRange[Quality]);
        }
    }
    if(bControlBudget)
    {
        auto Tune=[](const TCHAR* Name,float V)
        {
            if(auto* CV=IConsoleManager::Get().FindConsoleVariable(Name))CV->Set(V,ECVF_SetByCode);
        };
        const bool Full=bReference||Quality==2;
        Tune(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),Full?-.35f:Quality==1?.10f:.6f);
        Tune(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),Full?8.f:Quality==1?5.f:3.f);
        Tune(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),Full?4.f:2.f);
        Tune(TEXT("r.SSR.Quality"),Quality==2?3.f:2.f);
        Tune(TEXT("r.Lumen.Reflections.MaxRoughnessToTraceClamp"),Balanced?.275f:1.f);
        Tune(TEXT("r.Lumen.Reflections.MaxRoughnessToTraceForFoliage"),Balanced?.10f:Quality==2?.4f:.2f);
    }
    UpdateBudget();
}

void ACampusGuide::CollectFrameTime()
{
    if(!bShowFps){FrameStart=0;return;}
    const double Now=FPlatformTime::Seconds();
    if(FrameStart==0){FrameCount=0;FrameStart=Now;return;}
    ++FrameCount;
    if(Now-FrameStart>.425)
    {
        FrameAverage=float(FrameCount/(Now-FrameStart));
        FrameCount=0;FrameStart=Now;
    }
}

