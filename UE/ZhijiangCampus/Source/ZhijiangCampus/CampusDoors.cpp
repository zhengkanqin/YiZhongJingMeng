#include "CampusDoors.h"
#include "CampusRooms.h"
#include "CampusWalker.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TextureResource.h"

namespace
{
    constexpr int Classroom=0,Dorm=1,Public=2,SwitchBody=3,SwitchKey=4;
    constexpr int MapWidth=512,MapHeight=1024;
    // Clear dimensions between the fixed steel jambs in school_frame().
    constexpr double SchoolWidth=114.,SchoolHead=231.,HeadGap=.6;
    FVector Across(const FVector& N){return FVector(-N.Y,N.X,0.);}
    int LeafCount(int Model){return Model==Public?2:1;}
}

void UCampusDoors::Clear()
{
    if(IsValid(Fixtures))Fixtures->Destroy();
    Fixtures=nullptr;
    Groups.Reset();Circuits.Reset();Entries.Reset();Moving.Reset();Pixels.Reset();
    CircuitMap=nullptr;
}

void UCampusDoors::Initialize(ACampusWalker* Walker,bool bLit)
{
    Clear();
    if(!Walker)return;
    Occupant=Walker;
    bMain=bLit;
    // Collision must belong to a separate world actor. Both movement and
    // weapon queries intentionally ignore the character's own components.
    Fixtures=Walker->GetWorld()->SpawnActor<AActor>();
    if(!Fixtures)return;
    auto* Anchor=NewObject<USceneComponent>(Fixtures);
    Fixtures->SetRootComponent(Anchor);
    Anchor->RegisterComponent();
    for(const TCHAR* Name:{TEXT("DoorLeaf"),TEXT("DormDoor"),TEXT("GlassDoor"),TEXT("Rocker"),TEXT("RockerKey")})
    {
        const FString Path=FString::Printf(TEXT("/Game/Campus/Props/SM_%s.SM_%s"),Name,Name);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
        if(!Mesh){UE_LOG(LogTemp,Error,TEXT("Missing fixture %s"),Name);Clear();return;}
        const bool Door=Groups.Num()<SwitchBody;
        auto* Group=NewObject<UInstancedStaticMeshComponent>(Fixtures);
        Group->SetupAttachment(Anchor);
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetStaticMesh(Mesh);
        Group->SetCollisionProfileName(Door?TEXT("BlockAllDynamic"):TEXT("NoCollision"));
        Group->SetCollisionEnabled(Door?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
        Group->SetGenerateOverlapEvents(false);
        Group->SetCanEverAffectNavigation(false);
        Group->SetCastShadow(Door);
        Group->SetCullDistances(Door?19000:3500,Door?23000:4200);
        Group->SetAffectDistanceFieldLighting(false);
        Groups.Add(Group);
    }
    using namespace CampusRooms;
    for(const auto& R:Rooms)
    {
        const bool Tower=R.Building==3;
        const FVector N=(R.Origin()-R.Local(1,0)).GetSafeNormal();
        const FVector Half=Tower?FVector(R.Width,R.Depth,0):FVector(R.Depth,R.Width,0);
        const int ID=Circuit(R.Origin(),Half*50.,R.Number/100-1,Tower?398.:369.);
        for(int Side:{-1,1})
        {
            const FVector Base=R.Local(R.Width*.5*(5.03/4.96),Side*(R.Depth*.5-1.36));
            // Hang the doors towards the end walls, except at the chemistry
            // lab's rear display cabinets. Keep switches on the latch side.
            const int LatchSide=R.Lab&&Side<0?-1:-Side;
            const double Head=Tower?SchoolHead*4.1/3.78:SchoolHead;
            const double Sill=R.Lab?4.1:3.6; // terrazzo and brass inlay above the slab
            Entrance(Base,N,SchoolWidth,Head-Sill-HeadGap,ID,Classroom,LatchSide,
                (R.Lab?10.6:17.6)*R.Width/9.92,Sill);
        }
    }
    for(const auto& R:Readings)
    {
        const FVector Center(R.North*100,R.East*100,R.Floor*100);
        const int ID=Circuit(Center,FVector(R.Depth*50,496,0),FMath::RoundToInt((R.Floor-.12)/3.78));
        Entrance(Center+FVector(136-R.Depth*50,503,0),FVector(0,-1,0),SchoolWidth,SchoolHead-1.1-HeadGap,ID,Classroom,1,10.6);
    }
    for(double East:{-236.,-278.,-322.})for(double North:{190.4,260.8})
        for(int Level=0;Level<5;++Level)for(int J=0;J<10;++J)for(int S:{-1,1})
        {
            if(S<0&&J==0)continue;
            const FVector N(0,S,0),Center(North*100.+(J-4.5)*444,East*100.,12+350.*Level);
            const int ID=Circuit(Center+N*470.,FVector(220,316,0),Level,344.);
            Entrance(Center+N*152.,N,120,225,ID,Dorm,1,11.4);
        }
    for(int Level=1;Level<=5;++Level)for(double S:{-1.,1.})
    {
        const FVector Base(18690.,S*542.8,MainFloor*100.+410.*Level);
        const int ID=Circuit(Base+FVector(677,0,0),FVector(674,536,0),Level,398.);
        Entrance(Base,FVector::ForwardVector,SchoolWidth,227.95-1.1-HeadGap,ID,Classroom,1,11.);
    }
    int Gym=INDEX_NONE,Hall=INDEX_NONE,Auditorium=INDEX_NONE;
    for(const auto& R:Portals)
    {
        const bool Lobby=FMath::Abs(R.East)<5.;
        const FVector Base(R.North*100.,R.East*100.,Lobby?MainFloor*100.:12.);
        const FVector N(R.Cos,-R.Sin,0.);
        int Room;
        if(Lobby)
            Room=Circuit(Base+N*392.,FVector(944,390,0),0,400.);
        else if(R.East<0.)
        {
            if(Gym<0)Gym=Circuit(FVector(-2570,-10180,0),FVector(1920,2700,0),0,1000.);
            Room=Gym;
        }
        else if(R.North<-8.)
        {
            if(Hall<0)Hall=Circuit(FVector(-3390,10300,0),FVector(980,2630,0),0,900.);
            Room=Hall;
        }
        else
        {
            if(Auditorium<0)Auditorium=Circuit(FVector(-773,11475,0),FVector(1750,1500,0),0,900.);
            Room=Auditorium;
        }
        Entrance(Base,N,R.Opening*100.-10.,249.,Room,Public,1,14.);
    }
    for(auto& G:Groups)G->RegisterComponent();
    for(int I=0;I<Groups[SwitchKey]->GetNumMaterials();++I)
        if(Groups[SwitchKey]->GetMaterial(I)->GetName()==TEXT("M_Lamps"))
            if(auto* M=Groups[SwitchKey]->CreateDynamicMaterialInstance(I))
                M->SetScalarParameterValue(TEXT("Glow"),.26f);
    Pixels.Init(FColor::White,MapWidth*MapHeight);
    CircuitMap=UTexture2D::CreateTransient(MapWidth,MapHeight,PF_B8G8R8A8,NAME_None,
        TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)));
    if(CircuitMap)
    {
        CircuitMap->Filter=TF_Nearest;
        CircuitMap->NeverStream=true;
        CircuitMap->SRGB=true;
        CircuitMap->UpdateResource();
    }
}

