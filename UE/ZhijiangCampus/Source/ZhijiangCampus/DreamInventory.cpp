#include "DreamGear.h"

using namespace DreamGear;

void UDreamGear::ResetSupplies()
{
    for(int I=1;I<DreamGear::Count;++I)Stock[I]=Rune(I)?3:1;
    LoadCells(nullptr);
    Energy=MaxEnergy;
    EatLeft=FeedbackLeft=0;
    bEnergySealed=bBagDirty=false;
    BagTab=Pack;SceneRow=0;
}

void UDreamGear::ClearPack()
{
    if(TorchOn())
    {
        TGuardValue<bool> Restore(bWheel,false);
        ToggleTorch();
    }
    FMemory::Memzero(Stock);
    FMemory::Memzero(Cells);
    FMemory::Memzero(Quick);
    bBagDirty=true;
}

int UDreamGear::CellItem(int Cell) const
{
    if(Cell<0||Cell>=BagCells)return Empty;
    const int Slot=Cells[Cell];
    return Slot>Empty&&Slot<DreamGear::Count&&Stock[Slot]>0?Slot:Empty;
}

int UDreamGear::CellFor(int Slot) const
{
    if(Slot<=Empty||Slot>=DreamGear::Count||!Stock[Slot])return INDEX_NONE;
    for(int I=0;I<BagCells;++I)if(Cells[I]==Slot)return I;
    return INDEX_NONE;
}

int UDreamGear::FreeCell() const
{
    for(int I=0;I<BagCells;++I)if(CellItem(I)==Empty)return I;
    return INDEX_NONE;
}

bool UDreamGear::MoveCell(int From,int To)
{
    const int Slot=CellItem(From);
    if(!Slot||To<0||To>=BagCells||From==To)return false;
    Cells[From]=CellItem(To);
    Cells[To]=Slot;
    bBagDirty=true;
    return true;
}

void UDreamGear::SaveSnapshot(FSupplies& Snapshot) const
{
    FMemory::Memcpy(Snapshot.Stock,Stock,sizeof(Stock));
    FMemory::Memcpy(Snapshot.Quick,Quick,sizeof(Quick));
    FMemory::Memcpy(Snapshot.Cells,Cells,sizeof(Cells));
    Snapshot.Health=Health;
    Snapshot.Energy=Energy;
}

void UDreamGear::RestoreSnapshot(const FSupplies& Snapshot)
{
    FMemory::Memcpy(Stock,Snapshot.Stock,sizeof(Stock));
    FMemory::Memcpy(Quick,Snapshot.Quick,sizeof(Quick));
    FMemory::Memcpy(Cells,Snapshot.Cells,sizeof(Cells));
    Health=Snapshot.Health;
    Energy=Snapshot.Energy;
    bEnergySealed=bBagDirty=false;
}

void UDreamGear::BeginDemoBag()
{
    if(TravelBag.IsSet())return;
    SaveSnapshot(TravelBag.Emplace());
    ResetSupplies();
    Health=100;
    BagTab=Scenes;
}

void UDreamGear::EndDemoBag()
{
    if(!TravelBag.IsSet())return;
    RestoreSnapshot(TravelBag.GetValue());
    BagTab=Pack;
    TravelBag.Reset();
}

void UDreamGear::BeginPreviewBag()
{
    if(!PreviewBag.IsSet())SaveSnapshot(PreviewBag.Emplace());
}

void UDreamGear::EndPreviewBag()
{
    if(!PreviewBag.IsSet())return;
    RestoreSnapshot(PreviewBag.GetValue());
    PreviewBag.Reset();
}

void UDreamGear::LoadCells(const FString* Layout)
{
    // Quantity is authoritative. A saved position can never create an item,
    // duplicate it, or make a stack vanish if part of the line was damaged.
    FMemory::Memzero(Cells);
    TArray<FString> Values;
    if(Layout)Layout->Mid(7).ParseIntoArray(Values,TEXT(","),false);
    for(int I=0;I<BagCells;++I)
    {
        int Slot=I; // Bag1 without positions used a fixed, ID-indexed grid.
        if(Layout&&(!Values.IsValidIndex(I)||!LexTryParseString(Slot,*Values[I])))continue;
        if(Slot>Empty&&Slot<DreamGear::Count&&Stock[Slot]&&CellFor(Slot)==INDEX_NONE)
            Cells[I]=Slot;
    }
    for(int Slot=1;Slot<DreamGear::Count;++Slot)
    {
        if(!Stock[Slot]||CellFor(Slot)!=INDEX_NONE)continue;
        const int Cell=FreeCell();
        if(Cell!=INDEX_NONE)Cells[Cell]=Slot;
    }
}

