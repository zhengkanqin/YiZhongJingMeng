#include "CampusGuide.h"
#include "CampusPlaces.h"
#include "CampusWalker.h"
#include "Async/Async.h"
#include "Engine/GameViewportClient.h"
#include "HAL/FileManager.h"
#include "IImageWrapperModule.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// The game thread takes one copy of the engine's temporary readback. Compression,
// resizing and disk access run in a worker with no world, actor or texture references.
namespace CampusPhotos
{
    enum class EResult : uint8 { Failed, FullOnly, WithCard };

    static EResult Store(FImage& Full,const FString& File,const FString& Card,bool AlreadySaved)
    {
        if(Full.SizeX<1||Full.SizeY<1)return EResult::Failed;
        if(Full.Format!=ERawImageFormat::BGRA8 || Full.GammaSpace!=EGammaSpace::sRGB)
            Full.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        if(!AlreadySaved && !FImageUtils::SaveImageByExtension(*File,Full))return EResult::Failed;
        if(Card.IsEmpty())return EResult::FullOnly;
        const int Width=FMath::Clamp(Full.SizeX,80,592);
        const int Height=FMath::Clamp(FMath::RoundToInt(double(Width)*Full.SizeY/Full.SizeX),80,896);
        FImage Small;
        FImageCore::ResizeTo(Full,Small,Width,Height,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        auto& FS=IFileManager::Get();
        if(!FS.MakeDirectory(*FPaths::GetPath(Card),true))return EResult::FullOnly;
        // Until the replacement JPEG is complete, browsing can still use the previous card.
        const FString Staging=Card+TEXT(".writing.jpg");
        if(FImageUtils::SaveImageByExtension(*Staging,Small,92)&&FS.Move(*Card,*Staging,true,false,false,true))
            return EResult::WithCard;
        FS.Delete(*Staging,false,false,true);
        return EResult::FullOnly;
    }
}

void ACampusGuide::Snap()
{
    if(!PendingFile.IsEmpty()||FScreenshotRequest::IsScreenshotRequested())return;
    const FString Dir=Folder()/TEXT("Photos");
    if(!IFileManager::Get().MakeDirectory(*Dir,true))
    {
        Message(TEXT("照片目录不可写"));return;
    }
    FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
    const auto Now=FDateTime::Now();
    PendingStamp=CampusPlaces::Nearest(Walker->GetActorLocation(),1550);
    PendingFile=Dir/FString::Printf(TEXT("%s-%03d-%02d.png"),*Now.ToString(TEXT("%Y%m%d-%H%M%S")),Now.GetMillisecond(),PendingStamp+1);
    PendingStart=FPlatformTime::Seconds();
    bPhotoReadback=true;
    // Attach only for this request. The regular screenshot key and QA captures keep
    // their default Unreal handlers, and PIE never keeps stale viewport delegates.
    PhotoHandle=UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,
        [this](int32 X,int32 Y,const TArray<FColor>& Pixels)
        {
            if(X>0&&Y>0&&int64(X)*Y==Pixels.Num())QueuePhoto(FImageView(Pixels.GetData(),X,Y));
        });
    HDRPhotoHandle=UGameViewportClient::OnHDRScreenshotCaptured().AddWeakLambda(this,
        [this](int32 X,int32 Y,const TArray<FLinearColor>& Pixels)
        {
            if(X>0&&Y>0&&int64(X)*Y==Pixels.Num())QueuePhoto(FImageView(Pixels.GetData(),X,Y));
        });
    FScreenshotRequest::RequestScreenshot(PendingFile,false,false);
}

void ACampusGuide::ClearPhotoHandles()
{
    if(PhotoHandle.IsValid())UGameViewportClient::OnScreenshotCaptured().Remove(PhotoHandle);
    if(HDRPhotoHandle.IsValid())UGameViewportClient::OnHDRScreenshotCaptured().Remove(HDRPhotoHandle);
    PhotoHandle.Reset();HDRPhotoHandle.Reset();
}

void ACampusGuide::QueuePhoto(const FImageView& Source)
{
    if(!bPhotoReadback||PendingFile.IsEmpty()||PhotoJob.IsValid())return;
    FImage Image;
    Image.Init(Source);
    FMemory::Memcpy(Image.RawData.GetData(),Source.RawData,Image.RawData.Num());
    const FString Card=PendingStamp>=0?CardPath(PendingStamp):FString();
    PhotoJob=Async(EAsyncExecution::ThreadPool,[File=PendingFile,Card,Full=MoveTemp(Image)]() mutable
    {
        return uint8(CampusPhotos::Store(Full,File,Card,false));
    });
    bPhotoReadback=false;
    PhotoFlash=.18f;
}

void ACampusGuide::UpdatePhoto()
{
    using CampusPhotos::EResult;
    if(PendingFile.IsEmpty())return;
    if(FScreenshotRequest::IsScreenshotRequested()&&!PhotoJob.IsValid())return;
    ClearPhotoHandles();
    if(!PhotoJob.IsValid())
    {
        // UE can be configured to bypass all screenshot delegates.
        if(IFileManager::Get().FileSize(*PendingFile)>0)
        {
            const FString Card=PendingStamp>=0?CardPath(PendingStamp):FString();
            PhotoJob=Async(EAsyncExecution::ThreadPool,[File=PendingFile,Card]()
            {
                FImage Full;
                if(!FImageUtils::LoadImage(*File,Full))return uint8(EResult::FullOnly);
                return uint8(CampusPhotos::Store(Full,File,Card,true));
            });
            PhotoFlash=.18f;
        }
        else if(FPlatformTime::Seconds()-PendingStart>4)
        {
            PendingFile.Reset();
            Message(TEXT("照片未保存，请检查目录权限"));
        }
        bPhotoReadback=false;
        return;
    }
    if(!PhotoJob.IsReady())return;
    const auto Result=EResult(PhotoJob.Consume());
    PendingFile.Reset();
    if(Result==EResult::Failed){Message(TEXT("照片未保存，请检查目录权限"));return;}
    if(PendingStamp<0||Result!=EResult::WithCard)
    {
        Message(PendingStamp<0?TEXT("照片已保存    ·    Esc 查看照片目录"):TEXT("照片已保存，未能生成相册缩略图"));
        return;
    }
    Cards.SetNum(CampusPlaces::Count);
    Cards[PendingStamp]=nullptr;
    const bool New=(StampMask&(1ull<<PendingStamp))==0;
    if(New)StampMask|=1ull<<PendingStamp;
    if(Page==ECampusPage::Album && PageNumber==PendingStamp/CampusPlaces::PerPage)LoadCards();
    Message(New?FString::Printf(TEXT("已收录  ·  %s      %02d / %02d"),CampusPlaces::Stops[PendingStamp].Name,StampCount(),CampusPlaces::Count)
               :TEXT("照片已保存    ·    Esc 查看照片目录"),3.0f);
    if(New&&StampCount()==CampusPlaces::Count)Message(TEXT("校园记忆都收齐了。欢迎常回来。"),5);
    if(New)SaveBook();
}

