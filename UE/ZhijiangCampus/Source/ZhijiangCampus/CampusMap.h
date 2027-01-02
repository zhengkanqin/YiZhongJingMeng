#pragma once
#include "CampusPlaces.h"

namespace CampusMap
{
    // Same metre bounds as FieldArt.cjs, shared by the chart and compass crop.
    constexpr double West=-365.,North=340.,Width=550.,Height=420.;
    inline FVector2D UV(const FVector& P)
    {
        return FVector2D((P.Y*.01-West)/Width,(North-P.X*.01)/Height);
    }
    struct FArea
    {
        const TCHAR* Name;
        double East,Northing;
        int Stops[11];
        int Count;
        constexpr FArea(const TCHAR* Title,double X,double Y,std::initializer_list<int> Ids)
            :Name(Title),East(X),Northing(Y),Stops{},Count(0)
        {
            for(int Id:Ids)Stops[Count++]=Id;
        }
        FVector Center() const {return FVector(Northing*100.,East*100.,0);}
    };
    inline constexpr FArea Areas[]={
        {TEXT("校门广场"),0,-22,{0}},
        {TEXT("校训石"),0,31,{1,18}},
        {TEXT("文英楼"),-81,102,{6,2,22,23}},
        {TEXT("文慧楼"),78,102,{7,8}},
        {TEXT("文萃楼"),-81,244,{9,10,24}},
        {TEXT("文华楼"),0,191,{11,19,20,21,25,30,31,32,33,34,35}},
        {TEXT("升旗台"),0,146,{12}},
        {TEXT("智慧湖"),82,249,{5}},
        {TEXT("学生公寓"),-278,226,{15,16,4}},
        {TEXT("食堂"),-169,262,{14,26}},
        {TEXT("田径场"),-250,11,{3}},
        {TEXT("篮球场"),-275,104,{13}},
        {TEXT("室内综合馆"),-102,-24,{29}},
        {TEXT("综合楼"),107,-24,{17,27,28}},
    };
    inline constexpr int NumAreas=UE_ARRAY_COUNT(Areas),AreaAction=160;
    static_assert([]{
        uint64 Seen=0;
        for(const auto& Area:Areas)for(int I=0;I<Area.Count;I++)
        {
            uint64 Bit=1ull<<Area.Stops[I];
            if(Seen&Bit)return false;
            Seen|=Bit;
        }
        return Seen==((1ull<<CampusPlaces::Count)-1);
    }(),"Each photo destination must be present once on the map.");
    inline int AreaFor(int Stop,int* Row=nullptr)
    {
        for(int I=0;I<NumAreas;I++)
            for(int J=0;J<Areas[I].Count;J++)
                if(Areas[I].Stops[J]==Stop){if(Row)*Row=J;return I;}
        return 0;
    }
    inline int Here(const FVector& P)
    {
        int Nearest=CampusPlaces::Nearest(P,1950.);
        if(Nearest!=INDEX_NONE)return Nearest;
        double D=DBL_MAX;
        for(const auto& Area:Areas)
        {
            double Next=FVector::DistSquared2D(P,Area.Center());
            if(Next<D){D=Next;Nearest=Area.Stops[0];}
        }
        return Nearest;
    }
}
