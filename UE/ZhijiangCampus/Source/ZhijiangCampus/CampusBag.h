#pragma once

namespace CampusBag
{
    enum EAction : int
    {
        Cell=700, QuickKey=750, CloseBag=754, PageKey=760,
        Confirm=770, Secondary, Discard, Scenario=780, SubjectKey=800
    };
    constexpr int ScenarioRows=6;
}
