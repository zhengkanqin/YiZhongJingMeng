#include "CampusGuide.h"
#include "DreamGear.h"
#include "DreamStorm.h"
#include "DreamExam.h"
#include "CampusHud.h"
#include "CampusWalker.h"
#include "CampusPlaces.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/PointLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "UnrealClient.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Engine/Texture2D.h"
#include "Scalability.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

ACampusGuide::ACampusGuide()
{
    bAutoManageActiveCameraTarget = true;
}
void ACampusGuide::EndPlay(const EEndPlayReason::Type Reason)
{
    if(ExamSheet){ExamSheet->DestroyComponent();ExamSheet=nullptr;}
    if(IsValid(Walker)&&Storm){Storm->Exit();Storm=nullptr;}
    if(IsValid(Walker)&&Walker->Gear)Walker->Gear->Suspend(true);
    ClearPhotoHandles();
    if(PhotoJob.IsValid()){PhotoJob.Wait();UpdatePhoto();}
    RestoreBudget();
    if(Voice) Voice->Stop();
    Super::EndPlay(Reason);
}
FString ACampusGuide::Folder() const
{
    FString Root;
    if(!FParse::Value(FCommandLine::Get(),TEXT("CampusHome="),Root))
    {
#if WITH_EDITOR
        Root=FPaths::ProjectSavedDir()/TEXT("AfterSchool");
#else
        Root=FPaths::ProjectDir()/TEXT("../Memories");
#endif
    }
    if(bIsTest) Root=TourPath/TEXT("TestMemories");
    Root=FPaths::ConvertRelativePathToFull(Root);
    FPaths::CollapseRelativeDirectories(Root);
    return Root;
}
void ACampusGuide::LoadBook()
{
    TArray<FString> Data;
    if(FFileHelper::LoadFileToStringArray(Data,*(Folder()/TEXT("Album.txt"))) && Data.Num()>=7 && Data[0]==TEXT("ZJ-1"))
    {
        StampMask=uint64(FCString::Atoi64(*Data[1]))&((1ull<<CampusPlaces::Count)-1);
        LastStop=FMath::Clamp(FCString::Atoi(*Data[2]),0,CampusPlaces::Count-1);
        TimeOfDay=FMath::Clamp(FCString::Atoi(*Data[3]),0,2);
        Quality=FMath::Clamp(FCString::Atoi(*Data[4]),0,2);
        bSound=FCString::Atoi(*Data[5])!=0;
        LookSpeed=FMath::Clamp(FCString::Atof(*Data[6]),.045f,.205f);
        // ZJ-1 saves from the original campus have only the first seven lines.
        if(Data.Num()>=8)RateChoice=FMath::Clamp(FCString::Atoi(*Data[7]),0,int(UE_ARRAY_COUNT(DreamMenu::MaxFps))-1);
        if(Data.Num()>=9)bShowFps=FCString::Atoi(*Data[8])!=0;
        if(Data.Num()>=10)bLights=FCString::Atoi(*Data[9])!=0;
    }
}
void ACampusGuide::SaveBook()
{
    if(!Walker) return;
    const FString Dir=Folder();
    IFileManager::Get().MakeDirectory(*Dir,true);
    const FString Record=FString::Printf(TEXT("ZJ-1\n%llu\n%d\n%d\n%d\n%d\n%.4f\n%d\n%d\n%d\n"),static_cast<unsigned long long>(StampMask),LastStop,TimeOfDay,Quality,int32(bSound),LookSpeed,RateChoice,int32(bShowFps),int32(bLights));
    if(!FFileHelper::SaveStringToFile(Record,*(Dir/TEXT("Album.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        Message(TEXT("无法保存相册进度，请检查目录权限"));
}
int ACampusGuide::StampCount() const { return FPlatformMath::CountBits64(StampMask); }
FString ACampusGuide::TimeLabel() const
{
    return TimeOfDay==0 ? TEXT("斜阳") : TimeOfDay==1 ? TEXT("薄暮") : TEXT("晴昼");
}
void ACampusGuide::Message(const FString& Text,float Seconds)
{
    Notice=Text; NoticeTime=Seconds;
}
void ACampusGuide::TimeLight(int Index)
{
    TimeOfDay=Index;
    // Light direction is where rays travel, expressed in the imported scene's axes.
    const bool Dusk=Index==1, Day=Index==2;
    for(auto& M:Glass) if(M)M->SetScalarParameterValue(TEXT("Evening"),Dusk?.139f:0.f);
    for(auto& M:MessageBoards)if(M)
    {
        M->SetScalarParameterValue(TEXT("Glow"),bBoard?(Dusk?.43f:1.67f):0.f);
        M->SetScalarParameterValue(TEXT("Power"),bBoard?.15f:.001f);
    }
    for(auto& M:Arch) if(M)M->SetScalarParameterValue(TEXT("Evening"),Dusk?.41f:.047f);
    for(auto& M:Street) if(M)M->SetScalarParameterValue(TEXT("Evening"),Dusk?4.2f:.035f);
    for(TActorIterator<APointLight> It(GetWorld());It;++It)
        if(It->ActorHasTag(TEXT("DuskLight")))
        {
            auto* Bulb=It->GetLightComponent();
            Bulb->SetVisibility(Dusk);
            const FVector L=It->GetActorLocation();
            if(L.X<0)
            {
                Bulb->SetIntensity(L.Z>900?14.f:25.f);
                It->SetActorLocation(FVector(L.Z>900 ? -358. : -136.,L.Y,L.Z>900 ? 1115. : 578.));
            }
            if(L.X>17000) Bulb->SetIntensity(58.f);
            if(L.X>2300 && L.X<3000)Bulb->SetIntensity(13.f);
        }
    for(TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
    {
        It->SetActorRotation(Dusk ? FRotator(-5.8,-136,0) : Day ? FRotator(-54,-46,0) : FRotator(-27.3,54,0));
        ULightComponent* Sun=It->GetLightComponent();
        Sun->SetIntensity(Dusk ? 4.8f : Day ? 17.f : 12.f);
        Sun->SetLightColor(Dusk ? FLinearColor(1,.51f,.255f) : Day ? FLinearColor(1,.969f,.898f) : FLinearColor(1,.818f,.59f));
    }
    for(TActorIterator<ASkyLight> It(GetWorld()); It; ++It)
    {
        auto* Sky=It->GetLightComponent();
        Sky->SetIntensity(Dusk ? 2.08f : Day ? 1.28f : 1.46f);
        Sky->SetLightColor(Dusk ? FLinearColor(.55f,.66f,1.f) : FLinearColor::White);
    }
    for(TActorIterator<AExponentialHeightFog> It(GetWorld());It;++It)
    {
        auto* Fog=It->GetComponent();
        Fog->SetFogInscatteringColor(Dusk ? FLinearColor(.092f,.107f,.19f) : FLinearColor(.47f,.625f,.79f));
        Fog->SetFogDensity(Dusk ? .012f : Day ? .009f : .011f);
    }
    for(TActorIterator<APostProcessVolume> It(GetWorld());It;++It)
    {
        auto& Post=It->Settings;
        Post.AutoExposureBias=Dusk ? .12f : Day ? .22f : .36f;
        Post.AutoExposureMinBrightness=Dusk ? -2.1f : -1.25f;
        Post.AutoExposureMaxBrightness=Day ? 4.1f : 3.35f;
    }
}
int ACampusGuide::RoomNumber() const
{
    if(!Walker)return INDEX_NONE;
    int Room=CampusRooms::Find(Walker->GetActorLocation());
    return Room!=INDEX_NONE && !CampusRooms::Rooms[Room].Lab ? Room : INDEX_NONE;
}
bool ACampusGuide::AtBoard() const
{
    if(!Walker)return false;
    const FVector P=Walker->GetActorLocation();
    return P.X>13200 && P.X<17874 && FMath::Abs(P.Y)<2310 && P.Z<360;
}
void ACampusGuide::UseNearby()
{
    const int Room=RoomNumber();
    if(Room!=INDEX_NONE)
    {
        Running[Room]=!Running[Room];
        Message(Running[Room]?TEXT("教室吊扇已开启"):TEXT("教室吊扇正在停转"));
    }
    else if(AtBoard())
    {
        bBoard=!bBoard;
        for(auto& M:MessageBoards)if(M)
        {
            M->SetScalarParameterValue(TEXT("Glow"),bBoard?(TimeOfDay==1?.43f:1.67f):0.f);
            M->SetScalarParameterValue(TEXT("Power"),bBoard?.15f:.001f);
        }
        Message(bBoard?TEXT("文华楼  ·  欢迎回到校园"):TEXT("文华楼  ·  电子屏已关闭"));
    }
}
bool ACampusGuide::AtDesk() const
{
    if(!Walker || bFree || (Walker->Gear && Walker->Gear->IsPhasing()))return false;
    const FVector P=Walker->GetActorLocation();
    const int Room=CampusRooms::Find(P);
    if(Room==INDEX_NONE||Walker->GetCharacterMovement()->IsFalling())return false;
    const auto& R=CampusRooms::Rooms[Room];
    const FVector D=P-R.Origin();
    if(D.Z<50. || D.Z>124.)return false;
    // Mirror the desk tops in classroom.py and CampusRevision.py in the room's local space.
    const double Across=R.Heading==90?-D.X:D.Y;
    const double Forward=(R.Heading==90?D.Y:D.X)+R.Depth*50.;
    auto Reachable=[&](double X,double Y,double HalfWidth,double HalfDepth)
    {
        double DX=FMath::Max(0.,FMath::Abs(Across-X)-HalfWidth);
        double DY=FMath::Max(0.,FMath::Abs(Forward-Y)-HalfDepth);
        return DX*DX+DY*DY<=95.*95.;
    };
    if(R.Lab)
    {
        for(double Y:{271.8,469.1,666.4,863.7})
            for(double X:{-387.1,0.,387.1})if(Reachable(X,Y,132.,43.2))return true;
        return false;
    }
    for(int J=0;J<5;J++)
        for(double X:{-338.,-135.,135.,338.})
            if(Reachable(X*R.Width/9.92,(303.+138.9*J)*R.Depth/12.16,64.55*R.Width/9.92,23.))return true;
    return false;
}

void ACampusGuide::BeginExam()
{
    if(Page!=ECampusPage::Walk || !AtDesk())return;
    ExamRandom.Initialize(1208+FMath::RoundToInt(GetWorld()->GetTimeSeconds()*100.f));
    StartPaper();
    ExamLook=GetControlRotation();
    ExamSavedFov=Zoom;
    ExamSavedCameraOffset=Walker->Lens->GetRelativeLocation();
    Walker->Halt();
    // Keep the capsule on the floor. The examination owns input while the player sits.
    SetPage(ECampusPage::Exam);
    Walker->Lens->SetRelativeLocation(FVector(0,0,37+Walker->BaseAdjustment()));
    Walker->Lens->SetFieldOfView(67.f);
    Walker->Lens->SetFirstPersonFieldOfView(73.f);
    SetControlRotation(FRotator(-23,ExamLook.Yaw,0));
    ExamSheet=DreamGear::Prop(Walker,Walker->Lens,TEXT("Sheet"),true);
    if(ExamSheet)
    {
        ExamSheet->SetRelativeLocation(FVector(47,0,-20.5));
        ExamSheet->SetRelativeRotation(FRotator(-3,0,0));
        ExamSheet->SetWorldScale3D(FVector(1.12));
    }
    MenuTone(1);
}

void ACampusGuide::StartPaper()
{
    ExamQuestions=DreamExam::Draw(ExamRandom,&ExamQuestions);
    ExamIndex=ExamScore=ExamCorrect=ExamFocus=InitialScore=0;
    bExamDone=false;
    ExamFlash=ExamWarning=0;
    RetryQuestions=0;
    for(int& V:ExamSelected)V=INDEX_NONE;
}
bool ACampusGuide::EditableQuestion(int Index) const
{
    return ExamQuestions.IsValidIndex(Index)&&(!RetryQuestions||bExamDone||(RetryQuestions&(1u<<Index)));
}
int ACampusGuide::ExamNeighbour(int Step) const
{
    if(!Step)return ExamIndex;
    if(bExamDone)return DreamMenu::Wrap(ExamIndex+Step,DreamExam::Count);
    for(int I=ExamIndex+Step;ExamQuestions.IsValidIndex(I);I+=Step)
        if(EditableQuestion(I))return I;
    return INDEX_NONE;
}
void ACampusGuide::EndExam()
{
    if(Page!=ECampusPage::Exam)return;
    if(ExamSheet){ExamSheet->DestroyComponent();ExamSheet=nullptr;}
    if(Walker)
    {
        Walker->Lens->SetRelativeLocation(ExamSavedCameraOffset);
        Walker->Lens->SetFieldOfView(ExamSavedFov);
        SetControlRotation(ExamLook);
    }
    bExamDone=false;
    ExamIndex=ExamScore=ExamCorrect=ExamFocus=0;
    ExamWarning=ExamFlash=0;
    ExamQuestions.Reset();
    RetryQuestions=0;
    InitialScore=0;
    SetPage(ECampusPage::Walk);
    HintTime=0;
    Message(TEXT("试卷已收好"),1.3f);
    MenuTone(2);
}
void ACampusGuide::ChooseAnswer(int Option)
{
    if(bExamDone||!EditableQuestion(ExamIndex)||Option<0||Option>3)return;
    ExamSelected[ExamIndex]=Option;
    ExamFocus=Option;
    ExamWarning=0;
    ExamFlash=.25f;
    MenuTone(0);
}
bool ACampusGuide::SubmitExam()
{
    if(bExamDone||ExamQuestions.Num()!=DreamExam::Count)return false;
    for(int I=0;I<ExamQuestions.Num();I++)
    {
        if(ExamSelected[I]!=INDEX_NONE)continue;
        ExamIndex=I;ExamFocus=0;
        ExamWarning=1.65f;
        MenuTone(2);
        return false;
    }
    ExamScore=ExamCorrect=0;
    int FirstMiss=INDEX_NONE;
    for(int I=0;I<ExamQuestions.Num();I++)
    {
        if(ExamSelected[I]==ExamQuestions[I].Correct){++ExamCorrect;ExamScore+=DreamExam::Points(I);}
        else if(FirstMiss==INDEX_NONE)FirstMiss=I;
    }
    if(!RetryQuestions)InitialScore=ExamScore;
    bExamDone=true;
    ExamIndex=FirstMiss!=INDEX_NONE?FirstMiss:0;
    ExamFlash=.47f;
    ExamWarning=0;
    MenuTone(1);
    return true;
}
void ACampusGuide::ExamAction(int Action)
{
    using namespace DreamExam;
    if(Page!=ECampusPage::Exam)return;
    if(Action==Close){EndExam();return;}
    if(Action>=OptionBase&&Action<OptionBase+4){ChooseAnswer(Action-OptionBase);return;}
    if(bExamDone&&Action==Fresh)
    {
        StartPaper();
        MenuTone(1);
        return;
    }
    if(bExamDone&&Action==Retry&&ExamCorrect<Count)
    {
        RetryQuestions=0;
        ExamIndex=INDEX_NONE;
        for(int I=0;I<Count;++I)
        {
            if(ExamQuestions[I].Correct==ExamSelected[I])continue;
            RetryQuestions|=1u<<I;
            if(ExamIndex==INDEX_NONE)ExamIndex=I;
            Reorder(ExamQuestions[I],I,ExamRandom);
            ExamSelected[I]=INDEX_NONE;
        }
        ExamWarning=ExamFlash=0;
        bExamDone=false;
        ExamFocus=0;
        MenuTone(1);
        return;
    }
    int Index=ExamIndex;
    if(Action>=IndexBase&&Action<IndexBase+Count)Index=Action-IndexBase;
    else if(Action==Back)Index=ExamNeighbour(-1);
    else if(Action==Next)
    {
        Index=ExamNeighbour(1);
        if(!bExamDone)
        {
            if(Index==INDEX_NONE){SubmitExam();return;}
            if(ExamSelected[ExamIndex]==INDEX_NONE){ExamWarning=1.65f;MenuTone(2);return;}
        }
    }
    else if(Action==Miss&&bExamDone)
    {
        for(int I=1;I<=Count;++I)
        {
            const int J=(ExamIndex+I)%Count;
            if(ExamQuestions[J].Correct!=ExamSelected[J]){Index=J;break;}
        }
    }
    if(Index==ExamIndex||!EditableQuestion(Index))return;
    ExamWarning=ExamFlash=0;
    ExamIndex=Index;
    ExamFocus=FMath::Max(0,ExamSelected[ExamIndex]);
    MenuTone(0);
}
void ACampusGuide::ExamInput()
{
    using namespace DreamExam;
    auto Press=[this](FKey Key){return WasInputKeyJustPressed(Key);};
    if(Press(EKeys::Escape)||Press(EKeys::RightMouseButton)||Press(EKeys::Gamepad_FaceButton_Right)){EndExam();return;}
    if(Press(EKeys::LeftMouseButton))
    {
        if(auto* Hud=Cast<ACampusHud>(GetHUD()))ExamAction(Hud->Hovered);
        return;
    }
    const bool Accept=Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom);
    if(Press(EKeys::Q)||Press(EKeys::Left)||Press(EKeys::Gamepad_DPad_Left)){ExamAction(Back);return;}
    if(Press(EKeys::Right)||Press(EKeys::Gamepad_DPad_Right)){ExamAction(Next);return;}
    if(bExamDone)
    {
        if(Press(EKeys::R)||Press(EKeys::Gamepad_FaceButton_Left))ExamAction(Retry);
        else if(Press(EKeys::N)||Press(EKeys::Gamepad_FaceButton_Top))ExamAction(Fresh);
        else if(Press(EKeys::Tab)||Press(EKeys::Gamepad_RightShoulder))ExamAction(Miss);
        else if(Accept)EndExam();
        return;
    }
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::A,EKeys::B,EKeys::C,EKeys::D};
    for(int I=0;I<UE_ARRAY_COUNT(Keys);I++)
        if(Press(Keys[I])){ChooseAnswer(I%4);return;}
    if(Press(EKeys::Up)||Press(EKeys::Gamepad_DPad_Up)){ChooseAnswer(DreamMenu::Wrap(ExamFocus-1,4));return;}
    if(Press(EKeys::Down)||Press(EKeys::Gamepad_DPad_Down)){ChooseAnswer(ExamSelected[ExamIndex]==INDEX_NONE?0:DreamMenu::Wrap(ExamFocus+1,4));return;}
    if(Accept)ExamAction(Next);
}
void ACampusGuide::RefreshClassLights()
{
    using namespace CampusRooms;
    const FVector P=Walker->GetActorLocation();
    if(!bLights || P.Equals(LastLitAt,55.)) return;
    LastLitAt=P;
    for(int I=0;I<DormLights.Num();++I)
    {
        auto* L=DormLights[I].Get();
        if(!IsValid(L))continue;
        const auto Loc=L->GetActorLocation();
        const double X=Loc.Y/100.,Y=Loc.X/100.;
        const double A=X>-257.?-236.:X>-300.?-278.:-322.;
        const double B=Y>225.5?260.8:190.4;
        const int Side=P.Y/100.>=A?1:-1;
        const int Level=FMath::Clamp(FMath::FloorToInt((P.Z-12.)/350.),0,4);
        int Bay=FMath::Clamp(FMath::FloorToInt((P.X/100.-B+22.2)/4.44),0,9);
        if(Side<0&&Bay==0)Bay=1;
        const FVector To((B+(Bay-4.5)*4.44)*100.,(A+Side*5.1)*100.,299.+350.*Level);
        const bool Visible=FVector::DistSquared(P,To)<FMath::Square(2700.);
        if(Visible&&!Loc.Equals(To,.1))L->SetActorLocation(To);
        if(L->GetLightComponent()->IsVisible()!=Visible)L->GetLightComponent()->SetVisibility(Visible);
    }
    // Keep just four pairs nearby, even with every corridor and classroom open.
    constexpr int Capacity=4;
    int Nearest[Capacity]={-1,-1,-1,-1};
    double Dist[Capacity]={1.e30,1.e30,1.e30,1.e30};
    for(int I=0;I<Count;++I)
    {
        const auto& R=Rooms[I];
        const FVector Delta=P-R.Origin()-FVector(0,0,142.);
        double D=Delta.SizeSquared()+Delta.Z*Delta.Z*2.;
        if(D>FMath::Square(4400.))continue;
        for(int K=0;K<Capacity;++K)
            if(D<Dist[K])
            {
                for(int J=Capacity-1;J>K;--J){Nearest[J]=Nearest[J-1];Dist[J]=Dist[J-1];}
                Dist[K]=D;Nearest[K]=I;break;
            }
    }
    for(int N=0;N<ClassLights.Num();++N)
    {
        APointLight* Light=ClassLights[N];
        if(!IsValid(Light))continue;
        int I=N<Capacity*2?Nearest[N/2]:INDEX_NONE;
        auto* Component=Light->GetLightComponent();
        if(I<0){if(Component->IsVisible())Component->SetVisibility(false);continue;}
        const auto& R=Rooms[I];
        const FVector To=R.Local(0.,R.Depth*(N%2?.244:-.244),R.Building==3?3.23:2.88);
        if(!Light->GetActorLocation().Equals(To,.08))Light->SetActorLocation(To);
        const float Level=R.Lab?91.f:R.Building==3?77.f:59.f;
        if(!FMath::IsNearlyEqual(Component->Intensity,Level))Component->SetIntensity(Level);
        if(!Component->IsVisible())Component->SetVisibility(true);
    }
}
void ACampusGuide::FanTick(float Dt)
{
    RefreshClassLights();
    const FVector At=Walker->GetActorLocation();
    for(int I=0;I<Spin.Num();++I)
    {
        if(!Running[I] && Spin[I]<=0.f && Page!=ECampusPage::Film)continue;
        Spin[I]=FMath::FInterpConstantTo(Spin[I],Page==ECampusPage::Film?.58f:Running[I]?1.f:0.f,Dt,Running[I]?.56f:.33f);
        if(Spin[I]<.0001f||FVector::DistSquared(At,CampusRooms::Rooms[I].Origin())>FMath::Square(5200.))continue;
        for(int K:RoomRotors[I])
            if(IsValid(Fans[K]))Fans[K]->AddActorLocalRotation(FRotator(0,-414.f*Spin[I]*Dt,0));
    }
    const int Room=RoomNumber();
    Airflow=Room>=0?Spin[Room]:0.f;
}
void ACampusGuide::SwitchLamps()
{
    bLights=!bLights;
    LastLitAt=FVector(0,0,100000.);
    for(TActorIterator<APointLight> It(GetWorld());It;++It)
        if(It->ActorHasTag(TEXT("ClassLight")) || It->ActorHasTag(TEXT("HallLight")) || It->ActorHasTag(TEXT("DormLight")))
            It->GetLightComponent()->SetVisibility(bLights);
    for(auto& M:Lamps) if(M) M->SetScalarParameterValue(TEXT("Glow"),bLights ? 2.8f : .002f);
    for(auto& M:Screens) if(M)
    {
        M->SetScalarParameterValue(TEXT("Glow"),bLights ? .14f : .001f);
        M->SetScalarParameterValue(TEXT("Power"),bLights ? .045f : .001f);
    }
    Message(bLights ? TEXT("室内灯光已开启") : TEXT("室内灯光已关闭"));
}
void ACampusGuide::StartVisit()
{
    bIsTest=FParse::Param(FCommandLine::Get(),TEXT("CampusTour"));
    if(bIsTest)
    {
        FParse::Value(FCommandLine::Get(),TEXT("CampusCapture="),TourPath);
        if(TourPath.IsEmpty()) TourPath=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Tour"));
        IFileManager::Get().MakeDirectory(*TourPath,true);
        FString Spec;
        if(FParse::Value(FCommandLine::Get(),TEXT("CampusStops="),Spec))
        {
            TArray<FString> Steps;
            Spec.ReplaceInline(TEXT("+"),TEXT(","));
            Spec.ParseIntoArray(Steps,TEXT(","),true);
            for(auto& N:Steps) TourSequence.Add(FCString::Atoi(*N));
        }
        if(TourSequence.IsEmpty())
        {
            TourSequence.Add(90);for(int I=0;I<CampusPlaces::Count;I++) TourSequence.Add(I);
            for(int I:{91,92,93,94,95,96,97,98,99,100,101,102})TourSequence.Add(I);
        }
        FParse::Value(FCommandLine::Get(),TEXT("CampusFrames="),StageWait);
        if(StageWait<16) StageWait=64;
        Report=TEXT("Zhijiang Campus / walk verification\n");
        FFileHelper::SaveStringToFile(Report,*(TourPath/TEXT("check.txt")));
    }
    if(!bIsTest)LoadBook();
    else if(FParse::Param(FCommandLine::Get(),TEXT("CampusBench90")))RateChoice=2;
    int Graphics=Quality;
    if(FParse::Value(FCommandLine::Get(),TEXT("CampusQuality="),Graphics)) Quality=FMath::Clamp(Graphics,0,2);
    SetupPerformance();
    ChangeQuality(Quality);
    Running.Init(0,CampusRooms::Count);
    Spin.Init(0.f,CampusRooms::Count);
    RoomRotors.SetNum(CampusRooms::Count);
    for(TActorIterator<AActor> It(GetWorld());It;++It)
    {
        if(It->Tags.IsEmpty())continue;
        if(It->ActorHasTag(TEXT("ClassLight"))) if(auto* L=Cast<APointLight>(*It)) ClassLights.Add(L);
        if(It->ActorHasTag(TEXT("DormLight"))) if(auto* L=Cast<APointLight>(*It)) DormLights.Add(L);
        if(It->ActorHasTag(TEXT("FanRotor")))
        {
            const int I=CampusRooms::Find(It->GetActorLocation());
            if(RoomRotors.IsValidIndex(I)) RoomRotors[I].Add(Fans.Add(*It));
            continue;
        }
        TInlineComponentArray<UStaticMeshComponent*> Parts;
        It->GetComponents(Parts);
        for(UStaticMeshComponent* C:Parts)
        {
            for(int I=0;I<C->GetNumMaterials();++I)
            {
                auto* M=C->GetMaterial(I);
                if(!M)continue;
                const FString Mat=M->GetName();
                const bool Window=Mat==TEXT("M_EveningGlass");
                const bool Lantern=Mat==TEXT("M_Lanterns");
                if(Window||Lantern||Mat==TEXT("M_OutsideBulbs"))
                {
                    auto* D=C->CreateDynamicMaterialInstance(I);
                    if(D)(Window?Glass:Lantern?Arch:Street).AddUnique(D);
                    continue;
                }
                const bool IsLamp=M->GetName()==TEXT("M_Lamps");
                const bool IsBoard=M->GetName()==TEXT("M_Board");
                if(IsLamp || IsBoard || M->GetName().StartsWith(TEXT("M_print_lcd")))
                {
                    auto* D=C->CreateDynamicMaterialInstance(I);
                    if(D)(IsLamp?Lamps:IsBoard?MessageBoards:Screens).AddUnique(D);
                }
            }
        }
    }
    TimeLight(TimeOfDay);
    if(!bLights){bLights=true; SwitchLamps();NoticeTime=0;}
    Walker->Gear->Bind(Walker,Walker->Lens);
    InitAudio();
    bStarted=true;
    SetPage(ECampusPage::Cover);
    if(FParse::Param(FCommandLine::Get(),TEXT("CampusWalk"))) Visit(LastStop);
}
void ACampusGuide::Visit(int Index)
{
    using namespace CampusPlaces;
    if(!Walker || Index<0 || Index>=Count) return;
    if(Walker->Gear&&Walker->Gear->Active())Walker->Gear->Suspend(true);
    const auto& Place=Stops[Index];
    FVector Pos;
    bool Valid=Walker->FindStandingPlace(Place.Origin(),Pos);
    if(!Valid)
    {
        UE_LOG(LogTemp,Warning,TEXT("No standing place: %d"),Index);
        Pos=Place.Origin()+FVector(0,0,126);
    }
    Walker->Place(Pos,Place.Look());
    Walker->SetFreeCamera(false);
    LastGround=Pos;
    bFree=false; bQuiet=false;
    LastStop=Index; Zoom=82;
    Walker->Lens->SetFieldOfView(Zoom);
    SetPage(ECampusPage::Walk);
    TravelFade=.42f; HintTime=8.f;
    Message(Place.Caption,3.7f);
    SaveBook();
}
void ACampusGuide::FlipView()
{
    const FVector StartEye=Walker->Lens->GetComponentLocation();
    if(!bFree)Walker->Gear->Suspend();else Walker->Gear->Resume();
    bFree=!bFree;
    if(bFree)
    {
        TakeOff=LastGround; TakeOffLook=GetControlRotation();
        Walker->SetFreeCamera(true);
        Walker->SetActorLocation(StartEye-FVector(0,0,70));
        Message(TEXT("自由镜头    E 上升    Q 下降    V 回到起点"));
    }
    else
    {
        Walker->Place(TakeOff,TakeOffLook);
        Walker->SetFreeCamera(false);
        LastGround=TakeOff;
        Message(TEXT("已回到步行位置"));
    }
    HintTime=4; TravelFade=.24f;
}


FString ACampusGuide::CardPath(int Index) const
{
    return Folder()/TEXT("Cards")/FString::Printf(TEXT("Place-%02d.jpg"),Index+1);
}
void ACampusGuide::LoadCards()
{
    Cards.SetNum(CampusPlaces::Count);
    if(!bShowMine)return;
    const int Begin=PageNumber*CampusPlaces::PerPage;
    for(int I=Begin;I<Begin+CampusPlaces::PerPage;I++)
    {
        if(!(StampMask&(1ull<<I))||Cards[I])continue;
        const auto File=CardPath(I);
        if(IFileManager::Get().FileExists(*File))
            Cards[I]=FImageUtils::ImportFileAsTexture2D(File);
    }
}
void ACampusGuide::ToggleGearList(bool Open)
{
    auto* Gear=Walker->Gear.Get();
    if(!Gear||bFree)return;
    Gear->SetWheel(Open);
    bShowMouseCursor=Open&&!bIsTest;
    bHasMouse=bPointer=false;
    if(Open)
    {
        Walker->Halt();
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        SetInputMode(Mode);
    }
    else SetInputMode(FInputModeGameOnly());
    if(auto* Hud=Cast<ACampusHud>(GetHUD()))Hud->Hovered=INDEX_NONE;
    MenuTone(Open?1:2);
}

bool ACampusGuide::GearInput(float Dt)
{
    using namespace DreamGear;
    auto* Gear=Walker->Gear.Get();
    if(!Gear||!Gear->Active()||bFree)return false;
    auto Press=[this](FKey K){return WasInputKeyJustPressed(K);};
    if(Press(EKeys::Tab)){ToggleGearList(!Gear->bWheel);return true;}
    const FKey Quick[]={EKeys::X,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    int Slot=INDEX_NONE;
    for(int i=0;i<DreamGear::Count;i++)if(Press(Quick[i]))Slot=i;
    if(Gear->bWheel)
    {
        int& Cursor=Gear->WheelIndex;
        if(Press(EKeys::Escape)||Press(EKeys::RightMouseButton)){ToggleGearList(false);return true;}
        if(Press(EKeys::LeftMouseButton))
        {
            if(auto* Hud=Cast<ACampusHud>(GetHUD());Hud&&Hud->Hovered>=700&&Hud->Hovered<700+DreamGear::Count)
                Slot=Hud->Hovered-700;
        }
        if(Press(EKeys::Enter)||Press(EKeys::SpaceBar))Slot=Cursor;
        int Step=0;
        if(Press(EKeys::Up)||Press(EKeys::W)||Press(EKeys::MouseScrollUp))Step=-1;
        if(Press(EKeys::Down)||Press(EKeys::S)||Press(EKeys::MouseScrollDown))Step=1;
        if(Press(EKeys::Left)||Press(EKeys::A))Step=-5;
        if(Press(EKeys::Right)||Press(EKeys::D))Step=5;
        if(Step){bPointer=false;Cursor=DreamMenu::Wrap(Cursor+Step,DreamGear::Count);MenuTone(0);}
        if(Slot==INDEX_NONE)
        {
            Gear->Update(Dt,this,true,bSound,Zoom);
            Gear->MoveCamera(Dt,FVector2D::ZeroVector,0,false,false);
            return true;
        }
        ToggleGearList(false);
        Gear->Equip(Slot);
        HintTime=.0f;NoticeTime=0;
        return true;
    }
    if(Slot>=0){Gear->Equip(Slot);HintTime=0;NoticeTime=0;}
    if(Press(EKeys::N))
    {
        Gear->Practice();
        Message(Gear->TargetUp()?TEXT("练习靶已展开    ·    N 收起"):TEXT("场地不足或练习靶已收起"),1.48f);
    }
    return false;
}

void ACampusGuide::Explore(float Dt)
{
    auto Press=[this](FKey K){ return WasInputKeyJustPressed(K); };
    auto Held=[this](FKey K){ return IsInputKeyDown(K); };
    auto* Gear=Walker->Gear.Get();
    if(!bFree&&GearInput(Dt))return;
    if(Press(EKeys::Escape)||Press(EKeys::F1)){Activate(2);return;}
    if(Press(EKeys::M)){Activate(1);return;}
    if((Press(EKeys::R)&&(bFree||Gear->Selected==DreamGear::Empty))||Press(EKeys::Home)){Visit(0);return;}
    if(Press(EKeys::V)){FlipView();return;}
    if(!bFree && Press(EKeys::E))
    {
        if(AtDesk()){BeginExam();return;}
        UseNearby();
    }
    else if(!bFree&&Press(EKeys::Q)&&AtDesk()&&RoomNumber()!=INDEX_NONE)UseNearby();
    if(Press(EKeys::T)){Activate(8);Message(TimeLabel());}
    if(Press(EKeys::G)){Activate(7);Message(Quality==0?TEXT("画质  ·  流畅"):Quality==1?TEXT("画质  ·  均衡"):TEXT("画质  ·  精细"));}
    if(Press(EKeys::F))Adjust(13,1);
    if(Press(EKeys::B)){Activate(9);Message(bSound?TEXT("环境声已开启"):TEXT("静音"));}
    if(Press(EKeys::H)){bQuiet=!bQuiet;HintTime=6;}
    if(Press(EKeys::P))Snap();
    if(Press(EKeys::MouseScrollUp)) Zoom=FMath::Max(34.f,Zoom-5);
    if(Press(EKeys::MouseScrollDown))Zoom=FMath::Min(98.f,Zoom+5);
    if(Press(EKeys::MiddleMouseButton))Zoom=82;
    const bool Low=!bFree&&!Gear->IsPhasing()&&(Held(EKeys::LeftControl)||Held(EKeys::RightControl));
    if(!bFree)Walker->SetLowStance(Low);
    if(!bFree&&Press(EKeys::SpaceBar)&&!Low)Walker->Jump();
    if(WasInputKeyJustReleased(EKeys::SpaceBar))Walker->StopJumping();
    float DX=0,DY=0;
    GetInputMouseDelta(DX,DY);
    const float AxisX=float(Held(EKeys::Right))-float(Held(EKeys::Left));
    const float AxisY=float(Held(EKeys::Up))-float(Held(EKeys::Down));
    FRotator Aim=GetControlRotation().GetNormalized();
    const float ZoomRatio=Walker->Lens->FieldOfView/82.f;
    Aim.Yaw+=(DX*LookSpeed+AxisX*Dt*93)*ZoomRatio;
    Aim.Pitch=FMath::Clamp(Aim.Pitch+(DY*LookSpeed+AxisY*Dt*75)*ZoomRatio,-86.,86.);
    Aim.Roll=0; SetControlRotation(Aim);
    if(!bFree)
    {
        Gear->Update(Dt,this,false,bSound,Zoom);
        Gear->MoveCamera(Dt,FVector2D(DX,DY),float(Held(EKeys::D))-float(Held(EKeys::A)),Held(EKeys::LeftShift)||Held(EKeys::RightShift),Low||Walker->IsCrouched());
    }
    if(bFree||Gear->Selected==0)
    {
        const float TargetFov=Held(EKeys::RightMouseButton)?FMath::Min(Zoom,36.f):Zoom;
        Walker->Lens->SetFieldOfView(FMath::FInterpTo(Walker->Lens->FieldOfView,TargetFov,Dt,12.f));
    }
    Walker->Navigate(float(Held(EKeys::W))-float(Held(EKeys::S)),float(Held(EKeys::D))-float(Held(EKeys::A)),
        float(Held(EKeys::E)||Held(EKeys::SpaceBar))-float(Held(EKeys::Q)||Held(EKeys::LeftControl)),
        Held(EKeys::LeftShift)||Held(EKeys::RightShift));
}
void ACampusGuide::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if(!IsLocalController())return;
    if(!Walker||Walker!=GetPawn())
    {
        Walker=Cast<ACampusWalker>(GetPawn());
        if(!Walker)return;
        StartVisit();
    }
    PageTime+=Dt;FocusAge+=Dt;DialogAge+=Dt;
    ExamFlash=FMath::Max(0.f,ExamFlash-Dt);
    ExamWarning=FMath::Max(0.f,ExamWarning-Dt);
    CollectFrameTime();
    for(float* Remaining:{&NoticeTime,&PhotoFlash,&HintTime,&TravelFade})*Remaining=FMath::Max(0.f,*Remaining-Dt);
    UpdatePhoto();
    if(Page==ECampusPage::Film && !bIsTest)FrameFilm(Dt);
    else if(bIsTest)TourTick();
    else if(Page==ECampusPage::Storm)StormFrame(Dt);
    else if(Page==ECampusPage::Exam)ExamInput();
    else if(Page==ECampusPage::Walk)Explore(Dt);else MenuInput();
    if(Page==ECampusPage::Walk)
    {
        const FVector P=Walker->GetActorLocation();
        if(!bFree)
        {
            if(!CampusPlaces::OnLand(P)||P.Z < -130)
            {
                if(Walker->Gear->IsPhasing())Walker->Gear->ClearVeil();
                Walker->Place(LastGround,GetControlRotation());
                Message(TEXT("已到岸边或场景边缘    ·    V 自由镜头"),1.6f);
            }
            else if(Walker->GetCharacterMovement()->IsMovingOnGround()) LastGround=P+FVector(0,0,Walker->BaseAdjustment());
        }
        else
        {
            const FVector Limited(FMath::Clamp(P.X,-18800.,44100.),FMath::Clamp(P.Y,-45100.,29000.),FMath::Clamp(P.Z,18.,23600.));
            if(!P.Equals(Limited)) Walker->SetActorLocation(Limited);
        }
    }
    const double FanStart=bIsTest ? FPlatformTime::Seconds() : 0.;
    if(Page==ECampusPage::Walk||Page==ECampusPage::Film)FanTick(Dt);
    else Airflow=0;
    const double SoundStart=bIsTest ? FPlatformTime::Seconds() : 0.;
    AudioTick(Dt);
    if(bIsTest){FanUsec+=(SoundStart-FanStart)*1.e6;AudioUsec+=(FPlatformTime::Seconds()-SoundStart)*1.e6;}
}
