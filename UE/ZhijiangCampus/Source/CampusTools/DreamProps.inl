// Small props are built independently of the campus. No level or existing asset is resaved.
UMaterial* PropMaterial(const FString& Key,FInput& Input)
{
    auto* M=Make<UMaterial>(TEXT("Props"),TEXT("M_")+Key);
    M->PreEditChange(nullptr);
    auto* D=M->GetEditorOnlyData();
    const int32 Flags=Input.Num(); // bit 0 unlit, 1 alpha blend, 2 additive, 3 masked
    M->TwoSided=true;
    M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes,true);
    M->SetShadingModel((Flags&1)?MSM_Unlit:MSM_DefaultLit);
    if(Flags&2)M->BlendMode=BLEND_Translucent;
    // Dense smoke scatters incident light from every direction. A surface
    // normal on the moving envelope must not make it look like a shiny ball.
    const bool Smoke=Key==TEXT("Vapour");
    if(Smoke)M->TranslucencyLightingMode=TLM_VolumetricNonDirectional;
    if(Flags&4)M->BlendMode=BLEND_Additive;
    if(Flags&8){M->BlendMode=BLEND_Masked;M->OpacityMaskClipValue=.39f;}
    if(Flags&6)M->bDisableDepthTest=false;
    auto* Tint=Node<UMaterialExpressionVertexColor>(M,-1230,-150);
    auto* UV=Node<UMaterialExpressionTextureCoordinate>(M,-1230,-360);
    auto* Clock=Node<UMaterialExpressionTime>(M,-1230,40);
    auto Param=[M](FName Name,float V,int Y)
    {
        auto* F=Node<UMaterialExpressionScalarParameter>(M,-1230,Y);
        F->ParameterName=Name;
        F->DefaultValue=V;
        F->UpdateParameterGuid(true,true);
        return F;
    };
    auto* Amount=Param(TEXT("Strength"),1.f,210);
    auto* Age=Param(TEXT("Age"),0.f,409);
    auto* P=Node<UMaterialExpressionVectorParameter>(M,-1230,611);
    P->ParameterName=TEXT("Dye");
    P->DefaultValue=FLinearColor::White;
    P->UpdateParameterGuid(true,true);
    auto* Camera=Node<UMaterialExpressionCameraVectorWS>(M,-1230,850);
    auto* N=Node<UMaterialExpressionVertexNormalWS>(M,-1230,990);
    const int32 Maps=Input.Num();
    UMaterialExpressionTextureSample* Grain=nullptr;
    if(Maps>0)
    {
        Grain=Node<UMaterialExpressionTextureSample>(M,-995,-720);
        Grain->Texture=Texture(Input,TEXT("FP_")+Key,false);
        Grain->SamplerType=SAMPLERTYPE_Color;
    }
    if(Maps>1)
    {
        auto* Normal=Node<UMaterialExpressionTextureSample>(M,-485,1580);
        Normal->Texture=Texture(Input,TEXT("FP_")+Key,true);
        Normal->SamplerType=SAMPLERTYPE_Normal;
        D->Normal.Connect(0,Normal);
    }
    if(Key==TEXT("ExamPage"))
    {
        auto* Page=Node<UMaterialExpressionTextureSampleParameter2D>(M,-940,-1440);
        Page->Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
        check(Page->Texture);
        Page->SamplerType=SAMPLERTYPE_Color;
        Page->ParameterName=TEXT("PrintedPage");
        Page->UpdateParameterGuid(true,true);
        Grain=Page;
    }
    auto Channel=[&](int Id,bool Scalar)
    {
        const int32 Length=Input.Num();
        check(Length>=0 && Length<=32768);
        if(!Length)return static_cast<UMaterialExpressionCustom*>(nullptr);
        TArray<char> Buffer;Buffer.SetNumZeroed(Length+1);
        Input.Bytes(Buffer.GetData(),Length);
        auto* F=Node<UMaterialExpressionCustom>(M,-580,-800+Id*530);
        F->OutputType=Scalar?CMOT_Float1:CMOT_Float3;
        F->Description=Key+FString::FromInt(Id);
        F->Code=UTF8_TO_TCHAR(Buffer.GetData());
        F->Inputs.Empty();
        auto Link=[F](const TCHAR* Label, UMaterialExpression* Value)
        {
            const FString Word(Label);
            if(!F->Code.Contains(Word,ESearchCase::CaseSensitive))return;
            const int I=F->Inputs.AddDefaulted();
            F->Inputs[I].InputName=FName(Label);F->Inputs[I].Input.Connect(0,Value);
        };
        Link(TEXT("Coord"),UV);Link(TEXT("Paint"),Tint);Link(TEXT("ClockNow"),Clock);
        Link(TEXT("PowerVal"),Amount);Link(TEXT("Phase"),Age);Link(TEXT("DyeColor"),P);
        Link(TEXT("EyeDir"),Camera); Link(TEXT("VNDir"),N);
        if(Grain)Link(TEXT("Grain"),Grain);
        return F;
    };
    if(auto* V=Channel(0,false))D->BaseColor.Connect(0,V);
    if(auto* V=Channel(1,true))D->Metallic.Connect(0,V);
    if(auto* V=Channel(2,true))D->Roughness.Connect(0,V);
    if(!(Flags&1))
    {
        auto* Spec=Node<UMaterialExpressionConstant>(M,-280,569);
        const bool Soft=Key==TEXT("Glove")||Key==TEXT("Cloth")||Key==TEXT("Ripstop");
        Spec->R=Soft?.072f:Key==TEXT("Grip")?.152f:Key==TEXT("Paper")?.125f:.38f;
        D->Specular.Connect(0,Spec);
        if(Key==TEXT("Parker")||Key==TEXT("SilkSteel"))
        {
            // The long axis of the UVs follows the brushed finish. At lower
            // quality settings UE falls back to the same isotropic roughness.
            auto* Brush=Node<UMaterialExpressionConstant>(M,-280,714);
            Brush->R=Key==TEXT("SilkSteel")?.52f:.29f;
            D->Anisotropy.Connect(0,Brush);
        }
    }
    if(auto* V=Channel(3,false))D->EmissiveColor.Connect(0,V);
    if(auto* V=Channel(4,true))
    {
        if(Smoke)
        {
            auto* Soft=Node<UMaterialExpressionDepthFade>(M,-206,420);
            Soft->InOpacity.Connect(0,V);
            Soft->FadeDistanceDefault=16.f;
            D->Opacity.Connect(0,Soft);
        }
        else if(Flags&8)D->OpacityMask.Connect(0,V);
        else D->Opacity.Connect(0,V);
    }
    M->PostEditChange();Save(M);
    return M;
}

