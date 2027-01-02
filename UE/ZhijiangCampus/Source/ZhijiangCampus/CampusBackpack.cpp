#include "CampusGuide.h"
#include "CampusWalker.h"
#include "CampusHud.h"
#include "CampusBag.h"
#include "DreamGear.h"
#include "DreamBook.h"

int ACampusHud::BagActionAt(float X,float Y) const
{
    const FVector2D Here(X/S,Y/S);
    for(const auto& Zone:BagActions)
        if(Here.X>=Zone.Bounds.Min.X&&Here.X<Zone.Bounds.Max.X&&Here.Y>=Zone.Bounds.Min.Y&&Here.Y<Zone.Bounds.Max.Y)return Zone.Id;
    return INDEX_NONE;
}

void ACampusGuide::SceneAction(int Row)
{
    if(!bDemo||Books)return;
    auto* G=Walker->Gear.Get();
    G->SceneRow=Row;
    switch(Row)
    {
        case 0:
            if(AddMonster())
            {
                ToggleGearList(false);
                Message(FString::Printf(TEXT("已添加%s书灵    场上 %d 只"),ADreamBook::SubjectInfo(SceneSubject).Name,Monsters.Num()),1.45f);
            }
            else G->FeedbackText(TEXT("周围空间不足，请移到空旷处再试"));
            return;
        case 1:ChooseSubject(SceneSubject+1);break;
        case 2:ToggleDummy();break;
        case 3:ToggleFreeze();break;
        case 4:ClearMonsters();G->FeedbackText(TEXT("场上的书灵已清空"));break;
        case 5:PreviewBooks();return;
    }
    MenuTone(0);
}

void ACampusGuide::CancelBagDrag()
{
    BagDragFrom=INDEX_NONE;
    bBagDragging=false;
}

void ACampusGuide::BackpackInput()
{
    using namespace DreamGear;
    using namespace CampusBag;
    auto* G=Walker->Gear.Get();
    auto Press=[this](FKey K){return WasInputKeyJustPressed(K);};
    const bool Left=Press(EKeys::LeftMouseButton),Right=Press(EKeys::RightMouseButton);
    const bool Released=WasInputKeyJustReleased(EKeys::LeftMouseButton);
    const int Step=int(Press(EKeys::E))-int(Press(EKeys::Q));
    auto* Hud=Cast<ACampusHud>(GetHUD());
    int Over=INDEX_NONE;
    FVector2D Pointer(-100,-100);
    if(Hud)
    {
        float X,Y;
        if(bIsTest)
        {
            Pointer=FVector2D(Hud->Mx,Hud->My);
            Over=Hud->BagActionAt(Hud->Mx*Hud->S,Hud->My*Hud->S);
        }
        else if(GetMousePosition(X,Y))
        {
            Pointer=FVector2D(X/Hud->S,Y/Hud->S);
            Over=Hud->BagActionAt(X,Y);
        }
    }
    int& Cursor=G->WheelIndex;
    const int Capacity=G->BagTab==Pack?BagCells:int(DreamGear::Count);
    const bool OnCell=Over>=Cell&&Over<Cell+Capacity;
    auto Bind=[this,G](int Key,int Slot)
    {
        G->AssignQuick(Key,Slot);
        G->bBagDirty=true;
        MenuTone(1);
    };
    // Commit only on release. A click that turns into a drag must never equip
    // anything, including when the pointer comes back to the starting cell.
    if(BagDragFrom!=INDEX_NONE&&(Press(EKeys::Escape)||Right||Step))
    {
        CancelBagDrag();
        if(!Step)return;
    }
    if(G->BagTab==Pack&&Left&&OnCell)
    {
        Cursor=Over-Cell;
        if(!G->CellItem(Cursor))return;
        BagDragFrom=Cursor;
        BagPressedAt=Pointer;
        bBagDragging=false;
    }
    bool Take=false;
    if(BagDragFrom!=INDEX_NONE)
    {
        bBagDragging|=FVector2D::DistSquared(Pointer,BagPressedAt)>64.||(OnCell&&Over-Cell!=BagDragFrom);
        if(!Released)
        {
            if(!IsInputKeyDown(EKeys::LeftMouseButton))CancelBagDrag();
            return;
        }
        const int From=BagDragFrom;
        const bool Drag=bBagDragging;
        CancelBagDrag();
        Cursor=From;
        const int Held=G->CellItem(From);
        if(!Held)return;
        if(Drag)
        {
            if(OnCell&&G->MoveCell(From,Over-Cell))
            {
                Cursor=Over-Cell;
                MenuTone(1);
            }
            else if(Over>=QuickKey&&Over<QuickKey+3)Bind(Over-QuickKey,Held);
            return;
        }
        if(Over!=Cell+From)return;
        Take=true;
    }
    const int Action=Left||Right?Over:INDEX_NONE;
    if(Press(EKeys::Escape)||Action==CloseBag||(Right&&!OnCell))
    {
        ToggleGearList(false);return;
    }
    const int Pages=bDemo&&!Books?3:2;
    if(Step||(Action>=PageKey&&Action<PageKey+Pages))
    {
        if(G->BagTab==Pack)PackCursor=Cursor;
        if(G->BagTab==Creative)CatalogCursor=Cursor;
        G->BagTab=Step?DreamMenu::Wrap(G->BagTab+Step,Pages):Action-PageKey;
        Cursor=G->BagTab==Creative?CatalogCursor:PackCursor;
        if(Hud)Hud->HoverCell=INDEX_NONE;
        G->FeedbackLeft=0;
        bPointer=false;MenuTone(0);return;
    }
    const bool Accept=Take||Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Action==Confirm;
    const int Vertical=int(Press(EKeys::Down)||Press(EKeys::S))-int(Press(EKeys::Up)||Press(EKeys::W));
    const int Horizontal=int(Press(EKeys::Right)||Press(EKeys::D))-int(Press(EKeys::Left)||Press(EKeys::A));
    if(G->BagTab==Scenes)
    {
        if(!bDemo||Books){G->BagTab=Pack;return;}
        if(Action>=SubjectKey&&Action<SubjectKey+ADreamBook::Count)
        {
            ChooseSubject(Action-SubjectKey);G->SceneRow=0;MenuTone(0);return;
        }
        if(Action>=Scenario&&Action<Scenario+ScenarioRows){SceneAction(Action-Scenario);return;}
        if(Horizontal)ChooseSubject(SceneSubject+Horizontal);
        if(Vertical)G->SceneRow=DreamMenu::Wrap(G->SceneRow+Vertical,ScenarioRows);
        if(Horizontal||Vertical){bPointer=false;MenuTone(0);}
        if(Accept)SceneAction(G->SceneRow);
        return;
    }
    if(OnCell&&(Left||Right))Cursor=Over-Cell;
    if((Vertical||Horizontal)&&!Take)
    {
        const int Shift=Vertical?Vertical*BagColumns:Horizontal;
        Cursor=DreamMenu::Wrap(Cursor+Shift,Capacity);
        if(G->BagTab==Creative&&Cursor==0)Cursor=DreamMenu::Wrap(Cursor+Shift,Capacity);
        bPointer=false;MenuTone(0);
    }
    if(G->BagTab==Creative)
    {
        const bool Add=Accept||Action==Secondary||(OnCell&&(Left||Right));
        if(!Add||Cursor<=Empty||Cursor>=DreamGear::Count)return;
        const bool Fill=Right||Action==Secondary||IsInputKeyDown(EKeys::LeftShift)||IsInputKeyDown(EKeys::RightShift);
        const bool Added=G->AdjustStock(Cursor,Fill?StackLimit(Cursor):1);
        G->FeedbackLeft=0;
        MenuTone(Added?1:2);return;
    }
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three};
    for(int I=0;I<UE_ARRAY_COUNT(Keys);I++)
    {
        if(!Press(Keys[I])&&Action!=QuickKey+I)continue;
        if(bPointer&&Press(Keys[I])&&OnCell)Cursor=Over-Cell;
        Bind(I,G->CellItem(Cursor));
        return;
    }
    if(bPointer&&Press(EKeys::Delete)&&OnCell)Cursor=Over-Cell;
    const int Slot=G->CellItem(Cursor);
    if(!Slot)return;
    if(Action==Discard||Press(EKeys::Delete))
    {
        if(G->AdjustStock(Slot,-1))
        {
            if(!G->Stock[Slot])for(int& Bound:G->Quick)if(Bound==Slot)Bound=Empty;
            MenuTone(2);
        }
        return;
    }
    if(!Accept&&!(Right&&OnCell)&&Action!=Secondary)return;
    const bool UseNow=(Right||Action==Secondary)&&(Food(Slot)||Rune(Slot));
    if(G->IsPhasing()&&UseNow&&Slot!=Veil){G->FeedbackText(TEXT("请先解除穿墙符"));return;}
    ToggleGearList(false);
    if(UseNow)
    {
        G->Select(Slot,true);
        G->Trigger(Rune(Slot),false,Food(Slot),false);
    }
    else G->Equip(Slot);
    HintTime=NoticeTime=0;
}

