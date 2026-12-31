#include "CampusBuildCommandlet.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionTime.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/PostProcessVolume.h"
#include "GameFramework/PlayerStart.h"
#include "MeshDescriptionBuilder.h"
#include "StaticMeshAttributes.h"
#include "PhysicsEngine/BodySetup.h"
#include "Engine/CollisionProfile.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionNormalize.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionPanner.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "FileHelpers.h"
#include "AssetCompilingManager.h"
#include "Editor.h"

namespace CampusBake
{
struct FInput
{
    TUniquePtr<FArchive> Raw;
    explicit FInput(const FString& File):Raw(IFileManager::Get().CreateFileReader(*File)) {}
    int32 Num() { int32 V=0; *Raw << V; return V; }
    FString Text()
    {
        const int32 Size=Num();
        check(Size>=0 && Size<2048);
        TArray<char> String;
        String.SetNumUninitialized(Size+1);
        Raw->Serialize(String.GetData(),Size);
        String[Size]=0;
        return UTF8_TO_TCHAR(String.GetData());
    }
    void Bytes(void* Data,int64 Length){Raw->Serialize(Data,Length);}
};
template<class T> T* Make(const FString& Folder,const FString& Name)
{
    const FString At=TEXT("/Game/Campus/")+Folder+TEXT("/")+Name;
    UPackage* P=CreatePackage(*At);
    P->FullyLoad();
    T* Asset=NewObject<T>(P,*Name,RF_Public|RF_Standalone|RF_Transactional);
    FAssetRegistryModule::AssetCreated(Asset);
    return Asset;
}
void Save(UObject* Asset)
{
    UPackage* P=Asset->GetOutermost();
    P->MarkPackageDirty();
    const FString Path=FPackageName::LongPackageNameToFilename(P->GetName(),FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    FSavePackageArgs Opt;
    Opt.TopLevelFlags=RF_Public|RF_Standalone;
    Opt.SaveFlags=SAVE_NoError;
    if(!UPackage::SavePackage(P,Asset,*Path,Opt))
        UE_LOG(LogTemp,Fatal,TEXT("Cannot write %s"),*Path);
}
UTexture2D* Texture(FInput& IO,const FString& Id,bool Normal)
{
    const int32 W=IO.Num(),H=IO.Num();
    check(W>0 && H>0 && W<=8192 && H<=8192);
    TArray<uint8> Bytes; Bytes.SetNumUninitialized(W*H*4);
    IO.Bytes(Bytes.GetData(),Bytes.Num());
    UTexture2D* T=Make<UTexture2D>(TEXT("Textures"),TEXT("T_")+Id+(Normal?TEXT("_N"):TEXT("_D")));
    T->Source.Init(W,H,1,1,TSF_BGRA8,Bytes.GetData());
    T->SRGB=!Normal;
    T->CompressionSettings=Normal?TC_Normalmap:TC_Default;
    T->LODGroup=Normal?TEXTUREGROUP_WorldNormalMap:TEXTUREGROUP_World;
    if(Id.StartsWith(TEXT("print_"))||Id==TEXT("Board")||Id==TEXT("Spray"))
    {
        T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;
        T->CompressionSettings=TC_BC7;
        T->MipGenSettings=TMGS_Sharpen2;
        T->PowerOfTwoMode=ETexturePowerOfTwoSetting::StretchToPowerOfTwo;
    }
    T->PostEditChange();
    Save(T);
    return T;
}
template<class T> T* Node(UMaterial* M,int X,int Y)
{
    auto* E=NewObject<T>(M);
    E->MaterialExpressionEditorX=X; E->MaterialExpressionEditorY=Y;
    M->GetExpressionCollection().AddExpression(E);
    return E;
}
UMaterial* MakeMaterial(FInput& IO)
{
    const FString Key=IO.Text();
    const int32 Textures=IO.Num();
    UE_LOG(LogTemp,Display,TEXT("Creating material %s"),*Key);
    UTexture2D* Color=Textures>0 ? Texture(IO,Key,false):nullptr;
    UTexture2D* Normal=Textures>1 ? Texture(IO,Key,true):nullptr;
    UMaterial* Mat=Make<UMaterial>(TEXT("Materials"),TEXT("M_")+Key);
    Mat->PreEditChange(nullptr);
    Mat->TwoSided=true;Mat->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes,true);
    Mat->SetShadingModel(MSM_DefaultLit);
    auto* MD=Mat->GetEditorOnlyData();
    auto Float=[Mat](float Val,int X,int Y)
    {
        auto* N=Node<UMaterialExpressionConstant>(Mat,X,Y);
        N->R=Val;return N;
    };
    auto Scale=[Mat](UMaterialExpression* A,UMaterialExpression* B,int X,int Y)
    {
        auto* N=Node<UMaterialExpressionMultiply>(Mat,X,Y);
        N->A.Connect(0,A);N->B.Connect(0,B);return N;
    };
    auto Factor=[Mat](FName Name,float Def,int X,int Y)
    {
        auto* Param=Node<UMaterialExpressionScalarParameter>(Mat,X,Y);
        Param->ParameterName=Name;
        Param->DefaultValue=Def;
        Param->UpdateParameterGuid(true,true);return Param;
    };
    auto* Tint=Node<UMaterialExpressionVertexColor>(Mat,-900,-360);
    UMaterialExpression* Albedo=Tint;
    UMaterialExpressionTextureSample* Diffuse=nullptr;
    if(Color)
    {
        auto* Tex=Node<UMaterialExpressionTextureSample>(Mat,-930,-160);
        Diffuse=Tex;Tex->Texture=Color;Tex->SamplerType=SAMPLERTYPE_Color;
        Albedo=Scale(Tint,Tex,-590,-250);
    }
    if(Normal)
    {
        auto* Tex=Node<UMaterialExpressionTextureSample>(Mat,-700,490);
        Tex->Texture=Normal;Tex->SamplerType=SAMPLERTYPE_Normal;
        if(Key==TEXT("lake"))
        {
            auto* Flow=Node<UMaterialExpressionPanner>(Mat,-930,510);
            Flow->SpeedX=.014f;Flow->SpeedY=.009f;
            Tex->Coordinates.Connect(0,Flow);
        }
        if(Key==TEXT("lake"))
        {
            auto* Other=Node<UMaterialExpressionTextureSample>(Mat,-715,890);
            Other->Texture=Normal;Other->SamplerType=SAMPLERTYPE_Normal;
            auto* UV=Node<UMaterialExpressionTextureCoordinate>(Mat,-1250,890);
            UV->UTiling=1.82f;UV->VTiling=1.32f;
            auto* Flow=Node<UMaterialExpressionPanner>(Mat,-967,885);
            Flow->SpeedX=-.011f;Flow->SpeedY=.014f;
            Flow->Coordinate.Connect(0,UV);
            Other->Coordinates.Connect(0,Flow);
            auto* Sum=Node<UMaterialExpressionAdd>(Mat,-458,580);
            Sum->A.Connect(0,Tex);Sum->B.Connect(0,Other);
            auto* N=Node<UMaterialExpressionNormalize>(Mat,-260,580);
            N->VectorInput.Connect(0,Sum);
            MD->Normal.Connect(0,N);
        }
        else MD->Normal.Connect(0,Tex);
    }
    float Gloss=.71f,Metal=0.f;
    if(Key==TEXT("Metal")) {Gloss=.31f;Metal=.56f;}
    if(Key==TEXT("Enamel")) Gloss=.36f;
    if(Key==TEXT("Glazing")) {Gloss=.20f;Metal=.5f;}
    if(Key==TEXT("wood")) Gloss=.48f;
    if(Key==TEXT("terrazzo")) Gloss=.35f;
    if(Key==TEXT("marble")||Key==TEXT("vein")) Gloss=.46f;
    if(Key==TEXT("lake")) {Gloss=.22f;Metal=.41f;}
    if(Key==TEXT("Bark") || Key==TEXT("Linen")) Gloss=.895f;
    if(Key==TEXT("DiningTile")) Gloss=.30f;
    if(Key==TEXT("EveningGlass"))
    {
        Gloss=.25f; Metal=.35f;
        auto* Warm=Node<UMaterialExpressionConstant3Vector>(Mat,-860,240);
        Warm->Constant=FLinearColor(1.f,.66f,.29f);
        MD->EmissiveColor.Connect(0,Scale(Warm,Factor(TEXT("Evening"),0.f,-550,103),-300,218));
    }
    if(Key==TEXT("OutsideBulbs")||Key==TEXT("Lanterns"))
    {
        MD->EmissiveColor.Connect(0,Scale(Albedo,Factor(TEXT("Evening"),.04f,-580,100),-287,206));
    }
    if(Key==TEXT("Clear"))
    {
        Mat->BlendMode=BLEND_Translucent;
        Mat->TranslucencyLightingMode=TLM_Surface;
        MD->Opacity.Connect(0,Float(.072f,-300,275));Gloss=.12f;
    }
    if(Key==TEXT("leaf")||Key==TEXT("Spray"))
    {
        Mat->SetShadingModel(MSM_TwoSidedFoliage);
        MD->SubsurfaceColor.Connect(0,Scale(Albedo,Float(.45f,-640,165),-315,320));
    }
    if(Key==TEXT("Spray"))
    {
        Mat->BlendMode=BLEND_Masked;
        Mat->OpacityMaskClipValue=.335f;
        MD->OpacityMask.Connect(4,Diffuse);
        Gloss=.78f;
    }
    if(Key==TEXT("Spray")||Key==TEXT("FlagCloth"))
    {
        const bool Tree=Key==TEXT("Spray");
        auto* Clock=Node<UMaterialExpressionTime>(Mat,-1110,960);
        auto* Position=Node<UMaterialExpressionWorldPosition>(Mat,-1110,1100);
        Position->WorldPositionShaderOffset=WPT_ExcludeAllShaderOffsets;
        auto* F=Node<UMaterialExpressionCustom>(Mat,-645,1000);
        F->OutputType=CMOT_Float3;
        F->Inputs.SetNum(2);
        F->Inputs[0].InputName=TEXT("TimeNow");
        F->Inputs[0].Input.Connect(0,Clock);
        F->Inputs[1].InputName=TEXT("Here");
        F->Inputs[1].Input.Connect(0,Position);
        F->Description=Tree?TEXT("林梢微风"):TEXT("旗面起伏");
        if(Tree)
            F->Code=TEXT("float p=Here.x*0.009+Here.y*0.005+Here.z*0.007; float b=sin(p+TimeNow*1.43); float q=sin(p*2.83-TimeNow*3.14); return float3(1.4*b+0.62*q,1.07*b-0.23*q,0.45*q);");
        else
            F->Code=TEXT("float u=saturate((Here.y-6.4)/366.0); float t=TimeNow*3.17; return float3((sin(u*8.4-t+Here.z*.006)*19.+sin(u*15.-t*1.58)*4.)*u,-4.*u*cos(t),u*sin(u*8.-t)*6.);");
        MD->WorldPositionOffset.Connect(0,F);
    }
    if(Key==TEXT("Board"))
    {
        MD->EmissiveColor.Connect(0,Scale(Albedo,Factor(TEXT("Glow"),1.67f,-610,130),-290,190));
        Albedo=Scale(Albedo,Factor(TEXT("Power"),.15f,-470,-350),-300,-350);
        Gloss=.48f;
    }
    if(Key==TEXT("Lamps")||Key.StartsWith(TEXT("print_lcd")))
    {
        const bool IsLamp=Key==TEXT("Lamps");
        auto* Amount=Factor(TEXT("Glow"),IsLamp?2.8f:.14f,-600,130);
        MD->EmissiveColor.Connect(0,Scale(Albedo,Amount,-280,240));
        if(!IsLamp)Albedo=Scale(Albedo,Factor(TEXT("Power"),.045f,-640,-430),-300,-350);
    }
    MD->BaseColor.Connect(0,Albedo);
    MD->Roughness.Connect(0,Factor(TEXT("Roughness"),Gloss,-305,-55));
    MD->Metallic.Connect(0,Float(Metal,-300,90));
    Mat->PostEditChange();
    Save(Mat);
    return Mat;
}
struct FVertex {float X,Y,Z,NX,NY,NZ,U,V,R,G,B;};
static_assert(sizeof(FVertex)==44);
struct FChunk
{
    FString Name,Label;
    int32 Collision=0,Visual=0;
    UStaticMesh* Mesh=nullptr;
    TArray<FTransform> Places;
};
FChunk ReadMesh(FInput& IO,const TArray<UMaterial*>& Materials,bool LoadOnly,const TArray<FString>& Only,bool bProp=false)
{
    FChunk C;C.Name=IO.Text();C.Label=IO.Text();C.Collision=IO.Num();C.Visual=IO.Num();
    const int32 N=IO.Num();
    C.Places.Reserve(N);
    for(int32 i=0;i<N;i++)
    {
        float V[7];IO.Bytes(V,sizeof(V));
        C.Places.Emplace(FRotator(0,V[3],0),FVector(V[0],V[1],V[2]),FVector(V[4],V[5],V[6]));
    }
    const int32 NumSections=IO.Num();
    if(LoadOnly || (!Only.IsEmpty() && !Only.Contains(C.Name)))
    {
        for(int32 k=0;k<NumSections;k++)
        {
            IO.Num();const int32 NV=IO.Num(),NF=IO.Num();
            IO.Raw->Seek(IO.Raw->Tell()+int64(NV)*sizeof(FVertex)+int64(NF)*12);
        }
        C.Mesh=LoadObject<UStaticMesh>(nullptr,*(TEXT("/Game/Campus/Mesh/SM_")+C.Name+TEXT(".SM_")+C.Name));
        check(C.Mesh);
        return C;
    }
    auto* Mesh=Make<UStaticMesh>(bProp?TEXT("Props"):TEXT("Mesh"),TEXT("SM_")+C.Name);C.Mesh=Mesh;
    FMeshDescription Description;
    FStaticMeshAttributes Attr(Description);
    Attr.Register();
    FMeshDescriptionBuilder B;
    B.SetMeshDescription(&Description);
    B.SetNumUVLayers(1);
    B.SuspendMeshDescriptionIndexing();
    for(int32 k=0;k<NumSections;k++)
    {
        int32 MatIndex=IO.Num();
        UMaterial* M=Materials[MatIndex];
        FName Slot=M->GetFName();
        Mesh->GetStaticMaterials().Emplace(M,Slot,Slot);
        FMeshSectionInfo Sec(k);Sec.bEnableCollision=C.Collision==1;
        Sec.bCastShadow=!(M->GetName()==TEXT("M_Clear"));
        Mesh->GetSectionInfoMap().Set(0,k,Sec);
        Mesh->GetOriginalSectionInfoMap().Set(0,k,Sec);
        const FPolygonGroupID Poly=B.AppendPolygonGroup(Slot);
        const int32 NV=IO.Num(),NF=IO.Num();
        check(NV>0 && NV<1000000 && NF>0 && NF<1000000);
        TArray<FVertex> V; V.SetNumUninitialized(NV);
        TArray<int32> Id;Id.SetNumUninitialized(NF*3);
        IO.Bytes(V.GetData(),NV*sizeof(FVertex));IO.Bytes(Id.GetData(),NF*3*4);
        TArray<FVertexID> Points; Points.Reserve(NV);
        TArray<FUVID> UV;UV.Reserve(NV);
        B.ReserveNewVertices(NV);B.ReserveNewUVs(NV,0);
        auto Pos=[](const FVertex& P){return FVector(P.X,P.Y,P.Z);};
        for(const FVertex& P:V)
        {
            Points.Add(B.AppendVertex(Pos(P)));
            UV.Add(B.AppendUV(FVector2D(P.U,P.V),0));
        }
        for(int32 i=0;i<NF*3;i+=3)
        {
            int32* Ix=&Id[i];
            const FVertex& A=V[Ix[0]];const FVertex& D=V[Ix[1]];const FVertex& E=V[Ix[2]];
            FVector E1=Pos(D)-Pos(A),E2=Pos(E)-Pos(A);
            const double Cross=(D.U-A.U)*(E.V-A.V)-(E.U-A.U)*(D.V-A.V);
            const FVector Tu=(E1*(E.V-A.V)-E2*(D.V-A.V))*(Cross>=0?1.:-1.);
            FVertexInstanceID II[3];
            for(int32 j=0;j<3;j++)
            {
                const auto& P=V[Ix[j]];
                auto Instance=B.AppendInstance(Points[Ix[j]]);
                II[j]=Instance;
                const FVector Normal=FVector(P.NX,P.NY,P.NZ).GetSafeNormal(1e-8,FVector::UpVector);
                FVector Tangent=(Tu-Normal*FVector::DotProduct(Tu,Normal)).GetSafeNormal();
                if(Tangent.IsNearlyZero())
                    Tangent=FVector::CrossProduct(FMath::Abs(Normal.Z)>.9?FVector::ForwardVector:FVector::UpVector,Normal).GetSafeNormal();
                B.SetInstanceTangentSpace(Instance,Normal,Tangent,Cross>0?-1.f:1.f);
                B.SetInstanceColor(Instance,FVector4f(P.R,P.G,P.B,1));
            }
            auto Tri=B.AppendTriangle(II[0],II[1],II[2],Poly);
            B.AppendUVTriangle(Tri,UV[Ix[0]],UV[Ix[1]],UV[Ix[2]],0);
        }
    }
    B.ResumeMeshDescriptionIndexing();
    auto& Source=Mesh->AddSourceModel();
    auto& S=Source.BuildSettings;
    S.bRecomputeNormals=false;S.bRecomputeTangents=false;S.bUseMikkTSpace=false;
    S.bRemoveDegenerates=true;S.bGenerateLightmapUVs=false;S.bUseFullPrecisionUVs=true;
    S.bGenerateDistanceFieldAsIfTwoSided=false;
    S.DistanceFieldResolutionScale=(C.Visual==2||C.Visual==4||C.Visual==5||C.Visual==6||C.Visual==7||C.Name==TEXT("Ground")||C.Name==TEXT("Perimeter"))?0.f:1.f;
    S.MaxLumenMeshCards=(C.Visual==2||C.Visual==5||C.Visual==6||C.Visual==7)?0:24;
    Mesh->SetLightMapCoordinateIndex(0);
    Mesh->CreateMeshDescription(0,MoveTemp(Description)); Mesh->CommitMeshDescription(0);
    Mesh->CreateBodySetup();
    auto* BS=Mesh->GetBodySetup();
    BS->bDoubleSidedGeometry=true;
    BS->CollisionTraceFlag=C.Collision==1?CTF_UseComplexAsSimple:CTF_UseSimpleAsComplex;
    if(C.Collision==2)
    {
        FKBoxElem Base(40.f,40.f,312.f);
        Base.Center=FVector(0,0,156.f);
        BS->AggGeom.BoxElems.Add(Base);
    }
    BS->InvalidatePhysicsData();
    Mesh->Build(false);
    UE_LOG(LogTemp,Display,TEXT("Built %s with %d instances"),*C.Name,N);
    Save(Mesh);
    return C;
}
#include "DreamProps.inl"

void Place(UWorld* World,const FChunk& C)
{
    if(C.Places.IsEmpty())return;
    if(C.Visual==5)
    {
        int Number=0;
        for(auto& Transform:C.Places)
        {
            auto* Fan=World->SpawnActor<AStaticMeshActor>();
            auto* Part=Fan->GetStaticMeshComponent();
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetStaticMesh(C.Mesh);
            Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCullDistance(5200.f);
            Part->SetCastShadow(false);
            Fan->SetActorTransform(Transform);
            Fan->Tags.Add(TEXT("FanRotor"));
            Fan->SetActorLabel(C.Label+FString::Printf(TEXT(" %02d"),++Number));
            Fan->SetFolderPath(TEXT("Campus/Interiors/Fans"));
        }
        return;
    }
    AActor* Item=nullptr;
    UStaticMeshComponent* Comp=nullptr;
    if(C.Places.Num()==1)
    {
        auto* Act=World->SpawnActor<AStaticMeshActor>();Item=Act;
        Comp=Act->GetStaticMeshComponent();
        Comp->SetMobility(EComponentMobility::Movable);
        Comp->SetStaticMesh(C.Mesh);
        Act->SetActorTransform(C.Places[0]);
        Comp->SetMobility(EComponentMobility::Static);
    }
    else
    {
        Item=World->SpawnActor<AActor>();
        auto* Inst=NewObject<UHierarchicalInstancedStaticMeshComponent>(Item,TEXT("CampusInstances"),RF_Transactional);
        Item->SetRootComponent(Inst);Item->AddInstanceComponent(Inst);
        Comp=Inst;Inst->SetMobility(EComponentMobility::Static);
        Inst->SetStaticMesh(C.Mesh);
        Inst->RegisterComponent();
        Inst->AddInstances(C.Places,false,false,false);
        if(C.Visual==2)Inst->SetCullDistances(11000,16600);
        if(C.Visual==6)Inst->SetCullDistances(4650,5800);
        if(C.Visual==7)Inst->SetCullDistances(2310,3100);
    }
    Comp->SetCollisionProfileName(C.Collision?UCollisionProfile::BlockAll_ProfileName:UCollisionProfile::NoCollision_ProfileName);
    Comp->SetGenerateOverlapEvents(false);
    if(C.Visual==4)Comp->SetCastShadow(false);
    if(C.Visual==2||C.Visual>=6)Comp->bAffectDistanceFieldLighting=false;
    Item->SetActorLabel(C.Label);
    Item->Tags.Add(FName(*C.Name));
    FString Group=TEXT("Campus/Architecture");
    if(C.Visual==3||C.Visual>=6)Group=TEXT("Campus/Interiors");
    if(C.Visual==1||C.Visual==2)Group=TEXT("Campus/Trees");
    if(C.Visual==4)Group=TEXT("Campus/Horizon");
    if(C.Name==TEXT("Ground")||C.Name==TEXT("Perimeter")||C.Name==TEXT("Lake")||C.Name==TEXT("Plaza"))Group=TEXT("Campus/Landscape");
    Item->SetFolderPath(FName(*Group));
}
void Lighting(UWorld* World)
{
    auto Env=[](AActor* A,const TCHAR* Name)
    {
        A->SetActorLabel(Name); A->SetFolderPath(TEXT("Campus/Daylight"));
    };
    auto* Sky=World->SpawnActor<ASkyAtmosphere>();
    Env(Sky,TEXT("天空 · 大气散射"));
    auto* Cloud=World->SpawnActor<AVolumetricCloud>();
    if(auto* Layer=Cloud->FindComponentByClass<UVolumetricCloudComponent>())
    {
        auto* CloudMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"));
        if(CloudMat)Layer->SetMaterial(CloudMat);
        Layer->SetLayerBottomAltitude(3.4f);
        Layer->SetLayerHeight(6.8f);
        Layer->SetViewSampleCountScale(.72f);
        Layer->SetReflectionViewSampleCountScale(.4f);
        Layer->SetShadowViewSampleCountScale(.5f);
        Layer->SetShadowReflectionViewSampleCountScale(.35f);
        Layer->SetSkyLightCloudBottomOcclusion(.22f);
    }
    Env(Cloud,TEXT("云层 · 风过校园"));
    auto* Sun=World->SpawnActor<ADirectionalLight>();
    auto* Main=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    Main->SetMobility(EComponentMobility::Movable);
    Sun->SetActorLocationAndRotation(FVector(2000,0,5800),FRotator(-27.3,54,0));
    Main->SetAtmosphereSunLight(true);Main->SetLightSourceAngle(1.35f);
    Main->SetIntensity(12.f);Main->SetLightColor(FLinearColor(1.f,.818f,.59f));
    Env(Sun,TEXT("日光 · 斜阳"));
    auto* Bounce=World->SpawnActor<ASkyLight>();
    auto* Ambient=Bounce->GetLightComponent();
    Ambient->SetMobility(EComponentMobility::Movable);
    Ambient->SetRealTimeCapture(true);
    Ambient->SetIntensity(1.46f);
    Bounce->SetActorLocation(FVector(400,0,4100));
    Env(Bounce,TEXT("天光 · 实时捕获"));
    auto* Fog=World->SpawnActor<AExponentialHeightFog>();
    auto* Haze=Fog->GetComponent();
    Haze->SetFogDensity(.011f);
    Haze->SetFogHeightFalloff(.20f);
    Haze->SetStartDistance(4200);
    Haze->SetFogMaxOpacity(.7f);
    Haze->SetFogInscatteringColor(FLinearColor(.47f,.625f,.79f));
    Env(Fog,TEXT("远景 · 晴空薄雾"));
    auto* Post=World->SpawnActor<APostProcessVolume>();
    Post->bUnbound=true;
    auto& S=Post->Settings;
    S.bOverride_AutoExposureMinBrightness=true; S.AutoExposureMinBrightness=-1.25;
    S.bOverride_AutoExposureMaxBrightness=true; S.AutoExposureMaxBrightness=3.35f;
    S.bOverride_AutoExposureBias=true; S.AutoExposureBias=.36f;
    S.bOverride_AutoExposureSpeedUp=true; S.AutoExposureSpeedUp=5.f;
    S.bOverride_AutoExposureSpeedDown=true; S.AutoExposureSpeedDown=3.f;
    S.bOverride_VignetteIntensity=true; S.VignetteIntensity=.23f;
    S.bOverride_MotionBlurAmount=true; S.MotionBlurAmount=0;
    S.bOverride_BloomIntensity=true; S.BloomIntensity=.24f;
    S.bOverride_ColorSaturation=true; S.ColorSaturation=FVector4(1,1,1,1.06f);
    S.bOverride_ColorContrast=true; S.ColorContrast=FVector4(1,1,1,1.025f);
    Env(Post,TEXT("镜头 · 室内外适应"));
    auto AddFill=[World](double X,double Y,double Z,float Lumens,float Radius,const FString& Tag)
    {
        auto* Light=World->SpawnActor<APointLight>();
        auto* Point=CastChecked<UPointLightComponent>(Light->GetLightComponent());
        Point->SetMobility(EComponentMobility::Movable);
        Point->SetCastShadows(false);
        Point->SetIntensityUnits(ELightUnits::Lumens);
        Point->SetIntensity(Lumens);
        Point->SetAttenuationRadius(Radius);
        Point->SetLightColor(FLinearColor(1.f,.94f,.8f));
        Point->SetSourceRadius(64);
        Light->SetActorLocation(FVector(Y*100,X*100,Z*100));
        Light->Tags.Add(FName(*Tag));
        Light->SetActorLabel(TEXT("室内柔光 · ")+Tag);
        Light->SetFolderPath(TEXT("Campus/InteriorLights"));
    };
    // Reuse four light pairs. Runtime assigns one pair to each of the nearest rooms.
    for(auto R:{FVector2D(-60.35,81.76),FVector2D(57.25,81.76),FVector2D(-59.95,221.),FVector2D(25.58,187.58)})
        for(float V:{3.1f,9.1f}) AddFill(R.X,R.Y+V,3.02,59.f,650,TEXT("ClassLight"));
    for(double Y:{183.6,191.,198.4})AddFill(0,Y,4.44,68.f,495,TEXT("HallLight"));
    for(double X:{-236.,-278.,-322.}) for(double Y:{190.4,260.8})
        AddFill(X+5.1,Y+15.54,2.99,66.f,540,TEXT("DormLight"));
    for(double X:{-178.,-169.5,-161.})for(double Y:{251.,261.})AddFill(X,Y,3.24,74.f,750,TEXT("HallLight"));
    for(double X:{-185.,-174.,-163.,-153.})for(double Y:{251.,263.,273.})AddFill(X,Y,7.78,67.f,781,TEXT("HallLight"));
    for(double X:{-7.,7.})for(double Y:{186.,196.})AddFill(X,Y,4.296,74.f,612,TEXT("HallLight"));
    // The new tower is enclosed on six floors. Small-radius fill avoids bright spill between levels.
    for(int F=0;F<6;++F)
    {
        const double Z=1.08+4.1*F;
        for(double Direction:{-1.,1.})
        {
            AddFill(Direction*15.41,185.,Z+3.08,76.f,470,TEXT("HallLight"));
            if(F<5)AddFill(Direction*15.41,197.36,Z+4.78,56.f,496,TEXT("HallLight"));
            if(F>0)
            {
                AddFill(Direction*5.43,184.86,Z+3.04,54.f,491,TEXT("HallLight"));
                for(double V:{190.27,196.97})AddFill(Direction*5.43,V,Z+3.17,89.f,614,TEXT("HallLight"));
            }
        }
    }
    for(double X:{92.,101.,111.,118.})for(double Y:{-32.,-39.})AddFill(X,Y,5.676,162.f,902,TEXT("HallLight"));
    for(double X:{105.7,114.75,123.8})for(double Y:{-20.,-9.,1.8})AddFill(X,Y,6.476,264.f,1008,TEXT("HallLight"));
    for(double X:{-118.,-102.,-86.})for(double Y:{-35.,-24.,-14.})AddFill(X,Y,7.09,236.f,1235,TEXT("HallLight"));
    auto WarmPoint=[World](double East,double North,double Z,float Flux,float Radius, FLinearColor LightColor)
    {
        auto* L=World->SpawnActor<APointLight>();
        auto* P=CastChecked<UPointLightComponent>(L->GetLightComponent());
        P->SetMobility(EComponentMobility::Movable);
        P->SetIntensityUnits(ELightUnits::Lumens);
        P->SetIntensity(Flux);P->SetLightColor(LightColor);
        P->SetCastShadows(false);P->SetAttenuationRadius(Radius);
        P->SetSourceRadius(34);P->SetVisibility(false);
        L->SetActorLocation(FVector(North*100,East*100,Z*100));
        L->Tags.Add(TEXT("DuskLight"));
        L->SetActorLabel(TEXT("夜色 · 灯池"));
        L->SetFolderPath(TEXT("Campus/Daylight/Dusk"));
    };
    for(double Side:{-1.,1.})
    {
        for(int I=0;I<9;++I)WarmPoint(20*Side,37+I*13.84-(I==3?2.9:0),5.89,306,1070,FLinearColor(1.f,.72f,.40f));
        WarmPoint(Side*7.95,-.18,6.97,157,790,FLinearColor(1.f,.316f,.12f));
        WarmPoint(Side*4.79,-1.54,11.25,115,650,FLinearColor(1.f,.78f,.47f));
        WarmPoint(Side*4.05,27.5,.82,23,545,FLinearColor(1.f,.74f,.43f));
        WarmPoint(Side*7.2,176.34,7.5,194,1090,FLinearColor(1.f,.73f,.4f));
        WarmPoint(Side*2.48,32.2,1.45,7.5f,465,FLinearColor(.95f,.89f,.76f));
        WarmPoint(Side*3.72,204.16,4.18,105,670,FLinearColor(1.f,.77f,.52f));
    }
    auto* Start=World->SpawnActor<APlayerStart>(FVector(-3380,0,105),FRotator(0,0,0));
    Start->SetActorLabel(TEXT("漫游起点 · 校门"));
}
}
UCampusBuildCommandlet::UCampusBuildCommandlet()
{
    IsClient=false;IsEditor=true;IsServer=false;
    ShowErrorCount=true;LogToConsole=true;
}
int32 UCampusBuildCommandlet::Main(const FString& Params)
{
    using namespace CampusBake;
    FString File;
    if(FParse::Value(*Params,TEXT("DreamProps="),File))return MakeProps(File);
    // Menu textures are separate from the map. Reimport UI without touching the album or geometry.
    const bool bMenu=FParse::Value(*Params,TEXT("MenuArt="),File);
    if (bMenu || FParse::Value(*Params,TEXT("Album="),File))
    {
        const TCHAR* Names[]={TEXT("T_NightGate"),TEXT("T_DreamTitle"),TEXT("T_Ink")};
        for(int32 Entry=0;Entry<(bMenu ? UE_ARRAY_COUNT(Names) : 1);++Entry)
        {
            const FString SourcePath=bMenu ? FPaths::Combine(File,FString(Names[Entry])+TEXT(".bin")) : File;
            FInput Pixels(SourcePath);
            if(!Pixels.Raw)return 6;
            const int W=Pixels.Num(),H=Pixels.Num();
            if(W<2||H<2||W>4096||H>4096||Pixels.Raw->TotalSize()!=8+W*H*4)return 7;
            TArray<uint8> BGRA;
            BGRA.SetNumUninitialized(W*H*4);
            Pixels.Bytes(BGRA.GetData(),BGRA.Num());
            UTexture2D* T=Make<UTexture2D>(TEXT("UI"),bMenu ? Names[Entry] : TEXT("T_Album"));
            T->Source.Init(W,H,1,1,TSF_BGRA8,BGRA.GetData());
            T->SRGB=true; T->NeverStream=true;
            T->LODGroup=TEXTUREGROUP_UI;
            T->CompressionSettings=TC_EditorIcon;
            T->MipGenSettings=TMGS_NoMipmaps;
            T->Filter=TF_Bilinear;
            T->AddressX=TA_Clamp; T->AddressY=TA_Clamp;
            T->PostEditChange();
            FAssetCompilingManager::Get().FinishAllCompilation();
            Save(T);
            UE_LOG(LogTemp,Display,TEXT("CAMPUS_UI_SAVED=%s %d x %d"),*T->GetName(),W,H);
        }
        return 0;
    }
    if(!FParse::Value(*Params,TEXT("CampusData="),File))
        File=FPaths::Combine(FPlatformMisc::GetEnvironmentVariable(TEXT("campus_build")),TEXT("Export/campus.bin"));
    FInput Input(File);
    if(!Input.Raw||Input.Num()!=0x4a5a4303){UE_LOG(LogTemp,Error,TEXT("Check campus data %s"),*File);return 2;}
    const bool MapOnly=FParse::Param(*Params,TEXT("MapOnly"));
    // With -Only=Name+OtherName, regenerate changed geometry against the existing material library.
    FString Filter; TArray<FString> Only;
    if(FParse::Value(*Params,TEXT("Only="),Filter)) Filter.ParseIntoArray(Only,TEXT("+"),true);
    UWorld* World=UEditorLoadingAndSavingUtils::NewBlankMap(false);
    if(!World)return 3;
    const int32 NM=Input.Num();
    TArray<UMaterial*> Materials;
    for(int32 i=0;i<NM;++i)
    {
        if(MapOnly||!Only.IsEmpty())
        {
            const FString Id=Input.Text();
            if(!MapOnly)
            {
                UMaterial* Material=LoadObject<UMaterial>(nullptr,*(TEXT("/Game/Campus/Materials/M_")+Id+TEXT(".M_")+Id));
                if(!Material)return 8;
                Materials.Add(Material);
            }
            int32 Images=Input.Num();
            for(int j=0;j<Images;j++)
            {
                int32 W=Input.Num(),H=Input.Num();
                Input.Raw->Seek(Input.Raw->Tell()+int64(W)*H*4);
            }
        }
        else {Materials.Add(MakeMaterial(Input));}
    }
    const int32 Count=Input.Num();
    for(int32 j=0;j<Count;++j)Place(World,ReadMesh(Input,Materials,MapOnly,Only));
    if(Input.Raw->Tell()!=Input.Raw->TotalSize()||Input.Raw->IsError())return 4;
    Lighting(World);
    FAssetCompilingManager::Get().FinishAllCompilation();
    const bool Ok=UEditorLoadingAndSavingUtils::SaveMap(World,TEXT("/Game/Maps/Campus"));
    UE_LOG(LogTemp,Display,TEXT("CAMPUS_MAP_SAVED=%d groups=%d surfaces=%d"),int(Ok),Count,NM);
    return Ok?0:5;
}