int UCampusDoors::Circuit(FVector Floor,FVector Half,int Level,double Height)
{
    return Circuits.Add({FBox(Floor-Half,Floor+Half+FVector(0,0,Height)),FMath::Clamp(Level,0,5),bMain});
}

FTransform UCampusDoors::Leaf(const FEntry& D,int I,float Phase) const
{
    const bool Steel=D.Model==Classroom;
    const int Side=Steel?D.HingeSide:(I==0?-1:1);
    const double Angle=FMath::DegreesToRadians((Steel?90.:92.)*FMath::SmoothStep(0.f,1.f,Phase));
    const FVector T=Across(D.Normal);
    const FVector Axis=D.Normal*FMath::Sin(Angle)-T*(Side*FMath::Cos(Angle));
    const double Gap=Steel?1.9:3.8;
    const double Length=Steel?D.Size-Gap-.8:(D.Size-2.*Gap)/LeafCount(D.Model)-.58;
    FVector Origin=D.Base+T*(Side*(D.Size*.5-Gap))+FVector(0,0,D.Sill);
    // Pivot on the room-side edge. This clears the rebate without a wide
    // gap down the closed leaf or a mirrored scale on the opposite hand.
    if(Steel)Origin+=(D.Normal-Across(Axis)*Side)*2.85;
    return FTransform(Axis.Rotation(),Origin,FVector(Length/90.,1.,D.Height/228.));
}