int32 MakeProps(const FString& File)
{
    FInput Input(File);
    if(!Input.Raw||Input.Num()!=0x5a4a0501)return 20;
    const int32 NumM=Input.Num();
    if(NumM<1||NumM>64)return 21;
    TArray<UMaterial*> Materials;
    const bool bReuse=Input.Num()!=0;
    for(int32 i=0;i<NumM;i++)
    {
        const FString Name=Input.Text();
        UMaterial* M=nullptr;
        if(bReuse)
        {
            // Incremental footpaths use the same surface instances and tiling as SM_Ground.
            const bool Ground=Name==TEXT("Campus_asphalt")||Name==TEXT("Campus_pave");
            const FString Id=Ground?Name.RightChop(7):Name;
            const TCHAR* Folder=Ground?TEXT("/Game/Campus/Materials/M_"):TEXT("/Game/Campus/Props/M_");
            M=LoadObject<UMaterial>(nullptr,*(Folder+Id+TEXT(".M_")+Id));
        }
        else M=PropMaterial(Name,Input);
        if(!M)return 22;
        Materials.Add(M);
    }
    const int Count=Input.Num();
    if(Count<1||Count>220)return 23;
    for(int32 i=0;i<Count;i++)ReadMesh(Input,Materials,false,{},true);
    FAssetCompilingManager::Get().FinishAllCompilation();
    UE_LOG(LogTemp,Display,TEXT("CAMPUS_PROPS_SAVED=%d materials=%d"),Count,NumM);
    return Input.Raw->Tell()==Input.Raw->TotalSize()&&!Input.Raw->IsError()?0:24;
}
