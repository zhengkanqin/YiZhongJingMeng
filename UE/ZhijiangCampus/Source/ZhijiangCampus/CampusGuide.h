#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "GameFramework/PlayerController.h"
#include "CampusFront.h"
#include "DreamExam.h"
#include "CampusGuide.generated.h"

class ACampusWalker;
class APointLight;
class ACampusHud;
class UMaterialInstanceDynamic;
class USoundWaveProcedural;
class UAudioComponent;
class UStaticMeshComponent;
class UTextureRenderTarget2D;
class UProceduralMeshComponent;
class UCampusDoors;

enum class ECampusPage : uint8 { Cover, Walk, Album, Guide, Film, Storm, Exam };
enum class EStudyPhase : uint8 { Away, Sitting, Closed, Opening, Writing };

UCLASS()
class ZHIJIANGCAMPUS_API ACampusGuide : public APlayerController
{
    GENERATED_BODY()
    friend class ACampusHud;
public:
    ACampusGuide();
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void Visit(int Index);

private:
    UPROPERTY(Transient) TObjectPtr<ACampusWalker> Walker;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Lamps;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Screens;
    UPROPERTY(Transient) TArray<TObjectPtr<AActor>> Fans;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> MessageBoards;
    TArray<uint8> Running;
    TArray<float> Spin;
    TArray<TArray<int32>> RoomRotors;
    UPROPERTY(Transient) TArray<TObjectPtr<APointLight>> ClassLights;
    UPROPERTY(Transient) TArray<TObjectPtr<APointLight>> DormLights;
    UPROPERTY(Transient) TArray<TObjectPtr<APointLight>> HallLights;
    UPROPERTY(Transient) TObjectPtr<UCampusDoors> Doors;
    bool CheckInteriorDoors();
    bool CheckStairways();
    FVector LastLitAt=FVector(0,0,100000);
    void RefreshClassLights();
    float Airflow=0.f;
    bool bBoard=true;
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> Cards;
    bool bShowMine=true;
    void QueuePhoto(const struct FImageView& Source);
    void ClearPhotoHandles();
    TFuture<uint8> PhotoJob;
    FDelegateHandle PhotoHandle,HDRPhotoHandle;
    bool bPhotoReadback=false;
    void LoadCards();
    void SetAlbumPage(int PageIndex,int Selected=0);
    FString CardPath(int Index) const;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Glass;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Arch;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Street;
    int RoomNumber() const;
    bool AtBoard() const;
    void UseNearby();
    bool AtDesk() const;
    void BeginExam();
    void EndExam();
    void ExamInput();
    void ChooseAnswer(int Option);
    void ExamAction(int Action);
    bool SubmitExam();
    void StartPaper();
    int ExamNeighbour(int Step) const;
    bool EditableQuestion(int Index) const;
    void FanTick(float Dt);
    // Shell state and mode registry remain independent from the campus save and map.
    DreamMenu::EDialog Dialog=DreamMenu::EDialog::None;
    int HomeChoice=0, ConfirmChoice=0, SavedGuideChoice=0;
    bool bAlbumFromSettings=false, bMapMode=false, bPointer=false, bHasMouse=false;
    float LastMouseX=0,LastMouseY=0,FocusAge=0,DialogAge=0;
    void OpenEntry(int Index);
    void OpenDialog(DreamMenu::EDialog Next);
    void Dismiss();
    void Focus(int Index);
    void Adjust(int Index,int Direction);
    void MenuTone(int Type);
    float TickAge=2.f;
    int TickKind=0;
    FString ValueLabel(int Row) const;
    void SetMenuRendering(bool bMenu);
    bool bHideWorld=false, bOriginalRenderFlag=false;
    TWeakObjectPtr<class UGameViewportClient> MenuViewport;
    float InitialCap=0;
    bool bShowFps=false, bControlBudget=false, bPreviousDynamic=false, bReference=false;
    float FrameAverage=0;
    double FrameStart=0;
    int FrameCount=0, RateChoice=0;
    void UpdateBudget();
    void SetupPerformance();
    void RestoreBudget();
    void CollectFrameTime();
    uint64 CallsSum=0, TriSum=0;
    double HudUsec=0.,FanUsec=0., AudioUsec=0.;
    int HudFrames=0;
    void FrontTest(int Stage);
    bool FrontCheck(int Stage) const;
    TArray<double> GPUTime;
    ECampusPage Page = ECampusPage::Cover;
    ECampusPage Previous = ECampusPage::Cover;
    int PageNumber = 0, Choice = 0, LastStop = 0, TimeOfDay = 0, Quality = 1;
    uint64 StampMask = 0;
    bool bFree = false, bQuiet = false, bLights = true, bSound = true;
    bool bIsTest = false, bStarted = false;
    float PageTime = 0, HintTime = 0, NoticeTime = 0, TravelFade = 0, PhotoFlash = 0;
    float Zoom = 82, LookSpeed = .105f;
    FVector LastGround, TakeOff;
    FRotator TakeOffLook;
    FString Notice, PendingFile;
    int PendingStamp = INDEX_NONE;
    double PendingStart = 0;
    int TourStep = -1, TourFrames = 0, StageWait = 0;
    FString TourPath, Report;
    TArray<int32> TourSequence;
    TArray<double> FrameTimes;
    double PrevReal = 0;
    FVector QAStart;
    TArray<FVector> WalkPath;
    int Waypoint=0;
    double TimeOnLeg=0;
    bool PathStalled=false;
    void BeginWalkTest(int Stage);
    void StepWalkTest();