FTransform UCampusDoors::Button(const FEntry& D) const
{
    const FQuat Q=D.Normal.Rotation().Quaternion()*FRotator(Circuits[D.Circuit].bLit?-10.:10.,0,0).Quaternion();
    return FTransform(Q,D.Switch+D.Normal*2.28);
}

void UCampusDoors::Entrance(FVector Base,FVector Normal,double Span,double Height,int Room,int Model,int Side,double Lining,double Sill)
{
    FEntry& D=Entries.AddDefaulted_GetRef();
    D.Base=Base;D.Normal=Normal;D.Size=Span;D.Height=Height;D.Circuit=Room;D.Model=Model;
    D.Sill=Sill;D.HingeSide=-Side;
    D.Start=Groups[Model]->GetInstanceCount();
    for(int I=0;I<LeafCount(Model);++I)Groups[Model]->AddInstance(Leaf(D,I,1));
    const FVector Face=Base+Across(Normal)*(Side*(Span*.5+24.))+FVector(0,0,119.);
    D.Switch=Face+Normal*Lining;
    // Some bays have an extra layer of moulding. Snap to its actual surface
    // before registering the door leaves, so they cannot intercept this ray.
    FHitResult Hit;
    if(Occupant.IsValid()&&Occupant->GetWorld()->LineTraceSingleByChannel(Hit,Face+Normal*39.,Face,ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(SwitchMount),true,Occupant.Get()))&&Hit.ImpactNormal.Dot(Normal)>.85)
        D.Switch=Face+Normal*FMath::Max(Lining,(Hit.ImpactPoint-Face).Dot(Normal)+.08);
    Groups[SwitchBody]->AddInstance(FTransform(Normal.Rotation(),D.Switch));
    D.Button=Groups[SwitchKey]->AddInstance(Button(D));
}

void UCampusDoors::BindLight(UMaterialInstanceDynamic* Material)
{
    if(Material&&CircuitMap)Material->SetTextureParameterValue(TEXT("RoomCircuits"),CircuitMap);
}
bool UCampusDoors::LitAt(FVector P,bool* InRoom) const
{
    for(const auto& C:Circuits)if(C.Region.IsInsideOrOn(P))
    {
        if(InRoom)*InRoom=true;
        return C.bLit;
    }
    if(InRoom)*InRoom=false;
    return bMain;
}