bool ACampusGuide::GearInput(float Dt)
{
    using namespace DreamGear;
    auto* G=Walker->Gear.Get();
    if(!G||!G->Active()||bFree)return false;
    auto Press=[this](FKey K){return WasInputKeyJustPressed(K);};
    if(Press(KeyFor(EKeys::Tab))||(G->bWheel&&Press(EKeys::Tab)))
    {
        ToggleGearList(!G->bWheel);return true;
    }
    if(G->bWheel)
    {
        BackpackInput();
        if(G->bWheel)
        {
            G->Update(Dt,this,true,bSound,Zoom);
            G->MoveCamera(Dt,FVector2D::ZeroVector,0,false,false);
        }
        return true;
    }
    const FKey Hotkeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    const int Wheel=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
    int Slot=Wheel?G->ScrollSlot(Wheel):INDEX_NONE;
    if(Press(KeyFor(EKeys::X)))Slot=Empty;
    for(int I=0;I<UE_ARRAY_COUNT(Hotkeys);I++)
        if(Press(KeyFor(Hotkeys[I])))Slot=I<3?G->Quick[I]:I+1;
    if(Slot>=0)
    {
        if(!G->HasItem(Slot))G->FeedbackText(FString(Item(Slot).Name)+TEXT("不足"));
        else{G->Equip(Slot);HintTime=NoticeTime=0;}
    }
    if(Press(KeyFor(EKeys::L)))
    {
        if(G->HasItem(Torch))G->ToggleTorch();
        else G->FeedbackText(TEXT("背包中没有手电筒"));
    }
    if((!Books||Books->Test==ADreamBook::ETest::Range)&&Press(KeyFor(EKeys::N)))
    {
        const bool WasUp=G->TargetUp();
        G->Practice();
        if(!WasUp&&!G->TargetUp())Message(TEXT("这里没有足够的空间"),1.1f);
    }
    return false;
}
