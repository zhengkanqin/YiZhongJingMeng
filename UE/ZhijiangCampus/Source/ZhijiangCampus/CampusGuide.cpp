#include "CampusGuide.h"
#include "DreamBook.h"
#include "CampusDoors.h"
#include "CampusPaths.h"
#include "DreamGear.h"
#include "DreamStorm.h"
#include "DreamExam.h"
#include "ExamDesk.h"
#include "ProceduralMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "CampusHud.h"
#include "CampusWalker.h"
#include "CampusPlaces.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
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
    ClearLootActors();
    if(Doors)Doors->Clear();
    ClearDesk();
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
        TimeOfDay=FMath::Clamp(FCString::Atoi(*Data[3]),0,3);
        Quality=FMath::Clamp(FCString::Atoi(*Data[4]),0,2);
        bSound=FCString::Atoi(*Data[5])!=0;
        LookSpeed=FMath::Clamp(FCString::Atof(*Data[6]),.045f,.205f);
        // ZJ-1 saves from the original campus have only the first seven lines.
        if(Data.Num()>=8)RateChoice=FMath::Clamp(FCString::Atoi(*Data[7]),0,int(UE_ARRAY_COUNT(DreamMenu::MaxFps))-1);
        if(Data.Num()>=9)bShowFps=FCString::Atoi(*Data[8])!=0;
        if(Data.Num()>=10)bLights=FCString::Atoi(*Data[9])!=0;
        ReadBindings(Data);
        if(Walker&&Walker->Gear)Walker->Gear->LoadSupplies(Data);
    }
}
void ACampusGuide::SaveBook()
{
    if(!Walker) return;
    const FString Dir=Folder();
    IFileManager::Get().MakeDirectory(*Dir,true);
    FString Record=FString::Printf(TEXT("ZJ-1\n%llu\n%d\n%d\n%d\n%d\n%.4f\n%d\n%d\n%d\n"),static_cast<unsigned long long>(StampMask),bDemo?DemoStop:LastStop,bDemo?DemoLight:TimeOfDay,Quality,int32(bSound),LookSpeed,RateChoice,int32(bShowFps),int32(bLights));
    if(Walker->Gear)Walker->Gear->WriteSupplies(Record);
    WriteBindings(Record);
    if(!FFileHelper::SaveStringToFile(Record,*(Dir/TEXT("Album.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        Message(TEXT("无法保存相册进度，请检查目录权限"));
}
int ACampusGuide::StampCount() const { return FPlatformMath::CountBits64(StampMask); }
FString ACampusGuide::TimeLabel() const
{
    return TimeOfDay==0 ? TEXT("斜阳") : TimeOfDay==1 ? TEXT("薄暮") : TimeOfDay==3 ? TEXT("深夜") : TEXT("晴昼");
}
void ACampusGuide::Message(const FString& Text,float Seconds)
{
    Notice=Text; NoticeTime=Seconds;
}
void ACampusGuide::TimeLight(int Index)
{
    TimeOfDay=Index;
    // Light direction is where rays travel, expressed in the imported scene's axes.
    LastLitAt=FVector(0,0,100000.);
    const bool Dusk=Index==1, Day=Index==2, Night=Index==3;
    if(Walker&&Walker->Gear)Walker->Gear->SetDarkness(Night?1.f:Dusk?.34f:.08f);
    for(auto& M:Glass) if(M)M->SetScalarParameterValue(TEXT("Evening"),Night?.025f:Dusk?.139f:0.f);
    for(auto& M:MessageBoards)if(M)
    {
        M->SetScalarParameterValue(TEXT("Glow"),bBoard?(Night?.18f:Dusk?.43f:1.67f):0.f);
        M->SetScalarParameterValue(TEXT("Power"),bBoard?.15f:.001f);
    }
    for(auto& M:Arch) if(M)M->SetScalarParameterValue(TEXT("Evening"),Night?1.6f:Dusk?.41f:.047f);
    for(auto& M:Street) if(M)M->SetScalarParameterValue(TEXT("Evening"),Night?8.4f:Dusk?4.2f:.035f);
    for(TActorIterator<APointLight> It(GetWorld());It;++It)
        if(It->ActorHasTag(TEXT("DuskLight")))
        {
            auto* Bulb=It->GetLightComponent();
            Bulb->SetVisibility(Dusk||Night);
            const FVector L=It->GetActorLocation();
            if(L.X<0)
            {
                Bulb->SetIntensity(Night?(L.Z>900?48.f:72.f):(L.Z>900?14.f:25.f));
                It->SetActorLocation(FVector(L.Z>900 ? -358. : -136.,L.Y,L.Z>900 ? 1115. : 578.));
            }
            if(L.X>17000) Bulb->SetIntensity(Night?115.f:58.f);
            if(L.X>2300 && L.X<3000)Bulb->SetIntensity(Night?31.f:13.f);
        }
    for(TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
    {
        It->SetActorRotation(Night ? FRotator(-27,-110,0) : Dusk ? FRotator(-5.8,-136,0) : Day ? FRotator(-54,-46,0) : FRotator(-27.3,54,0));
        ULightComponent* Sun=It->GetLightComponent();
        Sun->SetIntensity(Night ? .265f : Dusk ? 4.8f : Day ? 17.f : 12.f);
        Sun->SetLightColor(Night ? FLinearColor(.19f,.36f,.74f) : Dusk ? FLinearColor(1,.51f,.255f) : Day ? FLinearColor(1,.969f,.898f) : FLinearColor(1,.818f,.59f));
    }
    for(TActorIterator<ASkyLight> It(GetWorld()); It; ++It)
    {
        auto* Sky=It->GetLightComponent();
        Sky->SetIntensity(Night ? .24f : Dusk ? 2.08f : Day ? 1.28f : 1.46f);
        Sky->SetLightColor(Night ? FLinearColor(.104f,.16f,.29f) : Dusk ? FLinearColor(.55f,.66f,1.f) : FLinearColor::White);
    }
    for(TActorIterator<AExponentialHeightFog> It(GetWorld());It;++It)
    {
        auto* Fog=It->GetComponent();
        Fog->SetFogInscatteringColor(Night ? FLinearColor(.015f,.025f,.07f) : Dusk ? FLinearColor(.092f,.107f,.19f) : FLinearColor(.47f,.625f,.79f));
        Fog->SetFogDensity(Night ? .019f : Dusk ? .012f : Day ? .009f : .011f);
    }
    for(TActorIterator<APostProcessVolume> It(GetWorld());It;++It)
    {
        auto& Post=It->Settings;
        Post.AutoExposureBias=Night ? -.54f : Dusk ? .12f : Day ? .22f : .36f;
        Post.AutoExposureMinBrightness=Night ? -2.16f : Dusk ? -2.1f : -1.25f;
        Post.AutoExposureMaxBrightness=Night ? 1.44f : Day ? 4.1f : 3.35f;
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
        MenuTone(0);
    }
    else if(AtBoard())
    {
        bBoard=!bBoard;
        for(auto& M:MessageBoards)if(M)
        {
            M->SetScalarParameterValue(TEXT("Glow"),bBoard?(TimeOfDay==3?.18f:TimeOfDay==1?.43f:1.67f):0.f);
            M->SetScalarParameterValue(TEXT("Power"),bBoard?.15f:.001f);
        }
        MenuTone(0);
    }
}
bool ACampusGuide::AtDesk() const
{
    FVector Seat;
    return NearestDesk(Seat);
}

FCampusInteraction ACampusGuide::FindInteraction() const
{
    using FTarget=FCampusInteraction;
    if(Books||Page!=ECampusPage::Walk||bFree||!Walker||!Walker->Gear||Walker->Gear->bWheel)return {};
    const auto Pickup=FindPickup();
    if(Pickup.Kind==FTarget::Pickup)return Pickup;
    if(bInLakeStudy||FVector::DistSquared2D(Walker->GetActorLocation(),FVector(27635,10735,0))<400.*400.)
        return LakeInteraction();
    if(Doors&&!Walker->Gear->IsPhasing())
    {
        const auto Fixture=Doors->FindUse(Walker);
        if(Fixture.Kind!=FTarget::None)return Fixture;
    }
    FVector Seat,Table;
    if(NearestDesk(Seat,&Table))return {FTarget::Desk,Table};
    const int Room=RoomNumber();
    if(RoomRotors.IsValidIndex(Room))
    {
        const FVector Eye=Walker->Lens->GetComponentLocation(),Aim=GetControlRotation().Vector();
        double Best=-2.;
        FTarget Fan;
        for(int K:RoomRotors[Room])if(IsValid(Fans[K]))
        {
            const FVector Hub=Fans[K]->GetActorLocation();
            const double Score=(Hub-Eye).GetSafeNormal().Dot(Aim);
            if(Score>Best){Best=Score;Fan={FTarget::Fan,Hub};}
        }
        return Fan;
    }
    // Front LED panel centre, matching the UV origin in PrepareCampus.py.
    if(AtBoard())return {FTarget::Board,FVector(17870,0,1379)};
    return {};
}

bool ACampusGuide::NearestDesk(FVector& EyePosition,FVector* Table) const
{
    if(!Walker||bFree||(Walker->Gear&&Walker->Gear->IsPhasing()))return false;
    const FVector P=Walker->GetActorLocation();
    const int Room=CampusRooms::Find(P);
    if(Room==INDEX_NONE||Walker->GetCharacterMovement()->IsFalling())return false;
    const auto& R=CampusRooms::Rooms[Room];
    const FVector D=P-R.Origin();
    const double StandingZ=D.Z+Walker->BaseAdjustment();
    if(StandingZ<50.||StandingZ>124.)return false;
    const double Across=R.Heading==90?-D.X:D.Y;
    const double Forward=(R.Heading==90?D.Y:D.X)+R.Depth*50.;
    double Best=DBL_MAX;
    auto Bench=[&](double X,double Y,double HalfWidth,double HalfDepth)
    {
        const double DX=FMath::Max(0.,FMath::Abs(Across-X)-HalfWidth);
        const double DY=FMath::Max(0.,FMath::Abs(Forward-Y)-HalfDepth);
        if(DX*DX+DY*DY>95.*95.)return;
        const double Offset=R.Lab?79.6:51.4;
        for(int Side:{-1,1})
        {
            const double SeatX=X+Side*HalfWidth*.5;
            const FVector Seat=R.Local(SeatX*.01,(Y-Offset)*.01-R.Depth*.5,R.Lab?1.31:1.245);
            const FVector Top=R.Local(SeatX*.01,Y*.01-R.Depth*.5,.79);
            const FVector Toward=Top-Walker->Lens->GetComponentLocation();
            const double Score=FVector::DistSquared2D(P,Seat)-5900.*Toward.GetSafeNormal().Dot(GetControlRotation().Vector());
            if(Score<Best){Best=Score;EyePosition=Seat;if(Table)*Table=Top;}
        }
    };
    if(R.Lab)
    {
        for(double Y:{271.8,469.1,666.4,863.7})
            for(double X:{-387.1,0.,387.1})Bench(X,Y,132.,43.2);
    }
    else for(int J=0;J<5;J++)
        for(double X:{-338.,-135.,135.,338.})
            Bench(X*R.Width/9.92,(303.+138.9*J)*R.Depth/12.16,64.55*R.Width/9.92,23.);
    return Best!=DBL_MAX;
}

void ACampusGuide::BeginExam()
{
    if(Page!=ECampusPage::Walk||!NearestDesk(SeatTarget))return;
    ExamRandom.Initialize(1208+FMath::RoundToInt(GetWorld()->GetTimeSeconds()*100.f));
    ExamQuestions.Reset();
    for(int& V:ExamSelected)V=INDEX_NONE;
    ExamLook=GetControlRotation();
    ExamSavedFov=Zoom;
    ExamSavedCameraOffset=Walker->Lens->GetRelativeLocation();
    Walker->Halt();
    // Keep the capsule on the floor. The examination owns input while the player sits.
    SetPage(ECampusPage::Exam);
    SavedFirstFov=Walker->Lens->FirstPersonFieldOfView;
    SavedDeskAspect=Walker->Lens->AspectRatio;
    ExamSheet=DreamGear::Prop(Walker,Walker->Lens,TEXT("Sheet"),true);
    ExamPen=DreamGear::Prop(Walker,ExamSheet,TEXT("Pen"),true);
    // The glove and pen are modelled in the same nib-centred coordinates.
    ExamHand=DreamGear::Prop(Walker,ExamPen,TEXT("ExamGlove"),true);
    const int Slot=ExamSheet?ExamSheet->GetMaterialIndex(TEXT("M_ExamPage")):INDEX_NONE;
    UMaterialInstanceDynamic* PageInk=Slot!=INDEX_NONE?ExamSheet->CreateDynamicMaterialInstance(Slot):nullptr;
    ExamPageInk=PageInk;
    if(!PageInk||!ExamHand||!ExamPen)
    {
        UE_LOG(LogTemp,Error,TEXT("Study desk failed to load"));
        EndExam();
        return;
    }
    ExamPrint=NewObject<UTextureRenderTarget2D>(this);
    ExamPrint->ClearColor=FLinearColor(.87f,.83f,.72f,1.f);
    ExamPrint->TargetGamma=2.2f;
    ExamPrint->InitCustomFormat(2252,1512,PF_B8G8R8A8,false);
    ExamPrint->UpdateResourceImmediate(true);
    PageInk->SetTextureParameterValue(TEXT("PrintedPage"),ExamPrint);
    CoverPrint=NewObject<UTextureRenderTarget2D>(this);
    CoverPrint->ClearColor=FLinearColor(.32f,.42f,.34f,1.f);
    CoverPrint->TargetGamma=2.2f;
    CoverPrint->InitCustomFormat(1689,1134,PF_B8G8R8A8,false);
    CoverPrint->UpdateResourceImmediate(true);
    ExamCover=NewObject<UProceduralMeshComponent>(Walker);
    ExamCover->SetupAttachment(ExamSheet);
    ExamCover->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    ExamCover->SetOnlyOwnerSee(true);
    ExamCover->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ExamCover->SetGenerateOverlapEvents(false);
    ExamCover->SetCanEverAffectNavigation(false);
    ExamCover->SetCastShadow(false);
    ExamCover->SetBoundsScale(2.45f);
    auto* CoverInk=UMaterialInstanceDynamic::Create(PageInk->Parent,ExamCover);
    CoverInk->SetTextureParameterValue(TEXT("PrintedPage"),CoverPrint);
    ExamCover->SetMaterial(0,CoverInk);
    ExamCover->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Campus/Props/M_Paper.M_Paper")));
    FoldCover(0.f);
    ExamCover->RegisterComponent();
    ShadeExam();
    bHoverCover=bCoverPrinted=false;
    Study=EStudyPhase::Sitting;
    OpeningTime=0.f;
    ExamStrokeStart=ExamDesk::RestPose();
    PageTurn=0;
    SheetTurn=ExamEntry=0;
    bPaperPrinted=false;
    ExamFrame(0);
    MenuTone(7);
}
void ACampusGuide::ClearDesk()
{
    if(IsValid(ExamCover))ExamCover->DestroyComponent();
    ExamCover=nullptr;
    for(auto* Part:{ExamHand.Get(),ExamPen.Get(),ExamSheet.Get()})
        if(IsValid(Part))Part->DestroyComponent();
    ExamPen=ExamHand=ExamSheet=nullptr;
    ExamPrint=nullptr;
    CoverPrint=nullptr;
    ExamPageInk=nullptr;
    Study=EStudyPhase::Away;
    bPaperPrinted=false;
}

void ACampusGuide::StartPaper()
{
    bPaperPrinted=false;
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
    ClearDesk();
    if(Walker)
    {
        Walker->Lens->SetRelativeLocation(ExamSavedCameraOffset);
        Walker->Lens->SetFieldOfView(ExamSavedFov);
        Walker->Lens->SetFirstPersonFieldOfView(SavedFirstFov);
        Walker->Lens->SetAspectRatio(SavedDeskAspect);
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
    MenuTone(2);
}
void ACampusGuide::ChooseAnswer(int Option)
{
    if(Study!=EStudyPhase::Writing||bExamDone||!EditableQuestion(ExamIndex)||Option<0||Option>3)return;
    ExamSelected[ExamIndex]=Option;
    ExamFocus=Option;
    ExamWarning=0;
    ExamStrokeStart=ExamPen->GetRelativeTransform();
    ExamFlash=ExamDesk::StrokeTime;
    MenuTone(3);
}
void ACampusGuide::ExamFrame(float Dt)
{
    using namespace ExamDesk;
    if(!Walker||!ExamSheet||!ExamHand||!ExamPen)return;
    SheetTurn=FMath::Max(0.f,SheetTurn-Dt);
    PositionSeated(Dt);
    if(Study!=EStudyPhase::Writing)return;
    const int Row=ExamSelected[ExamIndex];
    if(ExamFlash>0&&!bExamDone&&Row!=INDEX_NONE)
        ExamPen->SetRelativeTransform(WritePose(ExamStrokeStart,Row,ExamFlash));
    else
    {
        // An immediate page change may interrupt a stroke. Retract from the
        // actual position without following the pointer onto the next row.
        const FTransform Current=ExamPen->GetRelativeTransform(),Rest=RestPose();
        FTransform Pose=Rest;
        if(!Current.Equals(Rest,.002))Pose.Blend(Current,Rest,1.f-FMath::Exp(-Dt*23.f));
        ExamPen->SetRelativeTransform(Pose);
    }
}
void ACampusGuide::OpenPaper()
{
    if(Study!=EStudyPhase::Closed)return;
    StartPaper();
    Study=EStudyPhase::Opening;
    OpeningTime=0.f;
    bPaperPrinted=false;
    MenuTone(4);
}
bool ACampusGuide::SubmitExam()
{
    if(Study!=EStudyPhase::Writing||bExamDone||ExamQuestions.Num()!=DreamExam::Count)return false;
    for(int I=0;I<ExamQuestions.Num();I++)
    {
        if(ExamSelected[I]!=INDEX_NONE)continue;
        ExamIndex=I;ExamFocus=0;ExamFlash=0;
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
    if(Study!=EStudyPhase::Writing)
    {
        if(Action==Open)OpenPaper();
        return;
    }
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
    SheetTurn=.26f;
    PageTurn=Action==Back?-1:1;
    ExamFocus=FMath::Max(0,ExamSelected[ExamIndex]);
    MenuTone(4);
}
void ACampusGuide::ExamInput()
{
    using namespace DreamExam;
    auto Press=[this](FKey Key){return WasInputKeyJustPressed(Key);};
    if(Study==EStudyPhase::Closed&&KeyFor(EKeys::E)==EKeys::RightMouseButton&&Press(EKeys::RightMouseButton))
        {OpenPaper();return;}
    if(Press(EKeys::Escape)||Press(EKeys::RightMouseButton)||Press(EKeys::Gamepad_FaceButton_Right)){EndExam();return;}
    if(Study==EStudyPhase::Sitting||Study==EStudyPhase::Opening)return;
    const bool Closed=Study==EStudyPhase::Closed;
    if(Press(EKeys::LeftMouseButton))
    {
        const auto* Hud=Cast<ACampusHud>(GetHUD());
        if(!Hud||!ExamSheet)return;
        // Sample the pointer at press time. During temporary viewport capture
        // Windows can suppress that sample, so retain the last drawn position.
        float X=-1,Y=-1;
        int32 W=0,H=0;
        GetViewportSize(W,H);
        const bool Live=!bIsTest&&W>0&&H>0&&GetMousePosition(X,Y);
        FVector2D UV;
        if(Live)
            UV=ExamDesk::Unproject(ExamSheet->GetRelativeTransform(),W,H,X,Y,Closed);
        else
        {
            UV=ExamDesk::Unproject(ExamSheet->GetRelativeTransform(),Hud->W,Hud->H,Hud->Mx,Hud->My,Closed);
        }
        ExamAction(Closed?ExamDesk::CoverAction(UV):ExamDesk::ActionAt(Hud->PaperZones,UV));
        return;
    }
    if(Closed)
    {
        if(Press(KeyFor(EKeys::E))||Press(EKeys::Enter)||Press(EKeys::Gamepad_FaceButton_Bottom))OpenPaper();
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
    if(P.Equals(LastLitAt,12.)) return;
    LastLitAt=P;
    bIndoors=false;
    bRoomLit=Doors?Doors->LitAt(P,&bIndoors):bLights;
    const bool Night=TimeOfDay==3;
    const FLinearColor Cool(.24f,.44f,.82f),Warm(1.f,.931f,.82f);
    auto PlaceLight=[](APointLight* Lamp,FVector To,float Power,float Radius,float Size,FLinearColor Color,bool Occlude,bool Bounce=false)
    {
        auto* Point=CastChecked<UPointLightComponent>(Lamp->GetLightComponent());
        if(!Lamp->GetActorLocation().Equals(To,.08))Lamp->SetActorLocation(To);
        Point->SetCastShadows(Occlude);
        Point->SetUseInverseSquaredFalloff(!Bounce);
        if(Bounce)Point->SetLightFalloffExponent(2.1f);
        Point->SetAttenuationRadius(Radius);
        Point->SetSourceRadius(Size);
        Point->SetSpecularScale(Bounce?0.f:.46f);
        Point->SetIntensity(Power);
        Point->SetLightColor(Color);
        if(!Point->IsVisible())Point->SetVisibility(true);
    };
    for(auto& L:HallLights)if(IsValid(L))
    {
        const FVector Loc=L->GetActorLocation();
        auto* Point=CastChecked<UPointLightComponent>(L->GetLightComponent());
        if(bHallDirty)Point->SetVisibility(Doors?Doors->LitAt(Loc):bLights);
        // A neighbouring circuit can illuminate an open doorway. Keep it
        // switched on and let the walls and closed door block its light.
        Point->SetCastShadows(bIndoors&&!bRoomLit&&Point->IsVisible()&&
            FVector::DistSquared(P,Loc)<FMath::Square(Point->AttenuationRadius+465.f));
    }
    bHallDirty=false;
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
        const bool Lit=Doors?Doors->LitAt(To):bLights;
        const bool Occupied=bIndoors&&FMath::Abs(P.X-To.X)<222.&&FMath::Abs(P.Y-To.Y)<361.&&
            P.Z>To.Z-288.&&P.Z<To.Z+60.;
        const bool AtDoor=!bIndoors&&FMath::Abs(P.X-To.X)<222.&&FMath::Abs(P.Y-To.Y)<664.&&
            P.Z>To.Z-288.&&P.Z<To.Z+60.;
        if((Occupied||AtDoor)&&(Lit||Night))
        {
            const FVector Source=Lit?To:To+FVector(0,Side*178.,-71.);
            PlaceLight(L,Source,Lit?(Night?122.f:67.f):5.1f,633.f,34.f,Lit?Warm:Cool,true);
        }
        else if(!bIndoors&&Lit&&FVector::DistSquared(P,To)<FMath::Square(2380.))
            PlaceLight(L,To,Night?92.f:66.f,506.f,43.f,Warm,true);
        else if(L->GetLightComponent()->IsVisible())L->GetLightComponent()->SetVisibility(false);
    }
    // Preserve the same layout on both sides of a threshold. Away from
    // doorways the eight light actors cover four neighbouring classrooms.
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
    int FocusRoom=Find(P);
    if(FocusRoom==INDEX_NONE&&!bIndoors&&Nearest[0]>=0)
    {
        const auto& R=Rooms[Nearest[0]];
        const FVector D=P-R.Origin();
        const double Across=R.Heading==90?-D.X:D.Y;
        const double Along=R.Heading==90?D.Y:D.X;
        if(D.Z>=0&&D.Z<(R.Building==3?395.:368.)&&Across>=R.Width*50.-4.&&
            Across<R.Width*50.+262.&&FMath::Abs(Along)<R.Depth*50.)FocusRoom=Nearest[0];
    }
    const FReadingRoom* Library=nullptr;
    if(FocusRoom==INDEX_NONE)
        for(const auto& R:Readings)
            if(P.Z>=R.Floor*100.&&P.Z<R.Floor*100.+367.&&P.Y-R.East*100.>=-497.&&P.Y-R.East*100.<758.
                &&FMath::Abs(P.X-R.North*100.)<R.Depth*50.-4){Library=&R;break;}
    const bool Focused=Library||FocusRoom!=INDEX_NONE;
    for(int N=0;N<ClassLights.Num();++N)
    {
        APointLight* Light=ClassLights[N];
        if(!IsValid(Light))continue;
        const int I=Focused?FocusRoom:N<Capacity*2?Nearest[N/2]:INDEX_NONE;
        auto* Component=Light->GetLightComponent();
        if((!Library&&I<0)||(!Focused&&bIndoors))
        {
            if(Component->IsVisible())Component->SetVisibility(false);continue;
        }
        const auto R=Library?FTeachingRoom{0,0,Library->East,Library->North,Library->Floor,9.92,Library->Depth,0,false}:Rooms[I];
        const bool Lit=Doors?Doors->LitAt(R.Local(0,0,1)):bLights;
        const bool Moon=!Lit&&Night&&Focused&&N<4;
        if(!Lit&&!Moon){if(Component->IsVisible())Component->SetVisibility(false);continue;}
        if(Focused&&N>=4)
        {
            // Diffuse return from the plaster and desks. Bounded attenuation
            // avoids a second hot spot at eye height or under a ceiling fan.
            const FVector Bounce=R.Local((N<6?-.17:.17)*R.Width,(N%2?.206:-.206)*R.Depth,1.82);
            PlaceLight(Light,Bounce,Night?.138f:.079f,Library?344.f:456.f,54.f,FLinearColor(1.f,.91f,.81f),false,true);
            continue;
        }
        const double Row=N%2?.244:-.244;
        const double Col=Moon?(N<2?-.338:.129):Focused?(N<2?-.209:.209):0.;
        const FVector To=R.Local(Col*R.Width,Row*R.Depth,Moon?2.35:R.Building==3?3.18:2.91);
        const float Power=Moon?(N<2?5.6f:1.72f):
            (R.Lab?1.25f:Library||R.Building==3?1.17f:1.f)*(Focused?(Night?118.f:58.f):(Night?128.f:64.f));
        PlaceLight(Light,To,Power,Focused?706.f:625.f,Moon?71.f:38.f,Moon?Cool:Warm,Focused||N<2);
    }
}
void ACampusGuide::FanTick(float Dt)
{
    RefreshClassLights();
    if(Walker->Gear)Walker->Gear->UpdateLighting(Dt,bIndoors,bRoomLit);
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
    bHallDirty=true;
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
    if(Doors)Doors->SetLights(bLights);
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
    if(!bIsTest)
    {
        // Legacy visitors keep the equipment granted before inventory saves existed.
        if(!IFileManager::Get().FileExists(*(Folder()/TEXT("Album.txt"))))Walker->Gear->ClearPack();
        LoadBook();
    }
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
        if(It->ActorHasTag(TEXT("LakeStudy")))
        {
            LakeStudy=*It;
            SetLakeStudy(false);
            continue;
        }
        if(It->ActorHasTag(TEXT("ClassLight"))) if(auto* L=Cast<APointLight>(*It)) ClassLights.Add(L);
        if(It->ActorHasTag(TEXT("DormLight"))) if(auto* L=Cast<APointLight>(*It)) DormLights.Add(L);
        if(It->ActorHasTag(TEXT("HallLight"))) if(auto* L=Cast<APointLight>(*It)) HallLights.Add(L);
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
    Doors=NewObject<UCampusDoors>(this,TEXT("CampusDoors"));
    if(Doors)
    {
        Doors->Initialize(Walker,bLights);
        for(auto& M:Lamps)if(M)Doors->BindLight(M);
        for(auto& M:Screens)if(M)Doors->BindLight(M);
    }
    CampusPaths::Install(GetWorld());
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
    if(bInLakeStudy)SetLakeStudy(false);
    if(Page==ECampusPage::Exam)EndExam();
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
    if(bDemo&&!Books)RegroupMonsters();
    TravelFade=.42f; HintTime=0.f;
    SaveBook();
}
void ACampusGuide::FlipView()
{
    if(bInLakeStudy){Message(TEXT("先从钟对面的圆门返回湖畔"),2.4f);return;}
    const FVector StartEye=Walker->Lens->GetComponentLocation();
    if(!bFree)Walker->Gear->Suspend();else Walker->Gear->Resume();
    bFree=!bFree;
    if(bFree)
    {
        TakeOff=LastGround; TakeOffLook=GetControlRotation();
        Walker->SetFreeCamera(true);
        Walker->SetActorLocation(StartEye-FVector(0,0,70));
    }
    else
    {
        Walker->Place(TakeOff,TakeOffLook);
        Walker->SetFreeCamera(false);
        LastGround=TakeOff;
    }
    HintTime=0; TravelFade=.24f;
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
    CancelBagDrag();
    if(Open&&Gear->BagTab!=DreamGear::Scenes)Gear->BagTab=DreamGear::Pack;
    Gear->SetWheel(Open);
    if(Open)
    {
        if(Gear->BagTab==DreamGear::Scenes&&(!bDemo||Books))Gear->BagTab=DreamGear::Pack;
        PackCursor=FMath::Max(0,Gear->CellFor(Gear->Selected));
        CatalogCursor=DreamGear::EnergyCharm;
        Gear->WheelIndex=PackCursor;
        Gear->SceneRow=0;NoticeTime=0;
    }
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
    if(auto* Hud=Cast<ACampusHud>(GetHUD()))
    {
        Hud->Hovered=Hud->HoverCell=INDEX_NONE;
        Hud->BagActions.Reset();
    }
    MenuTone(Open?1:2);
}

void ACampusGuide::Explore(float Dt)
{
    auto Press=[this](FKey K){K=KeyFor(K);return WasInputKeyJustPressed(K)||(K==EKeys::LeftShift&&WasInputKeyJustPressed(EKeys::RightShift));};
    auto Held=[this](FKey K){K=KeyFor(K);return IsInputKeyDown(K)||(K==EKeys::LeftShift&&IsInputKeyDown(EKeys::RightShift));};
    auto* Gear=Walker->Gear.Get();
    if(!bFree&&GearInput(Dt))return;
    if(!Books)
    {
        if(Press(EKeys::Escape)||Press(EKeys::F1)){Activate(2);return;}
        if(Press(EKeys::M)){Activate(1);return;}
        if((Press(EKeys::R)&&(bFree||Gear->Selected==DreamGear::Empty))||Press(EKeys::Home)){Visit(0);return;}
        if(Press(EKeys::V)){FlipView();return;}
    }
    const bool PressRight=Press(EKeys::E),PressLeft=Press(EKeys::Q);
    const bool UseRight=!bFree&&Gear->SideKey(Dt,true,PressRight,Held(EKeys::E),
        PressRight&&FindInteraction().Kind!=FCampusInteraction::None);
    const bool UseLeft=!bFree&&Gear->SideKey(Dt,false,PressLeft,Held(EKeys::Q),
        PressLeft&&AtDesk()&&RoomNumber()!=INDEX_NONE);
    if(UseRight)
    {
        const auto Target=FindInteraction();
        if(Target.Kind==FCampusInteraction::Pickup)
        {
            CollectPickup(Target.Index);
            return;
        }
        if(Target.Kind==FCampusInteraction::PaperBoat||Target.Kind==FCampusInteraction::Letter||Target.Kind==FCampusInteraction::Shore)
        {
            UseLake(Target);return;
        }
        if(Target.Kind==FCampusInteraction::Door||Target.Kind==FCampusInteraction::Light)
        {
            Doors->Use(Target);
            if(Doors->LastUseWasLight())bHallDirty=true;
            LastLitAt=FVector(0,0,100000.);
            RefreshClassLights();
            MenuTone(Doors->LastUseWasLight()?5:6);
            return;
        }
        if(Target.Kind==FCampusInteraction::Desk){BeginExam();return;}
        if(Target.Kind!=FCampusInteraction::None)UseNearby();
    }
    else if(UseLeft&&AtDesk()&&RoomNumber()!=INDEX_NONE)UseNearby();
    if(!Books)
    {
        if(Press(EKeys::T)){Activate(8);}
        if(Press(EKeys::G)){Activate(7);}
        if(Press(EKeys::F))Adjust(13,1);
        if(Press(EKeys::B)){Activate(9);}
        if(Press(EKeys::H)){bQuiet=!bQuiet;HintTime=0;}
        if(Press(EKeys::P))Snap();
    }
    if(!bFree&&Press(EKeys::C))Walker->ToggleCrouch();
    if(!bFree&&Press(EKeys::Z))Walker->SetProne(!Walker->IsProne());
    const bool Low=!bFree&&Walker->IsCrouched();
    if(!bFree&&Press(EKeys::SpaceBar)&&!Low&&!Cursed(3))Walker->Jump();
    if(WasInputKeyJustReleased(KeyFor(EKeys::SpaceBar)))Walker->StopJumping();
    float DX=0,DY=0;
    GetInputMouseDelta(DX,DY);
    const float AxisX=float(Held(EKeys::Right))-float(Held(EKeys::Left));
    const float AxisY=float(Held(EKeys::Up))-float(Held(EKeys::Down));
    FRotator Aim=GetControlRotation().GetNormalized();
    const float ZoomRatio=Walker->Lens->FieldOfView/82.f*(Cursed(6)?.4f:1.f);
    Aim.Yaw+=(DX*LookSpeed+AxisX*Dt*93)*ZoomRatio;
    Aim.Pitch=FMath::Clamp(Aim.Pitch+(DY*LookSpeed+AxisY*Dt*75)*ZoomRatio,-86.,86.);
    Aim.Roll=0; SetControlRotation(Aim);
    const float Forward=float(Held(EKeys::W))-float(Held(EKeys::S));
    const float Right=float(Held(EKeys::D))-float(Held(EKeys::A));
    const bool Run=Held(EKeys::LeftShift)&&!Cursed(5);
    if(!bFree)
    {
        Gear->Update(Dt,this,false,bSound,Zoom);
        Gear->MoveCamera(Dt,FVector2D(DX,DY),Right,Run&&Gear->CanSprint(),Low||Walker->IsProne());
    }
    if(bFree||Gear->Selected==0)
    {
        const float TargetFov=Held(EKeys::RightMouseButton)?FMath::Min(Zoom,36.f):Zoom;
        Walker->Lens->SetFieldOfView(FMath::FInterpTo(Walker->Lens->FieldOfView,TargetFov,Dt,12.f));
    }
    Walker->Navigate(Forward*(Cursed(7)?-1.f:1.f),Right*(Cursed(2)?-1.f:1.f),
        float(Held(EKeys::E)||Held(EKeys::SpaceBar))-float(Held(EKeys::Q)||Held(EKeys::LeftControl)),
        Run);
    if(Cursed(1))
    {
        Walker->GetCharacterMovement()->MaxWalkSpeed*=.45f;
        Walker->GetCharacterMovement()->MaxWalkSpeedCrouched*=.45f;
    }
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
    if(Doors&&(Page==ECampusPage::Walk||Page==ECampusPage::Film))Doors->Update(bIsTest?1.f/60.f:Dt);
    if(Page==ECampusPage::Exam)ExamFrame(bIsTest?1.f/60.f:Dt);
    if(Page==ECampusPage::Film && !bIsTest)FrameFilm(Dt);
    else if(bIsTest)TourTick();
    else if(Page==ECampusPage::Storm)StormFrame(Dt);
    else if(bDemo&&Page==ECampusPage::Walk)BookFrame(Dt);
    else if(Page==ECampusPage::Exam)ExamInput();
    else if(Page==ECampusPage::Walk)Explore(Dt);else MenuInput();
    if(Page==ECampusPage::Walk)
    {
        const FVector P=Walker->GetActorLocation();
        if(!bFree)
        {
            if(bInLakeStudy?!InStudyBounds(P):(!CampusPlaces::OnLand(P)||P.Z < -130))
            {
                if(Walker->Gear->IsPhasing())Walker->Gear->ClearVeil();
                Walker->Place(LastGround,GetControlRotation());
                Message(TEXT("已到校园边界"),1.2f);
            }
            else if(Walker->GetCharacterMovement()->IsMovingOnGround()) LastGround=P+FVector(0,0,Walker->BaseAdjustment());
        }
        else
        {
            const FVector Limited(FMath::Clamp(P.X,-18800.,44100.),FMath::Clamp(P.Y,-45100.,29000.),FMath::Clamp(P.Z,18.,23600.));
            if(!P.Equals(Limited)) Walker->SetActorLocation(Limited);
        }
    }
    StreamLoot();
    if(Walker->Gear&&Walker->Gear->bBagDirty)
    {
        Walker->Gear->bBagDirty=false;
        if(!bIsTest&&!bDemo)SaveBook();
    }
    const double FanStart=bIsTest ? FPlatformTime::Seconds() : 0.;
    if(Page==ECampusPage::Walk||Page==ECampusPage::Film)FanTick(Dt);
    else Airflow=0;
    const double SoundStart=bIsTest ? FPlatformTime::Seconds() : 0.;
    AudioTick(Dt);
    if(bIsTest){FanUsec+=(SoundStart-FanStart)*1.e6;AudioUsec+=(FPlatformTime::Seconds()-SoundStart)*1.e6;}
}
