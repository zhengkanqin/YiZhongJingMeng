#include "CampusLootSites.h"
#include "CampusPlaces.h"
#include "DreamGear.h"
#include "DreamPickup.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace CampusLootSites
{
    namespace
    {
        using namespace DreamGear;
        constexpr int32 FoodSlots[]={Noodles,Chips,Coke,CokeZero,Pepsi,PepsiZero};
        constexpr int32 Desktop[]={Ward,Swift,Vault,Veil,Cloak,NightSight,EnergyCharm,Torch,Chips,Coke,Pepsi};
        constexpr int32 Platform[]={Kite,Rook,Pulse,Mist,Torch,Ward,Veil,NightSight,EnergyCharm};
        constexpr int32 Dormitory[]={Torch,Broom,Kite,Rook,Mist,Swift,Veil,Cloak,Noodles,Chips,CokeZero,PepsiZero};
        constexpr int32 Court[]={Racket,Sword,Swift,Vault,Pulse,Mist,Coke,CokeZero,Pepsi,PepsiZero};
        constexpr int32 Outside[]={Kite,Rook,Reed,Dusk,Pulse,Mist,Broom,Racket,Sword,Torch,NightSight,Cloak};

        struct FLayout
        {
            UWorld* World;
            FRandomStream Random;
            TArray<FSite>& Sites;
            FCollisionQueryParams Query;
            int32 Copies[DreamGear::Count]={};

            FLayout(UWorld* Map,int32 Seed,TArray<FSite>& Out)
                :World(Map),Random(Seed),Sites(Out),Query(SCENE_QUERY_STAT(CampusLootSurface),false)
            {
                if(auto* PC=World->GetFirstPlayerController())Query.AddIgnoredActor(PC->GetPawn());
            }

            int Side(){return Random.RandRange(0,1)?1:-1;}
            float Jitter(float Radius){return Random.FRandRange(-Radius,Radius);}

            // Favour under-represented items within each location's selection.
            // Only successful placements count towards the next draw.
            int32 Pick(TConstArrayView<int32> Options)
            {
                int32 Choice=Options[0];
                float Best=MAX_flt;
                for(const int32 Slot:Options)
                {
                    const float Score=Copies[Slot]+Random.FRand()*1.85f;
                    if(Score<Best){Best=Score;Choice=Slot;}
                }
                return Choice;
            }

            bool Put(FVector Hint,float Yaw,int32 Slot,bool OnFloor=false)
            {
                if(!CampusPlaces::OnLand(Hint))return false;
                for(const auto& Existing:Sites)
                    if(FMath::Abs(Existing.Surface.Z-Hint.Z)<210.&&
                        FVector::DistSquared2D(Existing.Surface,Hint)<280.*280.)return false;

                // Campus meshes use their triangles for simple collision. Trace
                // only this storey, rejecting a shelf, book or tray above the
                // requested surface. Most table decorations also have collision.
                FHitResult Hit;
                const double Tolerance=OnFloor?8.:.42;
                if(!World->LineTraceSingleByChannel(Hit,Hint+FVector(0,0,OnFloor?148.:48.),
                    Hint-FVector(0,0,Tolerance+1.),ECC_Pawn,Query)||Hit.bStartPenetrating||
                    Hit.ImpactNormal.Z<.995||FMath::Abs(Hit.ImpactPoint.Z-Hint.Z)>Tolerance)return false;
                const FVector Base=Hit.ImpactPoint;
                const auto Pose=FRotator(0,Yaw,0).Quaternion();
                const FVector Half=ADreamPickup::Footprint(Slot)*.5;
                const auto Bounds=FCollisionShape::MakeBox(Half+FVector(.5,.5,.5));
                if(World->OverlapBlockingTestByChannel(Base+FVector(0,0,Half.Z+.9),Pose,ECC_Pawn,Bounds,Query))
                    return false;

                // Small tabletop items use the measured clear patches below.
                // Check all four ends on paving, steps and longer equipment.
                if(OnFloor||Half.X>17.)
                    for(int X:{-1,1})for(int Y:{-1,1})
                    {
                        const FVector Corner=Base+Pose.RotateVector(FVector(X*Half.X,Y*Half.Y,0));
                        FHitResult Support;
                        if(!World->LineTraceSingleByChannel(Support,Corner+FVector(0,0,3),
                            Corner-FVector(0,0,3),ECC_Pawn,Query)||Support.ImpactNormal.Z<.995||
                            FMath::Abs(Support.ImpactPoint.Z-Base.Z)>.38)return false;
                    }
                Sites.Add(FSite{Base,FRotator3f::NormalizeAxis(Yaw),Slot});
                ++Copies[Slot];
                return true;
            }

            void Gate()
            {
                const FVector Start=CampusPlaces::Stops[0].Origin();
                // First site is within standing reach. The second falls inside
                // the discovery cone at the gate's initial upward camera angle.
                const int32 Snack=Pick(FoodSlots);
                const double Across=Side()*(12+Random.FRand()*22);
                for(double X:{150.,135.,165.})
                    if(Put(Start+FVector(X,Across,2.4),90+Jitter(15),Snack,true))break;
                const int Sign=Side();
                for(int Y:{Sign,-Sign})
                    if(Put(Start+FVector(530+Jitter(6),Y*(84+Jitter(8)),2.4),90+Jitter(12),
                        Pick(DreamGear::Runes),true))break;
            }

            void Teaching()
            {
                for(int I=0;I<CampusRooms::Count;++I)
                {
                    const auto& R=CampusRooms::Rooms[I];
                    const float Yaw=R.Heading+90.f;
                    if(R.Lab)
                    {
                        // The left wing of each lab bench has a rack at the back
                        // and a clear working surface in front of it.
                        for(double Y:{2.718,8.637})
                            Put(R.Local(3.871*Side()-.83,Y-R.Depth*.5-.19,.903),
                                Yaw+Jitter(7),Pick(Platform));
                        continue;
                    }
                    if(I>=3&&R.Number!=401&&Random.FRand()>.38f)continue;
                    const double Width=R.Width/9.92,Height=R.Building==3?4.1/3.78:1.;
                    const int Template=R.Building==3?R.Number%3:R.Building;
                    const double Depth=R.Depth/(Template==2?12.2:12.16);
                    bool Placed=false;
                    if(Random.FRand()<.61f)
                    {
                        // ClassroomFurniture.py style 3 leaves one half of a
                        // 63.4 cm desk free. The notebook can be on either side.
                        const int Row=Random.RandRange(0,4);
                        int Seat=Side();
                        const int Bank=ClearDeskBank(Row,Seat);
                        constexpr double Banks[]={-3.38,-1.35,1.35,3.38};
                        const int32 Slot=Pick(Desktop);
                        for(int Flip:{-1,1})
                        {
                            const double Across=(Banks[Bank]+.32275*Seat+Flip*.18)*Width;
                            const double Forward=(3.03+1.389*Row)*R.Depth/12.16-.056*Depth;
                            if(Put(R.Local(Across,Forward-R.Depth*.5,.776*Height),Yaw+Jitter(4),Slot))
                            {
                                Placed=true;break;
                            }
                        }
                    }
                    if(!Placed)
                    {
                        // Clear centre between the teacher's book and microphone.
                        Put(R.Local((-.942+Jitter(.039f))*Width,R.Depth*.5-1.543*Depth,1.14*Height),
                            Yaw+Jitter(7),Pick(Platform));
                    }
                }
                for(int I=0;I<CampusRooms::ReadingCount;++I)
                {
                    if(I!=3&&Random.FRand()>.49f)continue;
                    const auto& R=CampusRooms::Readings[I];
                    const double East=R.East+(Side()>0?.61:-2.59);
                    Put(FVector(R.North-.223*R.Depth/6.08,East,R.Floor+.823)*100.,90+Jitter(4),Pick(Desktop));
                }
            }

            // Select a desk with (bank + 2*row + side) % 5 == 3.
            static int ClearDeskBank(int Row,int& Seat)
            {
                int Bank=(13-2*Row-Seat)%5;
                if(Bank==4){Seat=-Seat;Bank=(13-2*Row-Seat)%5;}
                return Bank;
            }

            void Dining()
            {
                // Tissue holders sit in the middle downstairs. Upstairs trays
                // occupy both ends of each table, leaving the middle free.
                for(double East:{-181.63,-175.91,-163.09,-157.37})
                    for(int Start:{0,3})
                    {
                        const int Row=Start+Random.RandRange(0,2);
                        Put(FVector(249.8+2.92*Row,East+.68*Side(),.87)*100.,
                            90+Jitter(28),Pick(FoodSlots));
                    }
                for(int Sign:{-1,1})for(int J=0;J<4;J++)
                {
                    const double East=-169.5+Sign*(2.648+5.185*J);
                    Put(FVector(246.253+3.323*Random.RandRange(0,8),East+Jitter(.26f),5.261)*100.,
                        90+Jitter(27),Pick(FoodSlots));
                }
            }

            void Library()
            {
                // The public halls use the same table, with a raised reading
                // light and two journals diagonally opposed. Use the opposite
                // corners. Tables in the ground-floor lobby are turned 90°.
                auto Desk=[&](FVector Centre,float Yaw)
                {
                    const int Sign=Side();
                    const FVector Spot=Centre*100.+FRotator(0,Yaw,0).RotateVector(FVector(Sign*70,-Sign*35,83.6));
                    Put(Spot,Yaw+Jitter(12),Pick(Desktop));
                };
                for(int I:{0,2,4})
                    Desk(FVector(-40.61+Random.RandRange(0,2)*3.132,90.22+I*3.36,.125),90);
                for(int S:{-1,1})
                    Desk(FVector(Side()>0?183.16:193.222,S*7.632,CampusRooms::MainFloor),S>0?180.f:0.f);
                Desk(FVector(198.133,-5.428+2.647*Side(),CampusPlaces::MainLevel(3)*.01+.02),90);
                Desk(FVector(189.27+2.819*Random.RandRange(0,3),5.428+2.704*Side(),CampusPlaces::MainLevel(4)*.01+.021),90);
            }

            void Residence()
            {
                for(double East:{-236.,-278.,-322.})for(double North:{190.4,260.8})
                    for(int Level=0;Level<5;Level++)
                    {
                        if(Level>0&&Random.FRand()>.48f)continue;
                        const bool Sample=East==-278.&&North==190.4&&Level==0;
                        const int Sign=Sample?1:Side();
                        const int Room=Sample?8:Random.RandRange(Sign>0?0:1,9);
                        const double Centre=North+(Room-4.5)*4.44;
                        // The bedding is decorative. Use the strip of real tile
                        // beside a bunk, away from the door and ladder.
                        Put(FVector(Centre+.76*Side(),East+Sign*(Sample?4.1:5.38+Jitter(1.32f)),
                            3.5*Level+.144)*100.,90+Jitter(7),Pick(Dormitory),true);
                    }
            }

            void Athletics()
            {
                for(double East:{-164.37,-155.88})for(int Group:{0,4})
                {
                    const double Row=73.04+Random.RandRange(Group,Group+3)*4.13;
                    Put(FVector(Row+.33*Side(),East+.71*Side(),.839)*100.,90+Jitter(7),Pick(Court));
                }
                for(int I=0;I<4;I++)
                {
                    const int Row=I==3?0:Random.RandRange(0,3);
                    const double Centre=-329.75+31.5*I;
                    Put(FVector(79.35+17.56*Row+7.19*Side(),Centre+Jitter(8.f),.063)*100.,
                        90+Jitter(18),Pick(Court),true);
                }
                for(int Sign:{-1,1})for(int I=-1;I<=1;I++)
                    Put(FVector(11+35.1*Sign,-250.4+I*33.8+Jitter(4.f),.052)*100.,
                        90+Jitter(21),Pick(Outside),true);
                Put(FVector(-24.1,-212.7,.052)*100.,90+Jitter(14),Pick(Court),true);
            }

            void Paths()
            {
                // Campus paving, front steps, sports approaches and the main
                // pedestrian routes. World metres here follow the map axes.
                const FVector PathsInMetres[]={
                    {-10.,-5.4,.033},{10.,6.4,.028},{23.7,-2.,.05},{36.6,9.,.05},
                    {47.,-19.,.051},{87.,19.,.051},{123.,-19.,.051},{147.,-11.4,.05},
                    {166.,4.6,.05},{215.,3.7,.055},{226.,-174.,.02},{243.,-170.,.06},
                    {280.,112.,.05},{182.,-80.,.04},{151.,-143.,.023},{11.,-129.,.018},
                    {-50.,-91.,.018},{-53.,106.,.018},{16.,93.,.021},{105.,-142.,.034}
                };
                for(const FVector& P:PathsInMetres)
                    Put(P*100.+FVector(Jitter(42),Jitter(64),0),Jitter(180),Pick(Outside),true);
                for(int Sign:{-1,1})for(double North:{31.,78.72,109.12,141.})
                {
                    const double East=Sign*(North==31.?75.:North==141.?29.:44.);
                    Put(FVector(North,East+Jitter(1.f),.04)*100.,90+Jitter(15),Pick(Outside),true);
                }
                // A room may have failed its contact checks. Use the open
                // north-south paths to fill rare slots, never an unchecked point.
                for(int I=0;I<42;I++)
                {
                    int32 Rare=Kite;
                    for(int32 Slot=Kite+1;Slot<DreamGear::Count;Slot++)
                        if(Copies[Slot]<Copies[Rare])Rare=Slot;
                    if(Copies[Rare]>=4)break;
                    Put(FVector(2300+560*(I/2)+Jitter(88),(I%2?1:-1)*(2922+Jitter(112)),2.),
                        Jitter(180),Rare,true);
                }
            }
        };
    }

    void Generate(UWorld* World,int32 Seed,TArray<FSite>& Out)
    {
        Out.Reset();
        if(!World)return;
        Out.Reserve(168);
        FLayout Layout(World,Seed,Out);
        Layout.Gate();
        Layout.Teaching();
        Layout.Library();
        Layout.Dining();
        Layout.Residence();
        Layout.Athletics();
        Layout.Paths();
    }
}