    UPROPERTY(Transient) TObjectPtr<class UDreamStorm> Storm;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ExamSheet;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ExamPen;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ExamHand;
    UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> ExamPrint;
    UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> CoverPrint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> ExamPageInk;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> ExamCover;
    EStudyPhase Study=EStudyPhase::Away;
    float OpeningTime=0;
    bool bCoverPrinted=false,bHoverCover=false;
    void OpenPaper();
    void FoldCover(float Fraction);
    void PositionSeated(float Dt);
    void ShadeExam();
    FVector SeatTarget=FVector::ZeroVector;
    bool NearestDesk(FVector& EyePosition) const;
    FVector ExamNib=FVector::ZeroVector;
    int HoverOption=INDEX_NONE,PageTurn=0;
    float SheetTurn=0.f,ExamEntry=0.f;
    float SavedFirstFov=75.f;
    bool bPaperPrinted=false;
    void ClearDesk();
    TArray<struct FExamQuestion> ExamQuestions;
    int ExamIndex=0, ExamScore=0, ExamCorrect=0;
    int InitialScore=0;
    uint32 RetryQuestions=0;
    int ExamSelected[DreamExam::Count]={-1,-1,-1,-1,-1,-1,-1,-1};
    bool bExamDone=false;
    int ExamFocus=0;
    float ExamWarning=0;
    FRotator ExamLook=FRotator::ZeroRotator;
    float ExamFlash=0.f, ExamSavedFov=82.f;
    FVector ExamSavedCameraOffset=FVector(0,0,70);
    FRandomStream ExamRandom{1208};
    void BeginStorm();
    void EndStorm();
    void StormFrame(float Dt);
    void ExamFrame(float Dt);
    void StartVisit();
    void SetPage(ECampusPage NewPage);
    void MenuInput();
    void Activate(int Action);
    void ToggleGearList(bool Open);
    bool GearInput(float Dt);
    void Explore(float Dt);
    void Snap();
    void UpdatePhoto();
    void Message(const FString& Text, float Seconds=2.6f);
    void TimeLight(int Index);
    void SwitchLamps();
    void ChangeQuality(int Index);
    void FlipView();
    void LoadBook();
    void SaveBook();
    FString Folder() const;
    FString TimeLabel() const;
    int StampCount() const;
    void TourTick();
    void BeginFilm();
    void FrameFilm(float Dt);
    void CutTo(int Number);
    void LeaveFilm(bool bVisit);
    int Clip=-1,ReturnLight=0;
    float CutAge=0.f,CutAlpha=0.f;
    FString ClipLabel;
    void TourStage(int Stage);
    void PaperStage(int Stage);
    void PaperTick(int Stage);
    bool PaperAudit(int Stage) const;
    TArray<FString> PreviousStems;
    static constexpr int LastControlStage=741;
    void ControlStage(int Stage);
    void ControlTick(int Stage,int Frames);
    bool ControlAudit(int Stage) const;
    int TestShots=0,TestThrows=0;
    bool TestFan=false;
    float TestEyeHeight=0,TestLowest=0,TestJolt=0,TestLastEye=0;
    void RigStage(int Stage);
    void RigTick(int Stage,int Frames);
    bool RigAudit(int Stage) const;
    void Audit(int Stage);
    void InitAudio();
    void RenderPcm(float Dt,int16* Pcm,int Need);
#if WITH_EDITOR
    void ReelTick();
    TArray<uint8> ReelPcm;
#endif
    void AudioTick(float Dt);
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> Ambience;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Voice;
    FRandomStream AudioRandom{1865};
    float AudioDistance=0, WindSlow=0, WindFine=0, FootNoise=0, FootAge=5, BirdWait=3, BirdAge=9;
    float FootEcho[4361]={};
    int FootEchoIndex=0;
    float BirdPitch=2500, BirdPhase=0, WaterLow=0, AudioLevel=0, StepLevel=0;
    bool bLeftFoot=false;
};