void UCampusDoors::ApplyLight(int Room)
{
    if(!CircuitMap)return;
    // Each metre square has three floor channels. The lower half of the
    // texture stores levels four to six. Untouched cells follow the master.
    int X0=0,X1=MapWidth-1,Y0=0,Y1=MapHeight-1;
    if(Room==INDEX_NONE)
        Pixels.Init(FColor::White,MapWidth*MapHeight);
    else
    {
        const FCircuit& C=Circuits[Room];
        auto X=[](double Value){return FMath::Clamp(FMath::FloorToInt(Value/100.)+128,0,511);};
        auto Y=[&](double Value){return FMath::Clamp(FMath::FloorToInt(Value/100.)+352,0,511)+512*(C.Floor/3);};
        X0=X(C.Region.Min.X);X1=X(C.Region.Max.X);Y0=Y(C.Region.Min.Y);Y1=Y(C.Region.Max.Y);
        const uint8 Value=C.bLit==bMain?255:C.bLit?157:0;
        for(int V=Y0;V<=Y1;++V)for(int U=X0;U<=X1;++U)
        {
            auto& Cell=Pixels[MapWidth*V+U];
            (C.Floor%3==0?Cell.R:C.Floor%3==1?Cell.G:Cell.B)=Value;
        }
    }
    const int W=X1-X0+1,H=Y1-Y0+1;
    // Copy only the changed room for the render thread. Two rapid presses
    // must not overwrite pixels while an earlier upload is still in flight.
    auto* Region=new FUpdateTextureRegion2D(X0,Y0,0,0,W,H);
    auto* Data=new uint8[W*H*4];
    for(int Y=0;Y<H;Y++)
        FMemory::Memcpy(Data+Y*W*4,Pixels.GetData()+(Y+Y0)*MapWidth+X0,W*4);
    CircuitMap->UpdateTextureRegions(0,1,Region,W*4,4,Data,[](uint8* Bytes,const FUpdateTextureRegion2D* Rect)
        {delete[] Bytes;delete Rect;});
    if(Groups.IsValidIndex(SwitchKey))
    {
        auto* Keys=Groups[SwitchKey].Get();
        for(const auto& D:Entries)if(Room<0||D.Circuit==Room)
            Keys->UpdateInstanceTransform(D.Button,Button(D),false,false,true);
        Keys->MarkRenderStateDirty();
    }
}

void UCampusDoors::SetLights(bool bOn)
{
    bMain=bOn;
    for(auto& C:Circuits)C.bLit=bOn;
    ApplyLight(INDEX_NONE);
}

bool UCampusDoors::Obstructed(const FEntry& D,float Phase) const
{
    if(!Occupant.IsValid())return false;
    const FVector P=Occupant->GetActorLocation();
    const auto* Body=Occupant->GetCapsuleComponent();
    const double Half=Body->GetScaledCapsuleHalfHeight();
    const double Bottom=D.Base.Z+D.Sill;
    if(P.Z+Half<Bottom||P.Z-Half>Bottom+D.Height)return false;
    for(int I=0;I<LeafCount(D.Model);++I)
    {
        // Match the 90 x 6.5 cm box in CampusBuildCommandlet, including
        // its two end corners when the player is next to the lock.
        auto DistanceSquared=[&](float At)
        {
            const FTransform Pose=Leaf(D,I,At);
            const FVector Local=Pose.InverseTransformPositionNoScale(P);
            const double X=Local.X-FMath::Clamp(Local.X,0.,90.*Pose.GetScale3D().X);
            const double Y=Local.Y-FMath::Clamp(Local.Y,-3.25,3.25);
            return X*X+Y*Y;
        };
        // A player pressed against the closed door can still push it away.
        const double Next=DistanceSquared(Phase);
        if(Next<FMath::Square(Body->GetScaledCapsuleRadius()+.5)&&Next<=DistanceSquared(D.Phase))return true;
    }
    return false;
}

