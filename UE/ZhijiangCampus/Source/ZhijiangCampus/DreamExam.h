#pragma once
#include "CoreMinimal.h"

struct FExamQuestion
{
    FString Subject,Stem,Options[4],Explanation;
    int Correct=0,Level=1,Number=0;
};

namespace DreamExam
{
    inline constexpr int Count=8;
    inline constexpr int Points(int Index){return Index==Count-1?16:12;}
    inline constexpr int OptionBase=800, IndexBase=810, Back=820, Next=821, Close=822, Retry=823, Fresh=824, Miss=825;
    inline constexpr int Open=826;
    // The key belongs to the text before shuffling. Only the last position on the paper is fixed.
    TArray<FExamQuestion> Draw(FRandomStream& Rng,const TArray<FExamQuestion>* Previous=nullptr);
    void Reorder(FExamQuestion& Question,int Index,FRandomStream& Rng);
    bool ValidateBank();
}
