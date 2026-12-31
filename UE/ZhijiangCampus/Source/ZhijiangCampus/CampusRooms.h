#pragma once
#include "CoreMinimal.h"

namespace CampusRooms
{
struct FTeachingRoom
{
    int Building;
    int Number;
    double East,North,Floor,Width,Depth;
    int Heading;
    bool Lab;
    FVector Origin() const { return FVector(North*100,East*100,Floor*100); }
    FVector Local(double Right,double Forward,double Up=0.) const
    {
        return Origin()+(Heading==90?FVector(-Right,Forward,Up):FVector(Forward,Right,Up))*100.;
    }
    bool Contains(FVector P) const
    {
        const FVector D=P-Origin();
        return D.Z>=0 && D.Z<(Building==3?395.:368.) &&
            FMath::Abs(Heading==90?D.Y:D.X)<Depth*50-3 &&
            FMath::Abs(Heading==90?D.X:D.Y)<Width*50+2;
    }
};
struct FReadingRoom { double East,North,Floor,Depth; };
struct FPublicDoor { double East,North,Opening,Cos,Sin; };
#include "CampusLayout.inl"
inline constexpr int Count=UE_ARRAY_COUNT(Rooms);
inline constexpr int ReadingCount=UE_ARRAY_COUNT(Readings);
inline int Find(FVector P)
{
    for(int I=0;I<Count;++I) if(Rooms[I].Contains(P)) return I;
    return INDEX_NONE;
}
inline bool InLibrary(FVector P)
{
    for(const auto& R:Readings)
        if(P.Z>=R.Floor*100. && P.Z<R.Floor*100.+367. &&
           FMath::Abs(P.Y-R.East*100.)<497. && FMath::Abs(P.X-R.North*100.)<R.Depth*50.-4) return true;
    return false;
}
inline FString Label(int I)
{
    const auto& R=Rooms[I];
    const TCHAR* Names[]={TEXT("文英楼"),TEXT("文慧楼"),TEXT("文萃楼"),TEXT("文华楼")};
    if(R.Lab)return TEXT("化学实验室");
    return FString::Printf(TEXT("%s  %d"),Names[R.Building],R.Number);
}
}

