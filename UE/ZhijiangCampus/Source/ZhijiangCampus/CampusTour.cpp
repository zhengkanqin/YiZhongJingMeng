#include "CampusGuide.h"
#include "CampusDoors.h"
#include "DreamGear.h"
#include "DreamStorm.h"
#include "CampusWalker.h"
#include "CampusPlaces.h"
#include "CampusHud.h"
#include "InputKeyEventArgs.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "DynamicRHI.h"
#include "DynamicResolutionState.h"
#include "RHIStats.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

// A deterministic, opt-in, offline smoke test. Saves and photos go into a separate directory.
void ACampusGuide::TourStage(int Stage)
{
    if(bDemo&&(Stage<800||Stage>827))EndBooks();
    if(Stage>=500&&Stage<=923&&!bDemo)Walker->Gear->ResetSupplies();
    if(Stage>=800&&Stage<=827)BookStage(Stage);
    else if(Stage>=855&&Stage<=872)SupplyStage(Stage);
    else if(Stage>=885&&Stage<=911)LootStage(Stage);
    else if(IsControlStage(Stage))ControlStage(Stage);
    else if(Stage>=600&&Stage<670)RigStage(Stage);
    else if(Stage>=570&&Stage<=599)PaperStage(Stage);
    else if(Stage>=550&&Stage<=569)
    {
        if(Stage==559)EndStorm();
        else
        {
            if(!Storm)BeginStorm();
            const float Times[]={1.48f,2.72f,4.06f,6.76f,7.337f,8.19f,10.037f,11.35f,14.68f};
            const float Detail[]={3.89f,5.97f,7.255f,7.492f,7.989f,8.736f,9.096f,9.926f,9.961f,12.907f};
            Storm->Frame(0,Stage<559?Times[Stage-550]:Detail[Stage-560]);
        }
    }
    else if(Stage>=500&&Stage<540)
    {
        using namespace DreamGear;
        Visit(Stage==522?2:3);
        Walker->Place(FVector(-2310,-21140,99.08),FRotator(-3.5,11,0));
        SetControlRotation(FRotator(-3,12,0));
        bQuiet=false; HintTime=NoticeTime=TravelFade=0;
        auto* Gear=Walker->Gear.Get();
        int I=Stage>=501&&Stage<=510?Stage-500:Stage>=511&&Stage<=514?Stage-510:0;
        if(Stage==520)I=Reed;
        if(Stage==521)I=Kite;
        if(Stage==522)I=Rook;
        if(Stage==523)I=Ward;
        if(Stage==524)I=Swift;
        if(Stage==525)I=Vault;
        if(Stage==526)I=Veil;
        if(Stage==527)I=Pulse;
        if(Stage==528)I=Mist;
        if(Stage==529)I=Veil;
        if(Stage==530)I=Pulse;
        if(Stage==531)I=Reed;
        if(Stage==532)I=Kite;
        Gear->Select(I,true);Gear->WheelHint=0;
        if(Stage==500)ToggleGearList(true);
        if(Stage==520||Stage==521||Stage==531)Gear->Practice();
        if(Stage==522){Gear->Ammo[I]=1;Gear->Reload();}
        if(Stage==530)Gear->CastRune(Ward);
        if(Stage==532)Gear->CastRune(Ward);
    }
    else if((Stage>=400 && Stage<470)||(Stage>=480&&Stage<488))
    {
        if(Stage==400 || Stage==450 || Stage==480){HomeChoice=0;SetPage(ECampusPage::Cover);}
        if(Stage==450)bShowFps=false;
        // All other steps exercise the state left by the preceding key or tap.
    }
    else if(Stage>=300 && Stage<366)BeginWalkTest(Stage);
    else if(Stage>=150 && Stage<150+CampusPlaces::Count)
    {
        Visit(Stage-150);
        QAStart=Walker->GetActorLocation();
        bQuiet=true;
    }
    else if(Stage>=0 && Stage<CampusPlaces::Count)
    {
        Visit(Stage);
        bQuiet=true;
    }
    else
    {
        switch(Stage)
        {
            case 270: Visit(32);Walker->Place(FVector(17982,490,608),FRotator(-8,-166,0));bQuiet=true;break;
            case 271: Visit(32);Walker->Place(FVector(17975,129,608),FRotator(-6,-91,0));bQuiet=true;break;
            case 272: Visit(32);Walker->Place(FVector(18556,262,608),FRotator(-3,-169,0));bQuiet=true;break;
            case 273: Visit(32);Walker->Place(FVector(17977,-169,608),FRotator(-3,-181,0));bQuiet=true;break;
            case 274: Visit(32);Walker->Place(FVector(17930,-529,608),FRotator(-7,169,0));bQuiet=true;break;
            case 275: Visit(32);Walker->Place(FVector(18004,853,608),FRotator(-7,-154,0));bQuiet=true;TimeLight(1);break;
            case 260: Visit(11);Walker->Place(FVector(17326,959,178),FRotator(6,20,0));bQuiet=true;break;
            case 261: Visit(11);Walker->Place(FVector(17061,-1475,157),FRotator(5,38,0));bQuiet=true;break;
            case 262: Visit(11);Walker->Place(FVector(16990,181,158),FRotator(24,-9,0));bQuiet=true;break;
            case 263: Visit(11);Walker->Place(FVector(16606,1135,136),FRotator(6,-44,0));bQuiet=true;break;
            case 264: Visit(11);Walker->Place(FVector(17651,1426,189),FRotator(1,-80,0));bQuiet=true;break;
            case 265: Visit(11);Walker->Place(FVector(17939,220,202),FRotator(5,80,0));bQuiet=true;break;
            case 266: Visit(11);Walker->Place(FVector(17543,361,189),FRotator(1,14,0));bQuiet=true;break;
            case 267: Visit(11);Walker->Place(FVector(17510,-1077,193),FRotator(2,-8,0));bQuiet=true;break;
            case 268: Visit(11);Walker->Place(FVector(16414,-55,122),FRotator(8,2,0));bQuiet=true;break;
            case 269: Visit(11);TimeLight(2);bQuiet=true;break;
            case 2450: Visit(32);SetPage(ECampusPage::Album);break;
            case 246: Visit(30);Walker->Place(FVector(18841,819,1020),FRotator(-4,-21,0));bQuiet=true;break;
            case 247: Visit(30);Walker->Place(FVector(18522,838,1023),FRotator(-4,-91,0));bQuiet=true;break;
            case 248: Visit(31);Walker->Place(FVector(19272,-542,1024),FRotator(-8,-20,0));bQuiet=true;break;
            case 249: Visit(31);Walker->Place(FVector(18522,-1541,1021),FRotator(-3,1,0));bQuiet=true;break;
            case 250: Visit(25);Walker->Place(FVector(18499,507,200),FRotator(-6,89,0));bQuiet=true;break;
            case 251: Visit(34);Walker->Place(FVector(18518,1451,1439),FRotator(0,90,0));bQuiet=true;break;
            case 252: Visit(33);Walker->Place(FVector(19672,-370,2256),FRotator(-22,-91,0));bQuiet=true;break;
            case 253: Visit(35);Walker->Place(FVector(19612,907,2253),FRotator(-5,-109,0));bQuiet=true;break;
            case 254: Visit(35);Walker->Place(FVector(18305,170,2256),FRotator(-3,156,0));bQuiet=true;break;
            case 255: Visit(35);TimeLight(1);bQuiet=true;break;
            case 256: Visit(30);TimeLight(1);bQuiet=true;break;
            case 257: Visit(0);SetPage(ECampusPage::Album);Activate(6);Activate(6);break;
            case 258: Visit(35);bQuiet=true;break;
            case 259: SetPage(ECampusPage::Album);break;
            case 240: Visit(20);Walker->Place(FVector(19318,2184,203),FRotator(-39,91,0));bQuiet=true;break;
            case 241: Visit(20);Walker->Place(FVector(19616,2630,203),FRotator(-17,121,0));bQuiet=true;break;
            case 242: Visit(1);Walker->Place(FVector(2280,-690,97),FRotator(-4,39,0));bQuiet=true;break;
            case 243: Visit(1);Walker->Place(FVector(1520,12,97),FRotator(4,0,0));bQuiet=true;break;
            case 244: Visit(1);FlipView();Walker->Place(FVector(829,3,297),FRotator(1,0,0));bQuiet=true;break;
            case 245: Visit(11);FlipView();Walker->Place(FVector(7454,2086,2079),FRotator(-7,-12,0));bQuiet=true;break;
            case 230: Visit(24);Walker->Place(FVector(26065,-9775,481),FRotator(5,90,0));bQuiet=true;break;
            case 231: Visit(29);Walker->Place(FVector(-3938,-12133,104),FRotator(3,66,0));bQuiet=true;break;
            case 232: Visit(28);Walker->Place(FVector(-568,12079,105),FRotator(7,-29,0));bQuiet=true;break;
            case 233: Visit(27);Walker->Place(FVector(-3450,11131,104),FRotator(2,-103,0));bQuiet=true;break;
            case 234: Visit(25);Walker->Place(FVector(19009,470,204),FRotator(-3,32,0));bQuiet=true;break;
            case 235: Visit(28);Walker->Place(FVector(546,11353,202),FRotator(-4,178,0));bQuiet=true;break;
            case 236: Visit(20);Walker->Place(FVector(19031,2321,203),FRotator(-32,-32,0));bQuiet=true;break;
            case 237: Visit(21);Walker->Place(FVector(18535,2537,201),FRotator(11,-54,0));bQuiet=true;break;
            case 238: Visit(27);SetPage(ECampusPage::Album);break;
            case 239: Visit(29);TimeLight(1);bQuiet=true;break;
            case 220: Visit(14);Walker->Place(FVector(25666,-16944,538),FRotator(-7,-18,0));bQuiet=true;break;
            case 221: Visit(14);Walker->Place(FVector(24316,-19466,99),FRotator(19,0,0));bQuiet=true;break;
            case 222: Visit(14);Walker->Place(FVector(25572,-19453,538),FRotator(-4,79,0));bQuiet=true;break;
            case 223: Visit(14);Walker->Place(FVector(24200,-16951,96),FRotator(6,0,0));bQuiet=true;break;
            case 224: Visit(1);FlipView();Walker->Place(FVector(-14500,15620,11530),FRotator(-21,-29,0));bQuiet=true;break;
            case 225: Visit(1);FlipView();Walker->Place(FVector(27650,17920,12600),FRotator(-28,-119,0));bQuiet=true;break;
            case 226: Visit(1);FlipView();Walker->Place(FVector(8740,300,4140),FRotator(-17,-2,0));bQuiet=true;break;
            case 227: Visit(0);Walker->Place(FVector(18511,2770,202),FRotator(5,-25,0));bQuiet=true;break;
            case 228: Visit(0);Walker->Place(FVector(11487,3610,98),FRotator(-7,-19,0));bQuiet=true;break;
            case 229: Visit(0);Walker->Place(FVector(21195,-815,102),FRotator(4,149,0));bQuiet=true;break;
            case 200:
                Visit(21);bQuiet=true;
                // Traversal is checked in the open state, even after a previous
                // interaction or phasing test has left a door closed.
                if(Doors)
                {
                    for(int I=0;I<Doors->DoorCount();++I)
                        if(!Doors->IsOpen(I))Doors->Use({FCampusInteraction::Door,Doors->Threshold(I),I});
                    Doors->Update(.55f);
                }
                break;
            case 201: Visit(19);bQuiet=true;break;
            case 202: Visit(22);UseNearby();bQuiet=true;break;
            case 203: Visit(20);bQuiet=true;break;
            case 204: Visit(22);SetPage(ECampusPage::Album);break;
            case 205: Visit(20);TimeLight(1);bQuiet=true;break;
            case 206: Visit(18);TimeLight(1);bQuiet=true;break;
            case 207: Visit(19);TimeLight(1);bQuiet=true;break;
            case 208: Visit(0);Walker->Place(FVector(19980,0,CampusRooms::MainFloor*100+94.),FRotator(-12,0,0));bQuiet=true;break;
            case 209: Visit(0);Walker->Place(FVector(22400,-580,100),FRotator(16,166,0));bQuiet=true;break;
            case 210: Visit(0);Walker->Place(FVector(18470,-2505,CampusRooms::MainFloor*100+914.),FRotator(-14,-20,0));bQuiet=true;break;
            case 211: Visit(0);Walker->Place(FVector(7260,-5520,106),FRotator(9,-90,0));bQuiet=true;break;
            case 212: Visit(0);Walker->Place(FVector(16380,80,97),FRotator(20,-4.,0));bQuiet=true;break;
            case 213: Visit(0);Walker->Place(FVector(19420,-2280,CampusRooms::MainFloor*100+505.),FRotator(-4,-113,0));bQuiet=true;break;
            case 214: Visit(0);Walker->Place(FVector(16585,-27341,105),FRotator(9,-29.,0));bQuiet=true;break;
            case 215: Visit(0);Walker->Place(FVector(19040,-27800,1506),FRotator(0,179.,0));bQuiet=true;break;
            case 216: Visit(0);Walker->Place(FVector(18818,-28070,1507),FRotator(-8.,-90.,0));bQuiet=true;break;
            case 217: Visit(0);Walker->Place(FVector(16943,-27807,105),FRotator(12.,-86.,0));bQuiet=true;break;
            case 218: Visit(0);Walker->Place(FVector(20914,933,165),FRotator(12.,-129.,0));bQuiet=true;break;
            case 219: Visit(0);Walker->Place(FVector(7259,-5510,861),FRotator(3.,-81.,0));bQuiet=true;break;
            case 90: TimeLight(0); SetPage(ECampusPage::Cover);break;
            case 91: Visit(0); SetPage(ECampusPage::Album);break;
            case 92: Visit(2); SetPage(ECampusPage::Guide);break;
            case 93: Visit(2); NoticeTime=0;break;
            case 94: Visit(2); if(bLights) SwitchLamps();bQuiet=true;break;
            case 95: Visit(5); TimeLight(1); bQuiet=true;break;
            case 96: Visit(0); TimeLight(2); bQuiet=true;break;
            case 97:
            case 110:
            case 111:
            case 112:
            case 113:
            case 114:
            {
                Visit(0); FlipView(); bQuiet=true;
                TimeLight(Stage==111?1:Stage==113?2:0);
                if(Stage==97) Walker->Place(FVector(-11200,-11600,14800),FRotator(-29,2,0));
                if(Stage==110)Walker->Place(FVector(2500,-4210,1870),FRotator(-8,20,0));
                if(Stage==111)Walker->Place(FVector(-2920,0,330),FRotator(6,0,0));
                if(Stage==112)Walker->Place(FVector(27300,13500,800),FRotator(-6,-132,0));
                if(Stage==113)Walker->Place(FVector(-6700,-33800,8900),FRotator(-24,41,0));
                if(Stage==114)Walker->Place(FVector(8450,-6540,281),FRotator(-4,29,0));
                break;
            }
            case 98: TimeLight(0);Visit(0);QAStart=Walker->GetActorLocation();break;
            case 99: Visit(1);FlipView(); QAStart=Walker->GetActorLocation();break;
            case 100: if(bFree)FlipView();else Visit(1);break;
            case 101: Visit(3);bQuiet=false;break;
            case 102: Visit(0);SetPage(ECampusPage::Album);Activate(6);break;
            case 103: Visit(0);SetPage(ECampusPage::Album);Activate(5);break;
            case 104: Visit(0);SetPage(ECampusPage::Cover);TimeLight(1);break;
            case 105: Visit(0);SetPage(ECampusPage::Cover);TimeLight(2);break;
            case 106: Visit(10);TimeLight(1);bQuiet=true;break;
            case 107: Visit(3);TimeLight(1);bQuiet=true;break;
            case 108: Visit(15);TimeLight(1);bQuiet=true;break;
            case 109: Visit(1);TimeLight(2);bQuiet=true;break;
            case 115: case 116: Visit(2); SetControlRotation(FRotator(20,14,0));if(!Running[0])UseNearby();bQuiet=true;break;
            case 117: Visit(11);if(bBoard)UseNearby();bQuiet=true;break;
            case 118: Visit(6);SetControlRotation(FRotator(17,38,0));bQuiet=true;break;
            case 119: Visit(4);SetControlRotation(FRotator(-7,-90,0));bQuiet=true;break;
            case 120: SetPage(ECampusPage::Cover);break;
            case 121: case 122: case 123: case 124: case 125: case 126: case 127: case 128:
            case 129: case 130: case 131: case 132: case 133: case 134: case 135: case 136: case 137: case 138:
                QAStart=Walker->GetActorLocation();break;
            case 139: SetPage(ECampusPage::Album);SetAlbumPage(0,2);break;
            // Verify legacy and current local saves. Folder() resolves to this run's TestMemories.
            case 470:
            {
                const FString File=Folder()/TEXT("Album.txt");
                IFileManager::Get().MakeDirectory(*Folder(),true);
                FFileHelper::SaveStringToFile(TEXT("ZJ-1\n5\n2\n1\n1\n0\n0.0680\n"),*File);
                LoadBook();
                break;
            }
            case 471:
            {
                RateChoice=3;bShowFps=true;bLights=false;
                SaveBook();
                RateChoice=0;bShowFps=false;bLights=true;StampMask=0;LastStop=0;TimeOfDay=0;
                LoadBook();UpdateBudget();
                break;
            }
            case 472:Visit(LastStop);break;
            case 473:SetPage(ECampusPage::Guide);break;
            case 490:Visit(23);break;
            case 491:Visit(23);break;
            case 492:Visit(3);break;
            case 144: Visit(0); TimeLight(1); bQuiet=true;break;
            case 145: Visit(11); TimeLight(1); bQuiet=true;break;
            case 146: Visit(1); TimeLight(1); bQuiet=true;break;
            case 147: Visit(6); TimeLight(1); bQuiet=true;break;
            case 148: Visit(14); FlipView(); Walker->Place(FVector(26470,-17380,167),FRotator(-3,13,0)); bQuiet=true;break;
            case 284: Visit(5);SetControlRotation(FRotator(3,-138,0));bQuiet=true;break;
            case 366:case 367:case 368:case 369:
                Visit(6);TimeLight(0);bQuiet=true;
                if(Stage==366)Walker->Place(FVector(7264,-9120,482),FRotator(-6,90,0));
                if(Stage==367)Walker->Place(FVector(6800,-5380,482),FRotator(-3,0,0));
                if(Stage==368)Walker->Place(FVector(12560,-9460,482),FRotator(-7,81,0));
                if(Stage==369)Walker->Place(FVector(19680,5780,405),FRotator(12,90,0));
                break;
            // 276..281 is one visit through the actual interact input path.
            case 276:
                Visit(5);TimeLight(0);
                Walker->Place(FVector(27885,10900,114),FRotator(-28,-146,0));
                break;
            case 277:case 280:break;
            case 278:Walker->Place(FVector(24816,8140,-807),FRotator(-20,0,0));break;
            case 279:Walker->Place(FVector(24530,8140,-807),FRotator(-1,180,0));break;
            case 281:
                Visit(5);FlipView();bQuiet=true;
                Walker->Place(FVector(24870,8140,5880),FRotator(-86,-138,0));break;
            case 282:case 283:Visit(5);TimeLight(Stage==282?1:3);bQuiet=true;break;
            case 286:case 287:case 288:case 289:
                Visit(2);TimeLight(0);bQuiet=true;
                if(Stage==286)Walker->Place(FVector(8510,-6035,106),FRotator(-33,-36,0));
                if(Stage==287)Walker->Place(FVector(9005,-6059,106),FRotator(-15,-21,0));
                if(Stage==288)Walker->Place(FVector(8790,-6035,106),FRotator(-9,180,0));
                if(Stage==289)Walker->Place(FVector(9230,-5789,106),FRotator(-6,64,0));
                break;
            case 285: Visit(6);SetControlRotation(FRotator(9,18,0));bQuiet=true;break;
            case 290:case 291:
                Visit(0);FlipView();TimeLight(2);bQuiet=true;
                if(Stage==290)Walker->Place(FVector(15700,-17240,1730),FRotator(-34,4,0));
                else Walker->Place(FVector(25550,12500,1620),FRotator(-52,145,0));
                break;
            case 292:case 293:case 294:case 295:case 296:case 297:case 298:
            {
                // Known problem windows, approach path and grass at eye level.
                struct FPlantView { FVector Eye; double Pitch,Yaw; };
                const FPlantView Views[]={
                    {{5457,-6100,557},-5,-100},{{6384,9700,557},-4,-80},
                    {{3100,2200,167},-4,88},{{18000,-17060,151},-17,17},
                    {{4000,-7880,165},4,10},{{25720,-8010,163},2,-149},
                    {{16150,150,189},3,11}
                };
                const auto& V=Views[Stage-292];
                Visit(0);FlipView();TimeLight(0);bQuiet=true;
                Walker->Place(V.Eye-FVector(0,0,70),FRotator(V.Pitch,V.Yaw,0));
                break;
            }
            case 186: Visit(7);SetControlRotation(FRotator(12,-20,0));bQuiet=true;break;
            case 187: Visit(11);SetControlRotation(FRotator(21,-11,0));bQuiet=true;break;
            case 188: Visit(15);SetControlRotation(FRotator(27,-24,0));bQuiet=true;break;
            case 189: Visit(17);SetControlRotation(FRotator(25,36,0));bQuiet=true;break;
            case 190: Visit(14);SetControlRotation(FRotator(-4,33,0));bQuiet=true;break;
            case 191: Visit(9);SetControlRotation(FRotator(22,8,0));bQuiet=true;break;
            case 192: Visit(1);TimeLight(1);SetControlRotation(FRotator(6,19,0));bQuiet=true;break;
            case 193: Visit(12);TimeLight(1);bQuiet=true;break;
            case 149: Visit(14); FlipView(); Walker->Place(FVector(25790,-16515,186),FRotator(-8,128,0)); bQuiet=true;break;
            case 140: Visit(4); SetControlRotation(FRotator(-5,95,0)); break;
            case 141: Visit(0); ChangeQuality(0);bQuiet=true;break;
            case 142: Visit(2); ChangeQuality(0);bQuiet=true;break;
            case 143: Visit(0); ChangeQuality(2);bQuiet=true;break;
            default: Visit(0);break;
        }
    }
    if(Stage>=0 && Stage<CampusPlaces::Count)
    {
        int Light=0;FParse::Value(FCommandLine::Get(),TEXT("CampusLight="),Light);
        TimeLight(FMath::Clamp(Light,0,3));
    }
    float Fov=0;
    if(FParse::Value(FCommandLine::Get(),TEXT("CampusFov="),Fov)) Walker->Lens->SetFieldOfView(FMath::Clamp(Fov,22.f,110.f));
    FrameTimes.Reset();GPUTime.Reset();PrevReal=0;
    CallsSum=TriSum=0;HudFrames=0;
    HudUsec=FanUsec=AudioUsec=0.;
}
void ACampusGuide::Audit(int Stage)
{
    const FVector P=Walker->GetActorLocation();
    const bool Grounded=Walker->GetCharacterMovement()->IsMovingOnGround();
    const bool Standing=Page!=ECampusPage::Walk || bFree || (Grounded&&(bInLakeStudy?InStudyBounds(P):P.Z>-120));
    const bool InRange=Stage<0||Stage>=CampusPlaces::Count||FVector::Dist2D(P,CampusPlaces::Stops[Stage].Origin())<230;
    bool Passed=Standing&&InRange;
    if(Stage>=276&&Stage<=281)
    {
        const bool Inside=Stage>=277&&Stage<=279;
        Passed&=IsValid(LakeStudy)&&bInLakeStudy==Inside&&LakeStudy->IsHidden()!=Inside&&
            LakeStudy->GetActorEnableCollision()==Inside&&InStudyBounds(P)==Inside;
        if(Stage==276)Passed&=FindInteraction().Kind==FCampusInteraction::PaperBoat;
        if(Stage==278)Passed&=Notice.Contains(TEXT("致未来的你"));
        if(Stage==279)Passed&=FindInteraction().Kind==FCampusInteraction::Shore;
        if(Stage==280)Passed&=FVector::Dist2D(P,CampusPlaces::Stops[5].Origin())<100.;
    }
    if((Stage>=400 && Stage<470)||(Stage>=480&&Stage<488))Passed&=FrontCheck(Stage);
    const double Travel=FVector::Dist(QAStart,P);
    if(IsControlStage(Stage))Passed=ControlAudit(Stage);
    if(Stage>=800&&Stage<=827)Passed&=BookCheck(Stage);
    if(Stage>=855&&Stage<=872)Passed&=SupplyAudit(Stage);
    if(Stage>=885&&Stage<=911)Passed&=LootAudit(Stage);
    if(Stage>=600&&Stage<670)Passed&=RigAudit(Stage);
    if(Stage>=300&&Stage<366)
        Passed&=!PathStalled && Waypoint==WalkPath.Num() && WalkPath.Num()>1 && FVector::Dist(WalkPath.Last(),P)<34.;
    if(Stage==98||Stage==99 || (Stage>=150 && Stage<150+CampusPlaces::Count)) Passed&=Travel>27;
    if(Stage==100)Passed&=!bFree&&FVector::Dist2D(P,CampusPlaces::Stops[1].Origin())<230;
    if(Stage==101)Passed&=StampCount()>0 && PendingFile.IsEmpty();
    if(Stage==94)Passed&=!bLights&&Lamps.Num()>0;
    if(Stage==115||Stage==116) Passed&=Running[0]&&Spin[0]>.03f&&Fans.Num()==(CampusRooms::Count-1)*4;
    if(Stage==117)Passed&=MessageBoards.Num()>0&&!bBoard;
    switch(Stage)
    {
        case 2450: Passed&=Page==ECampusPage::Album&&PageNumber==5;break;
        case 258: Passed&=StampCount()>0&&PendingFile.IsEmpty()&&((StampMask&(1ull<<35))!=0);break;
        case 259: Passed&=Page==ECampusPage::Album&&PageNumber==5&&Cards.IsValidIndex(35)&&Cards[35]!=nullptr;break;
        case 200: Passed&=CheckInteriorDoors();break;
        case 201: Passed&=CheckStairways();break;
        case 202: Passed&=RoomNumber()>2 && Running[RoomNumber()] && Airflow>.01f && !Running[0];break;
        case 203: Passed&=RoomNumber()==INDEX_NONE&&CampusRooms::Find(P)!=INDEX_NONE;break;
        case 204: Passed&=Page==ECampusPage::Album&&PageNumber==3;break;
        case 490:case 491:
            Passed&=PendingFile.IsEmpty()&&Page==ECampusPage::Album&&PageNumber==3&&Choice==5
                &&Cards.IsValidIndex(23)&&Cards[23]!=nullptr&&((StampMask&(1ull<<23))!=0);
            break;
        case 470:Passed&=StampMask==5&&LastStop==2&&Quality==1&&TimeOfDay==1&&!bSound&&LookSpeed<.09f&&RateChoice==0&&!bShowFps&&bLights;break;
        case 471:Passed&=StampMask==5&&LastStop==2&&TimeOfDay==1&&RateChoice==3&&bShowFps&&!bLights;break;
        case 472:Passed&=Page==ECampusPage::Walk&&LastStop==2&&GEngine->GetMaxFPS()==120.f;break;
        case 473:Passed&=Page==ECampusPage::Guide&&GEngine->GetMaxFPS()==60.f;break;
        case 120: Passed&=Page==ECampusPage::Walk;break;
        case 121: Passed&=Travel>12.f;break;
        case 122: Passed&=Page==ECampusPage::Album;break;
        case 123: Passed&=Page==ECampusPage::Walk&&LastStop==2;break;
        case 124: Passed&=Running[0]&&Spin[0]>.02f&&Fans.Num()==(CampusRooms::Count-1)*4;break;
        case 125: Passed&=!bLights;break;
        case 126: Passed&=TimeOfDay==1;break;
        case 127: Passed&=bFree;break;
        case 128: Passed&=Travel>12.f;break;
        case 129: Passed&=!bFree&&Grounded;break;
        case 130: Passed&=StampCount()>0 && PendingFile.IsEmpty();break;
        case 131: Passed&=Page==ECampusPage::Guide;break;
        case 132: Passed&=Page==ECampusPage::Walk;break;
        case 133: Passed&=bQuiet;break;
        case 134: Passed&=LastStop==0;break;
        case 135: Passed&=Page==ECampusPage::Album;break;
        case 136: Passed&=PageNumber==1;break;
        case 137: Passed&=Page==ECampusPage::Walk&&LastStop==8;break;
        case 138: Passed&=Running[1]&&Spin[1]>.02f;break;
        case 139: Passed&=Cards.IsValidIndex(2)&&Cards[2]!=nullptr; break;
        default:break;
    }
    if(Stage>=500&&Stage<540)
    {
        auto* G=Walker->Gear.Get();
        Passed=Page==ECampusPage::Walk&&G->Active()&&G->CheckMeshes();
        if(Stage==500)Passed&=G->bWheel;
        if(Stage>=511&&Stage<=514)Passed&=G->Aim>.97f&&G->SightError()<.1f;
        if(Stage==521)Passed&=G->Shots==1&&G->Score>0;
        if(Stage==520)Passed&=G->Shots>0;
        if(Stage==531)Passed&=G->Shots>2;
        if(Stage==523)Passed&=G->Blocks>0&&G->Remaining[DreamGear::Ward]>0;
        if(Stage==524)Passed&=G->SpeedFactor()>2.f;
        if(Stage==525)Passed&=Walker->GetCharacterMovement()->JumpZVelocity>1450;
        if(Stage==526)Passed&=G->IsPhasing()&&Walker->GetActorEnableCollision()&&Grounded;
        if(Stage==529)Passed&=!G->IsPhasing()&&Walker->GetActorEnableCollision();
        if(Stage==527||Stage==528||Stage==530)Passed&=G->Throws>0;
        UE_LOG(LogTemp,Display,TEXT("GEAR_QA %d ammo=%d shots=%d points=%d throw=%d fog=%d can=%d blocks=%d ads=%.3f"),
            Stage,G->Ammo[G->Selected],G->Shots,G->Score,G->Throws,G->CountFX(FDreamDebris::Fog),G->CountFX(FDreamDebris::Canister),G->Blocks,G->Aim);
    }
    if(Stage>=570&&Stage<=572)
        UE_LOG(LogTemp,Display,TEXT("EXAM_QA %d page=%d sheet=%d questions=%d index=%d done=%d correct=%d score=%d q8=%d"),Stage,int(Page),int(ExamSheet!=nullptr),ExamQuestions.Num(),ExamIndex,int(bExamDone),ExamCorrect,ExamScore,ExamQuestions.Num()==8?ExamQuestions[7].Correct:-1);
    if(Stage>=550&&Stage<=558)
        Passed=Page==ECampusPage::Storm&&Storm&&Storm->Valid()&&(Storm->bVisible==(Stage==554||Stage==555))&&(!Walker->Gear->Active())&&!bHideWorld;
    if(Stage>=560&&Stage<=569)
        Passed=Page==ECampusPage::Storm&&Storm&&Storm->Valid()&&Storm->bVisible==(Stage>=563&&Stage<=567)&&!Walker->Gear->Active();
    if(Stage==559)Passed=Page==ECampusPage::Cover&&!Storm&&Choice==3;
    if(Stage>=570&&Stage<=599)Passed=PaperAudit(Stage);
    FrameTimes.Sort();
    const double Median=FrameTimes.IsEmpty()?0.:FrameTimes[FrameTimes.Num()/2]*1000;
    const auto Tail=[this](int Percent)
    {
        if(FrameTimes.IsEmpty())return 0.;
        return FrameTimes[FMath::Clamp(FMath::CeilToInt(Percent*.01*FrameTimes.Num())-1,0,FrameTimes.Num()-1)]*1000.;
    };
    int Slow=0;
    for(double Interval:FrameTimes)Slow+=Interval>1./30.;
    GPUTime.Sort();
    const int Samples=FMath::Max(1,FrameTimes.Num());
    FDynamicResolutionStateInfos Info;
    GEngine->GetDynamicResolutionCurrentStateInfos(Info);
    const bool Auto=Info.Status==EDynamicResolutionStatus::Enabled;
    const float Ratio=Auto?Info.ResolutionFractionApproximations[GDynamicPrimaryResolutionFraction]*100.f:0.f;
    FString Line=FString::Printf(TEXT("%03d %s  loc=%s grounded=%d  median=%.1fms (%d frames)  moved=%.2f lights=%d panels=%d stamps=%d audio=%d"),
        Stage,Passed?TEXT("OK"):TEXT("FAIL"),*P.ToString(),int(Grounded),Median,FrameTimes.Num(),Travel,Lamps.Num(),Screens.Num(),StampCount(),int(Voice&&Voice->IsPlaying()));
    Line+=FString::Printf(TEXT("  p95=%.2f p99=%.2f max=%.2f slow=%d gpu=%.2f calls=%d prim=%d dyn=%.1f hud=%.1f fan=%.1f audioUS=%.1f page=%d item=%d modal=%d hide=%d\n"),
        Tail(95),Tail(99),Tail(100),Slow,GPUTime.IsEmpty()?0.:GPUTime[GPUTime.Num()/2],
        int(CallsSum/Samples),int(TriSum/Samples),Ratio,HudUsec/FMath::Max(1,HudFrames),
        FanUsec/FMath::Max(1,TourFrames),AudioUsec/FMath::Max(1,TourFrames),int(Page),Choice,int(Dialog),int(bHideWorld));
    if(IsControlStage(Stage))
    {
        const auto* G=Walker->Gear.Get();
        Line.RemoveFromEnd(TEXT("\n"));
        Line+=FString::Printf(TEXT(" checkpoint=%d fov=%.2f smoke=%.3f gear=%d energy=%d crouch=%d prone=%d height=%.1f map=%d drop=%.1f jolt=%.1f\n"),
            Waypoint,Walker->Lens->FieldOfView,G->SmokeBlind,
            G->Selected,G->Energy,int(Walker->IsCrouched()),int(Walker->IsProne()),
            Walker->Lens->GetComponentLocation().Z-Walker->GetActorLocation().Z+89.-Walker->BaseAdjustment(),int(bMapMode&&Page==ECampusPage::Album),
            TestEyeHeight-TestLowest,TestJolt);
        if(Stage>=912&&Stage<=923)
        {
            Line.RemoveFromEnd(TEXT("\n"));
            Line+=FString::Printf(TEXT(" bag=%d tab=%d cursor=%d from=%d dragging=%d cell=%d bound=%d\n"),
                int(G->bWheel),G->BagTab,G->WheelIndex,BagDragFrom,int(bBagDragging),G->CellItem(G->WheelIndex),G->Quick[1]);
        }
        if(Stage>=836&&Stage<=839)
        {
            Line.RemoveFromEnd(TEXT("\n"));
            Line+=FString::Printf(TEXT(" dust=%d sweeps=%d size=%.1f left=%.2f\n"),G->DustAreas(),G->DustSweeps(),G->DustExtent(),G->DustTime());
        }
        if(Stage==757||Stage==758||Stage==762||Stage==763)
        {
            Line.RemoveFromEnd(TEXT("\n"));
            if(Stage==757||Stage==758)Line+=FString::Printf(TEXT(" contact=%.2f\n"),TestWallContact);
            else Line+=FString::Printf(TEXT(" range=%.1f,%.1f,%.1f\n"),TestThrowRange.X,TestThrowRange.Y,TestThrowRange.Z);
        }
    }
    Report+=Line;
    UE_LOG(LogTemp,Display,TEXT("Campus QA %s"),*Line);
    FFileHelper::SaveStringToFile(Report,*(TourPath/TEXT("check.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
void ACampusGuide::TourTick()
{
#if WITH_EDITOR
    if(GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) return;
#endif
    if(!GEngine||!GEngine->GameViewport||!GEngine->GameViewport->Viewport)return;
    if(FScreenshotRequest::IsScreenshotRequested())return;
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("CampusReel"))){ReelTick();return;}
#endif
    if(TourFrames==0)
    {
        ++TourStep;
        if(!TourSequence.IsValidIndex(TourStep))
        {
            Report+=TEXT("FINISHED\n");
            FFileHelper::SaveStringToFile(Report,*(TourPath/TEXT("check.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            FGenericPlatformMisc::RequestExit(false);
            return;
        }
        TourStage(TourSequence[TourStep]);
    }
    const int Stage=TourSequence[TourStep];
    const int MinFrames=Stage==745?270:Stage>=757&&Stage<=759?100:0;
    const int Frames=FMath::Max(MinFrames,StageWait)+(TourStep==0?45:0);
    ++TourFrames;
    const double Now=FPlatformTime::Seconds();
    if(TourFrames>Frames/2 && PrevReal>0)
    {
        FrameTimes.Add(Now-PrevReal);
        CallsSum+=GNumDrawCallsRHI[0];TriSum+=GNumPrimitivesDrawnRHI[0];
        const uint32 Cycles=RHIGetGPUFrameCycles(0);
        if(Cycles)GPUTime.Add(FPlatformTime::ToMilliseconds(Cycles));
    }
    PrevReal=Now;
    if(IsControlStage(Stage))ControlTick(Stage,Frames);
    if(Stage>=855&&Stage<=872)SupplyTick(Stage);
    if(Stage>=885&&Stage<=911)LootTick(Stage);
    if(Stage>=276&&Stage<=280)
    {
        Explore(GetWorld()->GetDeltaSeconds());
        if((Stage==277||Stage==278||Stage==280)&&(TourFrames==7||TourFrames==9))
            InputKey(FInputKeyEventArgs::CreateSimulated(KeyFor(EKeys::E),TourFrames==7?IE_Pressed:IE_Released,TourFrames==7?1.f:0.f));
    }
    if(Stage>=600&&Stage<670)RigTick(Stage,Frames);
    if(Stage>=500&&Stage<540)
    {
        auto* G=Walker->Gear.Get();
        G->BeginAim((Stage>=511&&Stage<=514)||Stage==521);
        G->Update(GetWorld()->GetDeltaSeconds(),this,G->bWheel,bSound,82.f,false);
        if(Stage>=523&&Stage<=530&&TourFrames==6)
        {
            if(Stage==527||Stage==528||Stage==530){G->Trigger(true,true);G->Trigger(false,false);}
            else G->CastRune(G->Selected);
        }
        if(Stage==523&&TourFrames==Frames-4)G->Absorb(5.f);
        if(Stage==529&&TourFrames==9)G->ClearVeil();
        if(Stage==520||Stage==521||Stage==531)
        {
            const int T=Stage==520?Frames-2:14;
            G->Trigger(TourFrames==T,TourFrames>=T&&TourFrames<Frames-1);
        }
        G->MoveCamera(GetWorld()->GetDeltaSeconds(),FVector2D::ZeroVector,0,false,false);
    }
    if((Stage>=400 && Stage<470)||(Stage>=480&&Stage<488))FrontTest(Stage);
    if(Stage>=576&&Stage<=599)PaperTick(Stage);
    if(Stage>=120 && Stage<=138)
    {
        if(Page==ECampusPage::Walk)Explore(GetWorld()->GetDeltaSeconds()); else MenuInput();
        const FKey Events[]={EKeys::Enter,EKeys::W,EKeys::M,EKeys::Three,EKeys::E,EKeys::F,EKeys::T,EKeys::V,EKeys::E,EKeys::V,EKeys::P,EKeys::Escape,EKeys::Escape,EKeys::H,EKeys::R,EKeys::M,EKeys::E,EKeys::Three,EKeys::E};
        const bool Hold=Stage==121||Stage==128;
        if(TourFrames==4 || TourFrames==(Hold?Frames-5:6))
        {
            const bool Down=TourFrames==4;
            InputKey(FInputKeyEventArgs::CreateSimulated(Events[Stage-120],Down?IE_Pressed:IE_Released,Down?1.f:0.f));
        }
    }
    if(Stage==98||Stage==99 || (Stage>=150 && Stage<150+CampusPlaces::Count))
        if(TourFrames>5 && TourFrames<Frames-5) Walker->Navigate(1,0,Stage==99?.65f:0.f,false);
    if(Stage>=300&&Stage<366)
    {
        StepWalkTest();
        if(Waypoint<WalkPath.Num()&&!PathStalled)return;
        if(!PathStalled&&TourFrames>5&&TimeOnLeg<.37)
        {
            TimeOnLeg+=GetWorld()->GetDeltaSeconds();
            return;
        }
    }
    if((Stage==101||Stage==258||Stage==490||Stage==491||Stage==492)&&TourFrames==Frames/2)Snap();
    if((Stage==490||Stage==491)&&TourFrames==Frames/2+1)SetPage(ECampusPage::Album);
    if(Stage==492&&TourFrames==Frames/2+1)
    {
        // Isolated exit case. Check the photo, thumbnail and stamp on disk after process exit.
        Report+=PhotoJob.IsValid()?TEXT("492 QUIT DURING WRITE\n"):TEXT("492 ALREADY SAVED\n");
        FFileHelper::SaveStringToFile(Report,*(TourPath/TEXT("check.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FGenericPlatformMisc::RequestExit(false);
        return;
    }
    if(TourFrames>=Frames && TravelFade<=0 && PendingFile.IsEmpty())
    {
        Audit(Stage);
        const FString File=TourPath/FString::Printf(TEXT("view-%03d.png"),Stage);
        if(!FParse::Param(FCommandLine::Get(),TEXT("CampusNoImages")))
            FScreenshotRequest::RequestScreenshot(File,false,false);
        TourFrames=0;
    }
}




// Capsule probes check every doorway with the same collision profile as the player.
// This runs exclusively under -CampusTour, never during interactive play.
bool ACampusGuide::CheckInteriorDoors()
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(CampusDoorQA),false,Walker);
    const auto Capsule=FCollisionShape::MakeCapsule(28.f,89.f);
    int Checks=0,Bad=0;
    auto Door=[&](FVector A,FVector B,const FString& Name)
    {
        ++Checks;
        FHitResult Hit;
        const FVector Rise(0,0,112.);
        bool Clear=!GetWorld()->SweepSingleByChannel(Hit,A+Rise,B+Rise,FQuat::Identity,ECC_Pawn,Capsule,Q);
        const FString Object=Clear?TEXT(""):GetNameSafe(Hit.GetActor());
        for(FVector V:{A,(A+B)*.5,B})
        {
            FHitResult Floor;
            if(!GetWorld()->LineTraceSingleByChannel(Floor,V+FVector(0,0,31),V-FVector(0,0,26),ECC_Pawn,Q)
                || Floor.ImpactNormal.Z<.7||FMath::Abs(Floor.ImpactPoint.Z-V.Z)>22.)Clear=false;
        }
        if(!Clear)
        {
            ++Bad;
            if(Bad<55)Report+=FString::Printf(TEXT("blocked %s  %s -> %s by %s (%s)\n"),*Name,*A.ToString(),*B.ToString(),*Object,*Hit.ImpactPoint.ToString());
        }
    };
    int FansOK=0;
    for(int I=0;I<CampusRooms::Count;++I)
    {
        const auto& R=CampusRooms::Rooms[I];
        if(RoomRotors[I].Num()==(R.Lab?0:4))++FansOK;
        for(int End:{-1,1})
        {
            const double V=End*(R.Depth/2.-1.36);
            Door(R.Local(R.Width*.5+1.,V),R.Local(R.Width*.5-1.27,V),
                 FString::Printf(TEXT("room %d door %d"),I,End));
        }
    }
    for(auto R:CampusRooms::Readings)
    {
        const FVector C((R.North-R.Depth*.5+1.36)*100.,R.East*100.,R.Floor*100.);
        Door(C+FVector(0,604,0),C+FVector(0,372,0),TEXT("library"));
    }
    for(double A:{-236.,-278.,-322.})for(double B:{190.4,260.8})
        for(int Level=0;Level<5;++Level) for(int J=0;J<10;++J)for(int Side:{-1,1})
        {
            if(J==0&&Side<0)continue;
            const FVector C((B+(J-4.5)*4.44)*100,A*100,Level*350.+12.);
            Door(C+FVector(0,55*Side,0),C+FVector(0,285*Side,0),TEXT("dorm"));
            Door(C+FVector(47*Side,713*Side,0),C+FVector(47*Side,836*Side,0),TEXT("balcony"));
        }
    for(double S:{-1.,1.})for(int F=0;F<6;++F)
    {
        const double Z=CampusRooms::MainFloor*100.+F*410.;
        Door(FVector(18518.5,S*954.,Z),FVector(18518.5,S*1227.,Z),TEXT("cross hall"));
        if(F<4)Door(FVector(18518.5,S*1863.,Z),FVector(18518.5,S*2131.,Z),TEXT("wing"));
        if(F>0)Door(FVector(18522.,S*542.8,Z),FVector(18848.,S*542.8,Z),TEXT("upper room"));
    }
    Report+=FString::Printf(TEXT("door probes=%d blocked=%d; room fans correct=%d/%d\n"),Checks,Bad,FansOK,CampusRooms::Count);
    return Bad==0 && FansOK==CampusRooms::Count && Checks==2*CampusRooms::Count+CampusRooms::ReadingCount+1140+30;
}
bool ACampusGuide::CheckStairways()
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(CampusStairsQA),false,Walker);
    const auto Capsule=FCollisionShape::MakeCapsule(28.f,89.f);
    int Samples=0,Faults=0,Routes=0;
    auto Test=[&](FVector Loc)
    {
        ++Samples;
        FHitResult Floor;
        bool FloorOK=GetWorld()->LineTraceSingleByChannel(Floor,Loc+FVector(0,0,26),Loc-FVector(0,0,26),ECC_Pawn,Q)
               && Floor.ImpactNormal.Z>.78 && FMath::Abs(Floor.ImpactPoint.Z-Loc.Z)<11.;
        bool Clear=!GetWorld()->OverlapBlockingTestByChannel(Loc+FVector(0,0,111.),FQuat::Identity,ECC_Pawn,Capsule,Q);
        if(!FloorOK||!Clear)
        {
            ++Faults;
            if(Faults<34)Report+=FString::Printf(TEXT("stair at %s floor=%d gap=%d surface=%.1f\n"),*Loc.ToString(),int(FloorOK),int(Clear),Floor.ImpactPoint.Z);
        }
    };
    auto Flight=[&](FVector A,FVector B,int Steps)
    {
        ++Routes;
        for(int J=0;J<Steps;++J)
        {
            FVector P=FMath::Lerp(A,B,(J+.5)/Steps);
            P.Z=FMath::Lerp(A.Z,B.Z,double(J+1)/Steps);
            Test(P);
        }
    };
    auto Standard=[&](double X,double Y,double D,int Levels)
    {
        for(int F=0;F<Levels-1;++F)
        {
            const double Z=12.+378.*F;
            Flight(FVector((Y+1.58)*100,(X+2.)*100,Z),FVector((Y+1.58)*100,(X-3.23)*100,Z+189.),12);
            Flight(FVector((Y+D-1.58)*100,(X-3.23)*100,Z+189.),FVector((Y+D-1.58)*100,(X+2.)*100,Z+378.),12);
            for(double V:{1.58,D*.5,D-1.58})Test(FVector((Y+V)*100,(X-4.96)*100,Z+189.));
        }
    };
    for(double X:{-99.6,-58.8,58.8,99.6})
    {
        Standard(X,69.6,6.08,4);
        Standard(X,X>90?49.8:38.,X>90?5.44:5.89,2);
    }
    for(double X:{-100.8,-58.4})Standard(X,208.8,6.1,4);
    for(double E:{-59.6,53.49,-18.465,12.355})for(int F=0;F<(FMath::Abs(E)<20.?5:3);++F)
    {
        const double Z=CampusRooms::MainFloor*100.+410*F;
        const double N=19316.-355.*1.319,Far=19316.+168.*1.319;
        Flight(FVector(N,(E+1.58)*100,Z),FVector(Far,(E+1.58)*100,Z+205.),12);
        Flight(FVector(Far,(E+4.53)*100,Z+205.),FVector(N,(E+4.53)*100,Z+410.),12);
        Test(FVector(Far+180.,(E+3.055)*100,Z+205.));
    }
    for(double A:{-236.,-278.,-322.})for(double B:{190.4,260.8})
        for(int F=0;F<4;++F)
        {
            const double Z=12.+350*F;
            Flight(FVector((B-20.967)*100,A*100-146.,Z),FVector((B-20.967)*100,A*100-716.,Z+175.),12);
            Flight(FVector((B-18.987)*100,A*100-716.,Z+175.),FVector((B-18.987)*100,A*100-146.,Z+350.),12);
            Test(FVector((B-20.)*100,A*100-879.,Z+175.));
        }
    const double H=CampusRooms::MainFloor*100.-.9;
    for(int I=0;I<7;++I)Test(FVector(20460.+45.5*(I+.5),0,FMath::Lerp(H,CampusRooms::RearBase*100.,I/7.)));
    for(double X:{-1220.,1220.})for(int I=0;I<=12;++I)
        Test(FVector(20460.+647.*I/12.,X,FMath::Lerp(H-.3,CampusRooms::RearBase*100.,I/12.)));
    Report+=FString::Printf(TEXT("stair flights=%d landing, step and ramp probes=%d faults=%d\n"),Routes,Samples,Faults);
    return Faults==0;
}


// Deterministic walks use ACharacter movement. Waypoints are reached by walking,
// never by replay, teleport or switching collision off between the endpoints.
void ACampusGuide::BeginWalkTest(int Stage)
{
    Visit(0);bQuiet=true;
    WalkPath.Reset();Waypoint=1;TimeOnLeg=0;PathStalled=false;
    auto Add=[&](double E,double N,double Floor){WalkPath.Add(FVector(N*100.,E*100.,Floor*100.+92.));};
    const double Z=CampusRooms::MainFloor;
    switch(Stage)
    {
        case 300: Add(0,175.,.867);Add(0,204.,Z);Add(0,210.,.055);break;
        case 301: Add(0,211.,.055);Add(0,202.,Z);Add(0,177.,Z);break;
        case 302: Add(11.29,211.5,.045);Add(11.29,204.,Z);Add(8.12,204.,Z);break;
        case 303: Add(-11.73,204.22,Z);Add(-11.73,211.2,.05);break;
        case 304: Add(21.36,184.61,Z);Add(21.36,190.,Z);Add(21.36,195.1,Z);break;
        case 305: Add(30.102,184.89,Z);Add(30.102,190.53,Z);break;
        case 306: Add(-53.916,83.12,.12);Add(-56.97,83.12,.12);Add(-60.32,83.12,.12);break;
        case 307: Add(-53.71,113.52,.12);Add(-56.29,113.52,.12);Add(-59.75,113.52,.12);break;
        case 308: Add(-278,205.94,.12);Add(-273,205.94,.12);Add(-271.681,206.41,.12);Add(-268.91,206.41,.12);break;
        case 309: Add(-278,188.18,14.12);Add(-284.5,188.18,14.12);Add(-284.67,187.72,14.12);Add(-286.94,187.72,14.12);break;
        case 310: case 311: case 312: case 313: case 314:
        {
            const double X=Stage==310||Stage==311?-58.8:Stage==312?99.6:Stage==313?-100.8:58.8;
            const double D=Stage==313?6.1:Stage==314?5.89:6.08;
            const double Y=Stage==313?208.8:Stage==314?38.:69.6;
            const int StartLevel=Stage==311?2:0;
            const int FlightPairs=Stage==310?3:1;
            for(int J=0;J<FlightPairs;++J)
            {
                const double H=.12+3.78*(StartLevel+J);
                Add(X+4.65,Y+1.58,H);
                Add(X-4.882,Y+1.58,H+1.89);
                Add(X-4.882,Y+D-1.58,H+1.89);
                Add(X+4.65,Y+D-1.58,H+3.78);
            }
            if(Stage==310)
            {
                Add(X+5.05,Y+6.08+1.36,11.46);
                Add(X-1.55,Y+6.08+1.36,11.46);
            }
            if(Stage==311)for(int I=0;I<WalkPath.Num()/2;++I)WalkPath.Swap(I,WalkPath.Num()-I-1);
            break;
        }
        case 315: case 316:
        {
            double X=Stage==315?53.49:-59.6;
            Add(X+1.58,185.22,Z);Add(X+1.58,197.39,Z+2.05);
            Add(X+4.53,197.39,Z+2.05);Add(X+4.53,185.22,Z+4.1);
            break;
        }
        case 317: case 318:
        {
            double A=Stage==317?-278:-236,B=Stage==317?190.4:260.8;
            for(int L=0;L<(Stage==317?4:1);++L)
            {
                double H=.12+3.5*L;
                Add(A,B-20.967,H);Add(A-8.75,B-20.967,H+1.75);Add(A-8.75,B-18.987,H+1.75);Add(A,B-18.987,H+3.5);
            }
            if(Stage==318)for(int I=0;I<WalkPath.Num()/2;++I)WalkPath.Swap(I,WalkPath.Num()-I-1);
            break;
        }
        case 319: case 320:
        {
            double A=-169.5+(Stage==319?-25.13:25.13);
            Add(A,242.12,.06);Add(A,252.8,4.34);Add(A,254.56,4.45);
            Add(-169.5,254.56,4.45);Add(-169.5,272.14,4.45);
            break;
        }
        case 321: case 322: case 323: case 324:
        {
            const double Y=Stage==323?260.65:127.36;
            double A=Stage==323?-100.8:Stage==322?58.8:-99.6;
            double B=Stage==323?-58.4:Stage==322?99.6:-58.8;
            const double H=Stage==324?7.68:3.9;
            Add(A+4.81,Y,H);Add(B+4.81,Y,H);break;
        }
        case 326: Add(-95.82,260.65,7.68);Add(-53.59,260.65,7.68);break;
        case 327: Add(0,190.99,Z);Add(5.11,190.99,Z);Add(5.11,197.32,Z);break;
        case 328: Add(0,191.03,Z);Add(-5.14,191.03,Z);Add(-5.14,184.02,Z);break;
        case 329: Add(112.165,-48.33,.07);Add(112.165,-30.04,.13);Add(114.75,-30.04,.13);Add(114.75,1.91,.15);break;
        case 330: Add(114.75,-14.48,.145);Add(114.75,-5.85,.145);Add(131.08,-5.85,.015);break;
        case 331: Add(114.75,-14.48,.145);Add(114.75,-5.85,.145);Add(98.6,-5.85,.015);break;
        case 332: Add(-104.44,-46.2,.02);Add(-104.44,-32.21,.138);Add(-104.44,-19.61,.138);break;
        case 333: Add(-99.16,-46.2,.02);Add(-99.16,-32.21,.138);Add(-99.16,-19.61,.138);break;
        case 334: Add(-129.3,-30.84,.02);Add(-120.47,-30.84,.138);break;
        case 335: Add(-74.1,-30.84,.02);Add(-80.11,-30.84,.138);break;
        case 336: Add(107.62,-48.33,.07);Add(107.62,-39.04,.135);break;
        case 337: case 338: case 339: case 340:
        {
            const double Sign=Stage==337||Stage==339?1.:-1.;
            const double T=Sign*15.41;
            if(Stage<=338)
            {
                Add(0,191.,Z);Add(Sign*5.23,191.,Z);Add(Sign*5.23,185.185,Z);Add(T,185.185,Z);
            }
            const int Levels=Stage==337?2:5;
            for(int J=0;J<Levels;J++)
            {
                const double H=Z+4.1*J;
                Add(T-1.475,185.21,H);Add(T-1.475,197.47,H+2.05);
                Add(T+1.475,197.47,H+2.05);Add(T+1.475,185.21,H+4.1);
            }
            const double High=Z+4.1*Levels;
            Add(Sign*5.428,185.185,High);Add(Sign*5.428,189.02,High);
            if(Stage>338)for(int K=0;K<WalkPath.Num()/2;++K)WalkPath.Swap(K,WalkPath.Num()-1-K);
            break;
        }
        case 341: case 342: case 343: case 344:
        {
            const double H=Z+4.1*(Stage-341);
            Add(-22.54,185.185,H);Add(22.26,185.185,H);
            if(Stage==341)
            {
                WalkPath.Reset();
                Add(-22.54,185.185,H);Add(-5.163,185.185,H);Add(-5.163,191.,H);
                Add(5.163,191.,H);Add(5.163,185.185,H);Add(22.26,185.185,H);
            }
            break;
        }
        case 345: case 346: case 347: case 348: case 349: case 350:
        {
            const int F[]={1,2,3,4,5,5};
            const double S=Stage==346||Stage==348||Stage==350?-1.:1.;
            const double H=Z+4.1*F[Stage-345];
            Add(S*15.14,185.21,H);Add(S*5.428,185.21,H);Add(S*5.428,189.25,H);
            break;
        }
        case 351: Add(9.626,194.,Z+8.2);Add(9.626,191.92,Z+8.2);Add(1.47,191.92,Z+8.2);Add(1.47,198.85,Z+8.2);break;
        case 352: Add(-5.428,188.4,Z+8.2);Add(-5.428,199.711,Z+8.2);break;
        case 353: Add(9.654,194.82,Z+4.1);Add(2.277,194.82,Z+4.1);break;
        case 354: case 355:
        {
            const double S=Stage==354?1.:-1.;
            Add(0,-33.8,.02);Add(0,19.9,.05);
            Add(S*6.74,25.,.05);Add(S*6.74,36.,.05);
            Add(S*6.74,42.,-.38);Add(S*6.74,139.3,-.38);
            Add(S*6.74,146.,.05);Add(S*6.74,162.,.05);Add(0,168.,.39);
            Add(0,178.,Z);Add(0,199.,Z);Add(0,212.,.044);
            if(Stage==355)for(int I=0;I<WalkPath.Num()/2;++I) WalkPath.Swap(I,WalkPath.Num()-1-I);
            break;
        }
        case 356: case 357:
        {
            const double S=Stage==356?1.:-1.;
            Add(S*14.,185.185,Z+4.1);Add(S*1.61,185.185,Z+4.1);
            Add(S*1.61,180.06,Z+4.1);Add(S*10.11,180.06,Z+4.1);
            break;
        }
        case 358: Add(0,191.,Z);Add(5.23,191.,Z);Add(5.23,185.185,Z);Add(21.36,185.185,Z);Add(21.36,194.23,Z);break;
        case 359: Add(21.36,194.23,Z);Add(21.36,185.185,Z);Add(5.23,185.185,Z);Add(5.23,191.,Z);Add(0,191.,Z);Add(0,211.6,.05);break;
        case 360:case 361:case 362:case 363:case 364:case 365:
        {
            // Front bridges pass the staircase on its landing side.
            const int Wing=(Stage-360)%3;
            const double H=Stage<363?3.9:7.68;
            const double X=Wing==1?158.4:0.;
            if(Wing==2)
            {
                Add(-95.8,211.85,H);Add(-66.5,211.85,H);Add(-66.5,209.47,H);Add(-53.62,209.47,H);
            }
            else
            {
                Add(X-94.6,72.64,H);Add(X-66.90,72.64,H);Add(X-66.90,70.27,H);Add(X-54.02,70.27,H);
            }
            break;
        }
        case 325: Add(-169.5,254.56,4.45);Add(-144.37,254.56,4.45);Add(-144.37,252.72,4.34);Add(-144.37,242.14,.06);break;
        default:break;
    }
    if(WalkPath.Num()<2){PathStalled=true;return;}
    FRotator View=(WalkPath[1]-WalkPath[0]).Rotation();View.Pitch=0.;
    Walker->Place(WalkPath[0],View);QAStart=WalkPath[0];
}
void ACampusGuide::StepWalkTest()
{
    if(Waypoint>=WalkPath.Num()||PathStalled||TourFrames<6)return;
    const FVector Now=Walker->GetActorLocation();
    const FVector Delta=WalkPath[Waypoint]-Now;
    if(Delta.Size2D()<=13.5 && FMath::Abs(Delta.Z)<27.)
    {
        Walker->Halt();
        ++Waypoint;TimeOnLeg=0.;
        return;
    }
    TimeOnLeg+=GetWorld()->GetDeltaSeconds();
    const double Limit=3.+FVector::Dist2D(WalkPath[Waypoint-1],WalkPath[Waypoint])/230.;
    if(TimeOnLeg>Limit || TourFrames>12500)
    {
        Report+=FString::Printf(TEXT("path stalled at %d/%d  feet %s   destination %s\n"),Waypoint,WalkPath.Num(),*Now.ToString(),*WalkPath[Waypoint].ToString());
        PathStalled=true;
        Walker->Halt();
        return;
    }
    SetControlRotation(FRotator(0,Delta.Rotation().Yaw,0));
    Walker->Navigate(1.,0.,0.,Delta.Size2D()>110.);
}
