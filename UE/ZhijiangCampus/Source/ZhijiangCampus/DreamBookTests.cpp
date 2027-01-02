#include "CampusGuide.h"
#include "CampusDoors.h"
#include "CampusWalker.h"
#include "DreamBook.h"
#include "DreamGear.h"
#include "Camera/CameraComponent.h"

// Each capture can run alone. The first nine exercise the optional archive.
// All campus tests use the same placement, pursuit and spell clock as play.
void ACampusGuide::BookStage(int Stage)
{
    if(Storm)EndStorm();
    if(bDemo)EndBooks();
    BeginBooks();
    TestFan=false;
    if(!bDemo||!Monsters.IsEmpty()||Books)return;
    auto* G=Walker->Gear.Get();
    auto Run=[&](float Seconds)
    {
        for(int N=FMath::RoundToInt(Seconds*60);N>0;--N)
        {
            if(Books)Books->Advance(1.f/60);
            else AdvanceMonsters(1.f/60);
        }
    };
    if(Stage<809)
    {
        ChooseSubject(Stage-800);
        PreviewBooks();
        if(!Books)return;
        const float Sample[]={1.25f,4.32f,4.47f,4.04f,4.63f,4.56f,3.43f,4.85f,4.28f};
        Run(Sample[Stage-800]);
        TestFan=Books->Complete()&&!Books->bTrial&&Books->Subject==Stage-800;
        return;
    }
    Visit(3);
    Walker->Place(FVector(-2310,-21140,99.08),FRotator::ZeroRotator);
    NoticeTime=TravelFade=0;
    G->Select(DreamGear::Kite,true);
    ChooseSubject(Stage<=817?Stage-809:0);
    if(!AddMonster())return;
    auto* Spirit=Monsters[0].Get();
    if(Stage<=817)
    {
        Run(5.54f);
        TestFan=Spirit->Subject==Stage-809&&Cursed(Stage-809)&&Spirit->bStruck&&G->Health<100;
        if(Stage==817)TestFan&=G->Energy==0&&G->bEnergySealed;
    }
    else if(Stage==818)
    {
        TestFan=true;
        for(int I=1;I<ADreamBook::Count;I++)
        {
            ChooseSubject(I-ADreamBook::Count);
            if(!AddMonster()||Monsters.Last()->Subject!=I){TestFan=false;return;}
        }
        ChooseSubject(ADreamBook::Count);
        Run(3.23f);
        TestFan&=Monsters.Num()==9&&SceneSubject==0&&Spirit->Age>=ADreamBook::Wind;
    }
    else if(Stage==819)
    {
        for(int I=0;I<21;I++)G->Update(.016f,this,false,false,82,false);
        Walker->Lens->SetWorldRotation((Spirit->GetActorLocation()-Walker->Lens->GetComponentLocation()).Rotation());
        G->Trigger(true,true);
        TestFan=Spirit->HP<100&&Spirit->Recoil>0;
    }
    else if(Stage==820)
    {
        G->CastRune(DreamGear::Ward);Run(5.5f);
        TestFan=Spirit->bEvaded&&!Cursed(0)&&G->Health==100;
    }
    else if(Stage==821)
    {
        Run(3.46f);
        Walker->AddActorWorldOffset(FVector(0,197,0));Run(2.f);
        TestFan=Spirit->bEvaded&&!Cursed(0)&&G->Health==100;
        if(!Doors||!Doors->DoorCount()){TestFan=false;return;}
        // A closed classroom door blocks the same attack and the flying body.
        const bool Open=Doors->IsOpen(0);
        const FVector Entry=Doors->Threshold(0),N=Doors->Inward(0);
        if(Open)Doors->Use({FCampusInteraction::Door,Entry,0});
        Doors->Update(.55f);
        Walker->Place(Entry-N*93.+FVector(0,0,92),N.Rotation());
        LastReader=Walker->GetActorLocation();
        Spirit->PlaceOnCampus(Entry+N*93.+FVector(0,0,152),false,0);
        Run(5.5f);
        TestFan&=G->Health==100&&Spirit->Age==0&&(Spirit->GetActorLocation()-Entry).Dot(N)>0;
        if(Open){Doors->Use({FCampusInteraction::Door,Entry,0});Doors->Update(.55f);}
    }
    else if(Stage==822)
    {
        ToggleFreeze();
        const FVector Before=Spirit->GetActorLocation();
        Run(3.2f);
        TestFan=Spirit->Age==0&&Before.Equals(Spirit->GetActorLocation());
        G->Select(DreamGear::Pepsi,true);
        G->Health=2.f;
        G->Trigger(false,false,true,true);
        for(int I=0;I<12;++I)G->Update(.1f,this,false,false,82,false);
        TestFan&=G->Health==0&&G->Stock[DreamGear::Pepsi]==0;
        Run(.05f);
        TestFan&=G->Health==100&&bFreeze&&Spirit->Age==0;
        G->Select(DreamGear::Kite,true);
        ToggleFreeze();
        TestFan&=Spirit->Strike(100)&&Spirit->Down>0&&!Spirit->Strike(1);
        Run(2.56f);
        TestFan&=Spirit->HP==100&&Spirit->Down<=0;
    }
    else if(Stage==823)
    {
        ToggleDummy();
        const FVector Before=Spirit->GetActorLocation();
        Walker->AddActorWorldOffset(FVector(171,0,0));
        Run(5.4f);
        G->Select(DreamGear::Sword,true);
        Walker->Lens->SetWorldRotation((Before-Walker->Lens->GetComponentLocation()).Rotation());
        G->Trigger(true,true);
        for(int I=0;I<33;I++)G->Update(.016f,this,false,false,82,false);
        TestFan=Before.Equals(Spirit->GetActorLocation())&&Spirit->Test==ADreamBook::ETest::Dummy&&
            Spirit->HP<100&&G->Health==100;
    }
    else if(Stage==824)
    {
        const int Was=TimeOfDay;
        Activate(8);
        Activate(1);
        TestFan=Page==ECampusPage::Album&&bMapMode;
        Activate(20);
        TestFan&=bDemo&&LastStop==0&&TimeOfDay==(Was+1)%4&&Monsters.Num()==1&&
            FVector::Dist(Walker->GetActorLocation(),Spirit->GetActorLocation())<600.;
        ClearMonsters();
        TestFan&=Monsters.IsEmpty()&&!IsValid(Spirit)&&!Cursed(0);
        Visit(3);
        Walker->Place(FVector(-2310,-21140,99.08),FRotator::ZeroRotator);
        Walker->Lens->SetWorldRotation(FRotator::ZeroRotator);
        G->Practice();
        TestFan&=G->TargetUp();
    }
    else if(Stage==825)
    {
        G->CastRune(DreamGear::Cloak);
        const FVector Before=Spirit->GetActorLocation();
        Walker->AddActorWorldOffset(FVector(-580,0,0));
        Run(5.52f);
        TestFan=G->IsInvisible()&&Spirit->Age==0&&G->Health==100&&
            FVector::Dist2D(Before,Spirit->GetActorLocation())<1.;
        G->Remaining[DreamGear::Cloak]=.005f;
        G->Update(.016f,this,false,false,82,false);
        Run(2.f);
        TestFan&=FVector::Dist2D(Spirit->GetActorLocation(),Walker->GetActorLocation())<360.;
    }
    else if(Stage==826)
    {
        const FVector Before=Walker->GetActorLocation();
        const int Ammo=--G->Ammo[DreamGear::Kite];
        G->Health=67;
        G->Stock[DreamGear::Ward]=2;
        G->Energy=1;
        PreviewBooks();
        if(!Books)return;
        TestFan=true;
        for(int I=0;I<ADreamBook::Count;I++)
        {
            Books->Choose(I,true);
            Run(5.48f);
            TestFan&=Cursed(I)&&G->Health<100;
            Run(Books->Status+.2f);
            TestFan&=Books->Status==0&&G->Energy==G->MaxEnergy&&!G->bEnergySealed;
        }
        Books->CycleTest();
        TestFan&=Books->Test==ADreamBook::ETest::Dummy;
        Books->CycleTest();
        TestFan&=Books->Test==ADreamBook::ETest::Range;
        G->Stock[DreamGear::Ward]=0;
        LeavePreview();
        TestFan&=Walker->GetActorLocation().Equals(Before,1.)&&Monsters.Num()==1&&
            G->Ammo[DreamGear::Kite]==Ammo&&G->Selected==DreamGear::Kite&&G->Health==67&&
            G->Energy==1&&G->Stock[DreamGear::Ward]==2;
    }
    else if(Stage==827)
    {
        const int Stop=DemoStop,Light=DemoLight;
        TestShots=DemoAmmo[DreamGear::Kite];
        --G->Ammo[DreamGear::Kite];
        ClearMonsters();
        ChooseSubject(8);
        G->Energy=2;
        if(!AddMonster()||!AddMonster())return;
        Run(5.66f);
        TestFan=Monsters[0]->Cursed(8)&&Monsters[1]->Cursed(8)&&G->bEnergySealed&&G->Energy==0;
        ToggleDummy();
        TestFan&=!G->bEnergySealed&&G->Energy==2;
        Spirit=Monsters[0].Get();
        Activate(8);
        Activate(2);
        Activate(15);
        TestFan&=LastStop==Stop&&TimeOfDay==Light&&!IsValid(Spirit);
    }
}
bool ACampusGuide::BookCheck(int Stage) const
{
    auto* G=Walker->Gear.Get();
    if(!TestFan)return false;
    if(Stage==827)return Page==ECampusPage::Cover&&Choice==int(DreamMenu::EEntry::Demo)&&
        !bDemo&&!Books&&Monsters.IsEmpty()&&!G->Active()&&G->Ammo[DreamGear::Kite]==TestShots;
    if(Page!=ECampusPage::Walk||!bDemo||!G->Active())return false;
    if(Stage<809)return Books&&Monsters.IsEmpty();
    if(Books||Monsters.Num()!=(Stage==818?9:Stage==824?0:1))return false;
    for(const auto& Spirit:Monsters)if(!IsValid(Spirit)||!Spirit->Complete())return false;
    return true;
}
