#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "DreamStorm.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class ACampusWalker;

UCLASS()
class UDreamStorm : public UObject
{
    GENERATED_BODY()
public:
    void Enter(ACampusWalker* Actor);
    void Exit();
    void Frame(float Dt,float TargetTime=-1.f);
    void Sound(float* Buffer,int Num,float Step);
    float Seconds=0,FlashAmount=0,Blind=1,Letter=0;
    bool bVisible=false;
    static constexpr float Appear=7.26f,Disappear=9.96f,After=12.63f;
    bool Valid() const;
    FVector StartPoint() const;
    FVector WindowPoint() const;
private:
    UPROPERTY(Transient) TObjectPtr<ACampusWalker> Pawn;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Watcher;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Bolt;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Mist;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Horizon;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Figure;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Lenses;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Eyes;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Glare;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Windows;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Wet;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Outside;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Inside;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Lamp;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> DeskFill;
    float Rain=0,Low=0,High=0,Distant=0,AudioAt=0,Drop=1,DropAmp=0,DropHz=2140;
    FRandomStream Noise{902};
};