void UDreamGear::LoadSupplies(const TArray<FString>& Data)
{
    if(TravelBag.IsSet())return;
    // Old saves contain only the three quick slot IDs, followed by optional key bindings.
    for(const FString& Line:Data)
    {
        if(!Line.StartsWith(TEXT("Bag1=")))continue;
        TArray<FString> Values;
        Line.Mid(5).ParseIntoArray(Values,TEXT(","),false);
        for(int I=0;I<FMath::Min(int(DreamGear::Count),Values.Num());++I)
        {
            int Amount;
            if(!LexTryParseString(Amount,*Values[I]))continue;
            if(I==0)Energy=FMath::Clamp(Amount,0,MaxEnergy);
            else Stock[I]=FMath::Clamp(Amount,0,StackLimit(I));
        }
        break;
    }
    LoadCells(Data.FindByPredicate([](const FString& Line){return Line.StartsWith(TEXT("Cells1="));}));
    if(Data.Num()>=13)for(int I=0;I<UE_ARRAY_COUNT(Quick);I++)
    {
        int Slot;
        if(LexTryParseString(Slot,*Data[10+I]))AssignQuick(I,Slot);
    }
    bBagDirty=false;
}

void UDreamGear::WriteSupplies(FString& Data) const
{
    const auto* Saved=TravelBag.IsSet()?&TravelBag.GetValue():nullptr;
    for(int I=0;I<UE_ARRAY_COUNT(Quick);++I)
        Data+=FString::Printf(TEXT("%d\n"),Saved?Saved->Quick[I]:Quick[I]);
    Data+=FString::Printf(TEXT("Bag1=%d"),Saved?Saved->Energy:Energy);
    for(int I=1;I<DreamGear::Count;++I)Data+=FString::Printf(TEXT(",%d"),Saved?Saved->Stock[I]:Stock[I]);
    Data+=TEXT("\nCells1=");
    for(int I=0;I<BagCells;++I)
    {
        if(I)Data+=TEXT(",");
        Data+=FString::FromInt(Saved?Saved->Cells[I]:CellItem(I));
    }
    Data+=TEXT("\n");
}

void UDreamGear::FeedbackText(const FString& Text)
{
    Feedback=Text;
    FeedbackLeft=1.65f;
}

bool UDreamGear::HasItem(int Slot) const
{
    return Slot>=0&&Slot<DreamGear::Count&&(Slot==Empty||Stock[Slot]>0||(Slot==Veil&&IsPhasing()));
}

bool UDreamGear::AdjustStock(int Slot,int Delta)
{
    if(Slot<=Empty||Slot>=DreamGear::Count)return false;
    const int Amount=FMath::Clamp(Stock[Slot]+Delta,0,StackLimit(Slot));
    if(Amount==Stock[Slot])return false;
    const int Cell=CellFor(Slot);
    if(!Amount)
    {
        if(Cell!=INDEX_NONE)Cells[Cell]=Empty;
    }
    else if(Cell==INDEX_NONE)
    {
        const int Destination=FreeCell();
        if(Destination==INDEX_NONE)return false;
        // A direct inventory reset can leave an old, currently invisible ID.
        for(int& Bound:Cells)if(Bound==Slot)Bound=Empty;
        Cells[Destination]=Slot;
    }
    Stock[Slot]=Amount;
    if(!Amount&&Slot==Torch&&TorchOn())
    {
        // ToggleTorch normally ignores a UI click. Removing the torch must also turn it off.
        TGuardValue<bool> Restore(bWheel,false);
        ToggleTorch();
    }
    bBagDirty=true;
    return true;
}

int UDreamGear::ScrollSlot(int Direction) const
{
    const int Current=NextSlot==INDEX_NONE?Selected:NextSlot;
    constexpr int N=UE_ARRAY_COUNT(Quick);
    int Pos=Direction>0?-1:0;
    for(int I=0;I<N;++I)if(Current!=Empty&&Quick[I]==Current){Pos=I;break;}
    for(int I=0;I<N;++I)
    {
        Pos=(Pos+N+Direction)%N;
        if(Quick[Pos]!=Empty&&HasItem(Quick[Pos]))return Quick[Pos];
    }
    return INDEX_NONE;
}

void UDreamGear::FinishFood()
{
    if(!Food(Selected)||!AdjustStock(Selected,-1))return;
    const float Before=Health;
    // Only the demo and its trials have a respawn path. Drinking during a
    // campus visit cannot take the final point or heal an already lower value.
    const float Minimum=TravelBag.IsSet()?0.f:FMath::Min(Health,1.f);
    const int Change=FoodHealthChange(Selected);
    Health=FMath::Clamp(Health+Change,Minimum,100.f);
    const int Actual=FMath::RoundToInt(Health-Before);
    if(Actual)
        FeedbackText(FString::Printf(TEXT("%s   生命 %+d"),Item(Selected).Name,Actual));
    else
        FeedbackText(Change>0?TEXT("生命已满"):TEXT("已保留最后一点生命"));
}
