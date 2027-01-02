#pragma once
#include "CoreMinimal.h"
#include "CampusRooms.h"

// The source model uses metres, with its horizontal axes in the opposite order.
struct FCampusPlace
{
    const TCHAR* Name;
    const TCHAR* Caption;
    double East, North, Heading, Tilt;
    double Base = 0.;
    FVector Origin() const { return FVector(North*100., East*100., Base); }
    FRotator Look() const { return FRotator(Tilt,Heading,0); }
};

namespace CampusPlaces
{
    inline constexpr double MainLevel(int Floor) {return CampusRooms::MainFloor*100.+410.*(Floor-1);}
    inline constexpr FCampusPlace Stops[] =
    {
        {TEXT("校门广场"),TEXT("从那扇熟悉的校门，重新走一遍。"),0,-33.8,0,8},
        {TEXT("校训石"),TEXT("从右向左，读过这四列熟悉的字。"),0,19.9,0,2},
        {TEXT("文英教室"),TEXT("最后一排，望向黑板。"),-60.35,83.12,0,-2},
        {TEXT("田径场"),TEXT("那一圈，我们曾跑了很久。"),-211.4,-28.6,-52,-1},
        {TEXT("八人寝室"),TEXT("上铺和下铺之间的悄悄话。"),-275.28,205.94,90,-7},
        {TEXT("智慧湖"),TEXT("沿水边走走，让晚风吹一会儿。"),110,280,-138,3.4},
        {TEXT("文英楼"),TEXT("穿过连廊，去找从前的座位。"),-79.2,78.72,0,9},
        {TEXT("文慧楼"),TEXT("楼前的树又长高了。"),79.2,78.72,-20,12},
        {TEXT("文慧教室"),TEXT("站到讲台旁，看看从前坐过的地方。"),58.72,92.25,-169,-6},
        {TEXT("文萃楼"),TEXT("顺着屋檐，数一遍窗户。"),-82.5,193.4,9,19},
        {TEXT("文萃教室"),TEXT("课桌还朝着同一个方向。"),-63.65,222.44,27,-5},
        {TEXT("文华楼"),TEXT("走到广场尽头，再抬起头。"),7.7,143.4,-11,21},
        {TEXT("升旗台"),TEXT("风从广场另一头吹来。"),-9.7,143.4,36.5,23},
        {TEXT("篮球场"),TEXT("球落地的声音像还在耳边。"),-235,80,-90,0},
        {TEXT("食堂"),TEXT("赶在铃声之后，去吃一碗热饭。"),-170.5,247.1,15.5,-3},
        {TEXT("学生公寓"),TEXT("一扇一扇亮起来的窗。"),-271.4,225.5,-26.5,19},
        {TEXT("公寓走廊"),TEXT("走廊那头，天还没黑。"),-278,211.3,180,-3},
        {TEXT("综合楼"),TEXT("沿着树荫走回校门。"),83.4,-63.5,36,21},
        {TEXT("唤醒石背面"),TEXT("从广场回望校门，石背写着「唤醒」。"),-1.8,39.85,169,2},
        {TEXT("主楼后阶"),TEXT("从台阶下，回望穿过主楼的那条走廊。"),5.0,214.02,-159,9,6},
        {TEXT("化学实验室"),TEXT("窗边的实验台上，还摆着木质试管架。"),21.61,190.71,72,-7,CampusRooms::MainFloor*100},
        {TEXT("文华楼长廊"),TEXT("沿着外廊，看看一间间敞开的教室。"),21.32,184.96,87,-1,CampusRooms::MainFloor*100},
        {TEXT("四楼教室"),TEXT("再到楼上坐坐，窗外已是树梢。"),-60.35,77.32,-18,-4,1146},
        {TEXT("窗边阅览角"),TEXT("挑一张靠窗的桌子，慢慢翻一本书。"),-56.956,113.61,-62,-7,12},
        {TEXT("文萃楼连廊"),TEXT("从一侧的走廊，走到院子对面。"),-84.189,260.625,97,1,390},
        {TEXT("中厅阅览室"),TEXT("光从窗外照进来。书还翻在这一页。"),4.77,183.41,15,-6,CampusRooms::MainFloor*100},
        {TEXT("二楼餐厅"),TEXT("穿过一排排长桌，远处是取餐窗口。"),-169.43,256.71,-22,-3,445},
        {TEXT("综合楼门厅"),TEXT("推门进来，沿着长桌和书架走走。"),102.81,-39.283,-53,0,13},
        {TEXT("报告厅"),TEXT("灯光亮起前，先在后排站一会儿。"),114.75,-23.88,2,4,15},
        {TEXT("室内综合馆"),TEXT("空旷的场馆里，还听得到脚步的回声。"),-106.03,-39.941,38,5,13},
        {TEXT("三楼会议室"),TEXT("沿着长桌走一走，窗在右手边。"),9.955,194.68,-84,-1,MainLevel(3)},
        {TEXT("图书室"),TEXT("走近一些，书脊上的色彩排成一整面墙。"),-5.435,188.038,11,1,MainLevel(3)},
        {TEXT("物理实验室"),TEXT("一排排小表盘，指针停在原处。"),9.788,194.864,-88,-5,MainLevel(2)},
        {TEXT("电子阅览室"),TEXT("一台台显示器，静静反着窗外的光。"),-9.76,194.805,82,-6,MainLevel(6)},
        {TEXT("主楼自习室"),TEXT("四楼的窗边还空着几个座位。"),5.782,189.814,-41,-4,MainLevel(4)},
        {TEXT("六楼天文角"),TEXT("穹顶下的小展室，用来想象一堂天文课。"),9.13,188.591,-32,1,MainLevel(6)}
    };
    inline constexpr int Count = UE_ARRAY_COUNT(Stops);
    static_assert(Count<64 && Count%6==0,"StampMask must have one bit per stop.");
    inline constexpr int PerPage = 6;
    inline constexpr int Pages = (Count+PerPage-1)/PerPage;