FCampusInteraction UCampusDoors::FindUse(ACampusWalker* Walker) const
{
    FCampusInteraction Pick;
    if(!Walker||!Fixtures)return Pick;
    const FVector Eye=Walker->Lens->GetComponentLocation(),Aim=Walker->GetControlRotation().Vector();
    double Best=DBL_MAX;
    auto Consider=[&](const FVector& P,int I,bool Light,double Radius)
    {
        const FVector V=P-Eye;
        const double Distance=V.Length(),Along=V.Dot(Aim);
        if(Distance>(Light?193.:222.)||Along<0.28*Distance)return;
        const double Miss=(V-Aim*Along).Length();
        if(Miss>Radius)return;
        const double Score=Miss+(Light?-20.:0.)+.075*Distance;
        if(Score>=Best)return;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(InteractDoor),false,Walker);
        FHitResult Hit;
        if(!Light)Query.AddIgnoredActor(Fixtures);
        if(Walker->GetWorld()->LineTraceSingleByChannel(Hit,Eye,P,ECC_Visibility,Query)&&Hit.Distance+4.<Distance)return;
        Best=Score;
        Pick={Light?FCampusInteraction::Light:FCampusInteraction::Door,P,I};
    };
    for(int I=0;I<Entries.Num();I++)
    {
        const auto& D=Entries[I];
        if(FMath::Abs(Eye.Z-D.Base.Z-123.)>146.||FVector::DistSquared2D(Eye,D.Base)>FMath::Square(390.))continue;
        if((Eye-D.Base).Dot(D.Normal)>0.)Consider(D.Switch+D.Normal*5.,I,true,31.);
        const double H=FMath::Clamp(Eye.Z-D.Base.Z,63.,181.);
        const FVector ThresholdPoint=D.Base+FVector(0,0,H);
        Consider(ThresholdPoint,I,false,73.);
        for(int J=0;J<LeafCount(D.Model);++J)
        {
            const FTransform Pose=Leaf(D,J,D.Phase);
            const FVector Handle=D.Model==Classroom?FVector(78.,0,102.):FVector(76.,0,108.);
            Consider(Pose.TransformPosition(Handle),I,false,58.);
            Consider(Pose.TransformPosition(FVector(45.,0,(H-D.Sill)*228./D.Height)),I,false,55.);
        }
    }
    if(Pick.Kind==FCampusInteraction::Door)
    {
        // Aiming through the threshold still closes an open door. Keep the
        // marker on a moving leaf whenever one of the stiles is in view.
        const auto& D=Entries[Pick.Index];
        const double H=FMath::Clamp(Eye.Z-D.Base.Z,63.,181.);
        if(Pick.Anchor.Equals(D.Base+FVector(0,0,H),.01))
        {
            double Alignment=FMath::Cos(FMath::DegreesToRadians(Walker->Lens->FieldOfView*.46));
            for(int J=0;J<LeafCount(D.Model);++J)
            {
                const FVector Stile=Leaf(D,J,D.Phase).TransformPosition(FVector(84.,0,137.));
                const double Score=(Stile-Eye).GetSafeNormal().Dot(Aim);
                if(Score>Alignment){Alignment=Score;Pick.Anchor=Stile;}
            }
        }
    }
    return Pick;
}

void UCampusDoors::Use(const FCampusInteraction& Target)
{
    if(!Entries.IsValidIndex(Target.Index))return;
    FEntry& D=Entries[Target.Index];
    bLastLight=Target.Kind==FCampusInteraction::Light;
    if(bLastLight)
    {
        auto& C=Circuits[D.Circuit];
        C.bLit=!C.bLit;
        ApplyLight(D.Circuit);
    }
    else
    {
        D.bOpen=!D.bOpen;
        Moving.AddUnique(Target.Index);
    }
}

void UCampusDoors::Update(float Dt)
{
    for(int K=Moving.Num()-1;K>=0;--K)
    {
        auto& D=Entries[Moving[K]];
        const float Goal=D.bOpen?1.f:0.f;
        const float Start=D.Phase;
        const float Target=FMath::FInterpConstantTo(Start,Goal,Dt,2.01f);
        // Check intermediate positions even on slow frames. Never swing the
        // collision shell through the player or trap them against the jamb.
        while(D.Phase!=Target)
        {
            const float Next=FMath::Clamp(Target,D.Phase-.02f,D.Phase+.02f);
            if(Obstructed(D,Next))break;
            D.Phase=Next;
        }
        if(D.Phase!=Start)
        {
            const int Count=LeafCount(D.Model);
            for(int J=0;J<Count;++J)
                Groups[D.Model]->UpdateInstanceTransform(D.Start+J,Leaf(D,J,D.Phase),false,J+1==Count,true);
        }
        if(D.Phase==Goal)Moving.RemoveAtSwap(K,1,EAllowShrinking::No);
    }
}

