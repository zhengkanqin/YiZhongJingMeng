#pragma once
#include "CoreMinimal.h"

// The front end owns navigation only. A mode gets its own entry point in
// ACampusGuide::OpenEntry when its game rules and map become available.
namespace DreamMenu
{
    enum class EEntry : uint8 { Tour, Survival, Demolition, Horror, Settings, Demo };
    enum class ERoute : uint8 { Tour, Reserved, Options, Storm, Demo };
    struct FEntry { EEntry Id; const TCHAR* Label; ERoute Route; };
    inline constexpr FEntry Entries[] = {
        {EEntry::Tour,       TEXT("游览模式"), ERoute::Tour},
        {EEntry::Survival,   TEXT("逃杀模式"), ERoute::Reserved},
        {EEntry::Demolition, TEXT("爆破模式"), ERoute::Reserved},
        {EEntry::Horror,     TEXT("恐怖模式"), ERoute::Storm},
        {EEntry::Settings,   TEXT("设置"),     ERoute::Options},
        {EEntry::Demo,       TEXT("测试 DEMO"), ERoute::Demo},
    };
    inline constexpr int Count=UE_ARRAY_COUNT(Entries);
    static_assert(Count==6);
    enum class EDialog : uint8 { None, ComingSoon, Quit };
    // 20..55 are album pages in the original UI.
    inline constexpr int Home=100, Cancel=110, Confirm=111, AdjustLeft=120, AdjustRight=140;
    inline constexpr int MaxFps[]={60,75,90,120,144,0};
    struct FSetting { int Action; const TCHAR* Label; };
    inline constexpr FSetting Rows[]={
        {7,TEXT("画质预设")},{17,TEXT("帧率上限")},{18,TEXT("显示帧率")},{9,TEXT("环境音效")},
        {11,TEXT("鼠标灵敏度")},{8,TEXT("游览时段")},{13,TEXT("室内总灯")},{19,TEXT("按键绑定")},
    };
    inline constexpr int RowCount=UE_ARRAY_COUNT(Rows);
    struct FLink { int Action; const TCHAR* Label; };
    inline constexpr FLink Links[]={
        {1,TEXT("地点相册")},{10,TEXT("照片目录")},{12,TEXT("回到校门")},{15,TEXT("回到首页")},{3,TEXT("退出游戏")}
    };
    // The footer on the home settings screen has no paused tour to resume.
    inline constexpr FLink LinkAt(int Index,bool Paused)
    {
        if(!Paused&&Index==2)return {12,TEXT("从校门出发")};
        if(!Paused&&Index==3)return {16,TEXT("跟随镜头")};
        return Links[Index];
    }
    inline constexpr int LinkCount=UE_ARRAY_COUNT(Links);
    inline constexpr int Total=RowCount+LinkCount;
    inline constexpr int Wrap(int Index,int Num){return (Index%Num+Num)%Num;}
}

namespace CampusKeys
{
    struct FBinding { FKey Default; const TCHAR* Label; };
    inline constexpr const TCHAR* Groups[]={TEXT("移动与视角"),TEXT("交互与游览"),TEXT("装备与快捷栏")};
    inline constexpr int GroupCount=UE_ARRAY_COUNT(Groups);
    inline constexpr int GroupAction=810,RowAction=820,Restore=850,Back=851;
    TConstArrayView<FBinding> Bindings(int Group);
}
