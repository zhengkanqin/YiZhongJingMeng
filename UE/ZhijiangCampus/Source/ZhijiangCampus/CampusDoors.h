#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CampusDoors.generated.h"

class ACampusWalker;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UTexture2D;

// The input handler and HUD use the same ordered, read-only selection.
struct FCampusInteraction
{
    enum EKind : uint8 { None, Door, Light, Desk, Fan, Board, PaperBoat, Letter, Shore, Pickup };
    EKind Kind=None;
    FVector Anchor=FVector::ZeroVector;
    int Index=INDEX_NONE;
};

// All positions and dimensions are world-space centimetres. The threshold is
// on the finished floor, the normal points from the corridor into the room.
UCLASS(Transient)
class ZHIJIANGCAMPUS_API UCampusDoors : public UObject
{
    GENERATED_BODY()
public:
    void Initialize(ACampusWalker* Walker,bool bLit);
    void Clear();
    void Update(float Dt);
    FCampusInteraction FindUse(ACampusWalker* Walker) const;
    void Use(const FCampusInteraction& Target);
    void SetLights(bool bOn);
    void BindLight(UMaterialInstanceDynamic* Material);
    bool LitAt(FVector P,bool* InRoom=nullptr) const;
    bool IsOpen(int Index) const {return Entries.IsValidIndex(Index)&&Entries[Index].bOpen;}
    FVector Threshold(int Index) const {return Entries[Index].Base;}
    FVector LightSwitch(int Index) const {return Entries[Index].Switch;}
    FVector Inward(int Index) const {return Entries[Index].Normal;}
    int DoorCount() const{return Entries.Num();}
    bool LastUseWasLight() const{return bLastLight;}
private:
    struct FEntry
    {
        FVector Base,Normal,Switch;
        double Size=0.,Height=0.,Sill=1.1;
        int Circuit=-1,Model=0,Start=-1,Button=-1,HingeSide=-1;
        float Phase=1.f;
        bool bOpen=true;
    };
    struct FCircuit
    {
        FBox Region;
        int Floor;
        bool bLit;
    };
    UPROPERTY(Transient) TObjectPtr<AActor> Fixtures;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> CircuitMap;
    UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> Groups;
    TWeakObjectPtr<ACampusWalker> Occupant;
    TArray<FEntry> Entries;
    TArray<FCircuit> Circuits;
    TArray<int32> Moving;
    TArray<FColor> Pixels;
    bool bMain=true,bLastLight=false;
    int Circuit(FVector Floor,FVector Half,int Level,double Height=365.);
    void Entrance(FVector Base,FVector Inward,double Span,double Height,int Room,int Model,int Side,double Lining,double Sill=1.1);
    FTransform Leaf(const FEntry& D,int I,float Phase) const;
    FTransform Button(const FEntry& D) const;
    void ApplyLight(int Room);
    bool Obstructed(const FEntry& D,float Phase) const;
};
