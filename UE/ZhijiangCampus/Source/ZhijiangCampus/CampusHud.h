#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CampusHud.generated.h"

class ACampusGuide;
enum class EInkFont : uint8 { Body, Kai, Brush, Numeral };

UCLASS()
class ZHIJIANGCAMPUS_API ACampusHud : public AHUD
{
    GENERATED_BODY()
    friend class ACampusGuide;
public:
    virtual void DrawHUD() override;
    int Hovered = INDEX_NONE;
private:
    ACampusGuide* Panel = nullptr;
    UPROPERTY(Transient) TObjectPtr<UFont> BodyFont;
    UPROPERTY(Transient) TObjectPtr<UFont> BrushFont;
    UPROPERTY(Transient) TObjectPtr<UFont> KaiFont;
    UPROPERTY(Transient) TObjectPtr<UFont> Numerals;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Atlas;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Gate;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Title;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Ink;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Chart;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> FieldInk;
    float S=1, W=0, H=0, Mx=0, My=0, Time=0;
    bool bReady=false,bBlocked=false;
    void LoadArt();
    void TestPointer();
    void Box(float X,float Y,float Width,float Height,FLinearColor Color);
    void Line(float X,float Y,float A,float B,FLinearColor Color,float Size=1.f);
    void Glyph(const FString& Value,float X,float Y,float Size,FLinearColor Color,bool Center=false,EInkFont Face=EInkFont::Body,bool Shadow=false);
    void Script(const FString& Value,float X,float Y,float Size,FLinearColor Color,bool Center=false);
    void Tile(float X,float Y,float Width,float Height,float U,float V,float UW,float VH,FLinearColor Color,float Angle=0);
    void Sweep(float X,float Y,float Width,float Height,FLinearColor Color,int Style=0,float Angle=0);
    void Glow(float X,float Y,float Size,FLinearColor Color);
    void Diamond(float X,float Y,float Size,FLinearColor Color,float Weight=1);
    void Ginkgo(float X,float Y,float Size,float Angle,FLinearColor Color);
    void Rule(float X,float Y,float Width,float Opacity=.56f);
    void Lock(float X,float Y,FLinearColor Color);
    void Seal(float X,float Y,const FString& Label,float Width=28);
    void Field(float X,float Y,float Width,float Height,float U,float V,float UW,float VH,FLinearColor Color,float Angle=0);
    void Mark(float X,float Y,float Width);
    void Backdrop(bool Dim);
    void Cover();
    void Book();
    void Guide();
    void BindingPanel();
    void GearPanel();
    void Scope(float Aim);
    void GearList();
    void BagGrid();
    void DemoOverlay();
    void SceneList();
    int BagActionAt(float X,float Y) const;
    struct FBagAction {int Id;FBox2D Bounds;};
    TArray<FBagAction> BagActions;
    int HoverCell=INDEX_NONE;
    float CellEntered=0;
    void GearIcon(int Slot,float X,float Y,float Scale,FLinearColor Color);
    void Walk();
    void InteractKey(float X,float Y);
    void MiniMap();
    void LargeMap();
    void PlayerArrow(float X,float Y,float Scale);
    void Film();
    void StormOverlay();
    void BookOverlay();
    void ExamOverlay();
    void PrintExam();
    void PrintCover(const FVector2D& Pointer);
    uint32 PrintHash=0;
    int LastPrintHover=INDEX_NONE;
    struct FPaperZone { int Id; FBox2D Bounds; };
    TArray<FPaperZone> PaperZones;
    void Modal();
    void Meter();
    bool Active(int Id,float X,float Y,float Width,float Height,int Select=INDEX_NONE);
    void Action(int Id,const FString& Caption,float X,float Y,float Width,bool Lit=false,int Select=INDEX_NONE);
    void Chevron(float X,float Y,bool Right,FLinearColor Color);
};