    inline int Nearest(FVector At, double Range)
    {
        int Result = INDEX_NONE;
        for(int I=0; I<Count; ++I)
        {
            const FVector Delta=At-Stops[I].Origin();
            if(FMath::Abs(Delta.Z-94.)>245.)continue;
            double D = Delta.Size2D();
            if(D<Range){ Range=D; Result=I; }
        }
        return Result;
    }
    inline FString Label(FVector P)
    {
        if(P.Z< -300.&&FVector::DistSquared2D(P,FVector(24870,8140,0))<810.*810.)return TEXT("湖底书房");
        const double X=P.Y*.01,Y=P.X*.01;
        if(FMath::Abs(X)<20.05&&Y>178.31&&Y<203.69&&P.Z>MainLevel(1)+43.)
        {
            const int Floor=FMath::Clamp(FMath::FloorToInt((P.Z-MainLevel(1))/410.)+1,1,6);
            if(FMath::Abs(X)>10.82)return FString::Printf(TEXT("文华楼  %d 楼 · 楼梯厅"),Floor);
            if(Floor==2&&Y<181.47)return TEXT("文华楼  二楼阳台");
            if(Floor>1&&Y>181.44&&Y<200.51)
            {
                if(Y<186.9)return FString::Printf(TEXT("文华楼  %d 楼 · 横廊"),Floor);
                const TCHAR* Rooms[][2]={{TEXT("主楼自习室"),TEXT("物理实验室")},{TEXT("图书室"),TEXT("三楼会议室")},
                    {TEXT("物理实验室"),TEXT("主楼自习室")},{TEXT("图书室"),TEXT("电子阅览室")},
                    {TEXT("电子阅览室"),TEXT("六楼天文角")}};
                return Rooms[Floor-2][X>0?1:0];
            }
        }
        if(FMath::Abs(X)>3.06&&FMath::Abs(X)<10.9&&Y>181.46&&Y<200.53&&P.Z<495.)return TEXT("中厅阅览室");
        if(X>99.82&&X<129.68&&Y>-26.587&&Y<9.57)return TEXT("报告厅");
        if(X>88.12&&X<123.65&&Y>-43.04&&Y<=-26.587)return TEXT("综合楼门厅");
        if(X> -128.25&&X< -75.35&&Y> -43.94&&Y< -7.3)return TEXT("室内综合馆");
        if(X> -94. && X< -65.2 && FMath::Abs(Y-260.65)<2.07 && P.Z>370.)return TEXT("文萃楼连廊");
        if(X> -196.3&&X< -142.7&&Y>242.74&&Y<282.26&&P.Z>460.)return TEXT("二楼餐厅");
        const int Classroom=CampusRooms::Find(P);
        if(Classroom>=0)return CampusRooms::Label(Classroom);
        if(CampusRooms::InLibrary(P))return TEXT("阅览角");
        if(Y>=202 && Y<217 && FMath::Abs(X)<22)return TEXT("主楼后阶");
        if(Y>=177 && Y<202 && FMath::Abs(X)<60.2)return TEXT("文华楼");
        if(Y>30 && Y<44 && FMath::Abs(X)<12)return TEXT("唤醒石背面");
        if(Y>138 && Y<178 && X>4 && X<17) return TEXT("文华楼");
        if(Y < -2 && FMath::Abs(X)<55) return TEXT("校门广场");
        if(X < -149 && Y<59) return TEXT("田径场");
        if(X < -149 && Y<143) return X < -219?TEXT("篮球场"):TEXT("综合球场");
        for(double A:{-236.,-278.,-322.}) for(double B:{190.4,260.8})
            if(FMath::Abs(X-A)<11.12 && FMath::Abs(Y-B)<23.2)
            {
                const double DX=X-A,DY=Y-B;
                if(FMath::Abs(DX)<1.42 || FMath::Abs(DY)>=22.2)return TEXT("公寓走廊");
                if(DX<0 && DY< -17.76)return TEXT("公寓楼梯");
                return FMath::Abs(DX)>7.76 ? TEXT("寝室阳台") : TEXT("八人寝室");
            }
        if(X < -215 && Y>=162) return TEXT("学生公寓");
        if(X < -136 && Y>228) return TEXT("食堂");
        if(X>40 && Y>200) return TEXT("湖畔");
        if(X>60 && Y<23) return TEXT("综合楼");
        if(X < -55 && Y<9) return TEXT("艺体楼");
        if(FMath::Abs(X)<32) return Y>175?TEXT("文华楼"):Y>143?TEXT("升旗台"):Y>35?TEXT("下沉广场"):Y>17?TEXT("校训石"):TEXT("校门");
        if(X < -48 && X > -113 && Y>183) return TEXT("文萃楼");
        if(Y>35 && Y<139 && FMath::Abs(X)<113) return X<0?TEXT("文英楼"):TEXT("文慧楼");
        return TEXT("校园林荫道");
    }
    inline bool OnLand(FVector P)
    {
        const double X=P.Y*.01,Y=P.X*.01;
        if(X < -355||X>184||Y < -69||Y>333) return false;
        const double U=(X-81.4)/35,V=(Y-248.7)/34;
        if(FMath::Abs(U)>1.1||FMath::Abs(V)>1.1) return true;
        const double A=FMath::Atan2(V,U);
        return FMath::Pow(FMath::Abs(U-1.24*FMath::Sin(6*A)/35),3.6)+FMath::Pow(FMath::Abs(V-1.61*FMath::Cos(5*A)/34),3.6)>1.04;
    }
}



