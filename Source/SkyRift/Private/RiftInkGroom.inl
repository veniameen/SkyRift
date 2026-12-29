// Build a native strand asset from the same head-local guides used by the
// fallback comb. Rigid sections retain independent wind pivots. A groom
// binding to the facial skin would project the free locks onto the cheeks.
static UGroomAsset* MakeSilkSection(ASkyRiftFighter* Actor,int Section,UMaterialInterface* Material,bool Pearl,bool Guardian)
{
    const TCHAR* Look=Guardian?(Pearl?TEXT("Wildfire"):TEXT("Garnet")):(Pearl?TEXT("Pearl"):TEXT("Ink"));
    const FName Slot(Guardian?Look:Pearl?TEXT("Pearl"):TEXT("Obsidian"));
    FHairDescriptionGroup Source;
    Source.Info.GroupID=Section;
    Source.Info.GroupIndex=0;
    Source.Info.GroupName=FName(*FString::Printf(TEXT("%s_%d"),Look,Section));
    FSilk Hair(Guardian);
    Hair.FibresOut=&Source.Strands;
    if(Guardian) Hair.GuardSection(Section,Pearl);
    else if(Pearl) Hair.PearlSection(Section);
    else if(Section==0) Hair.InkCrown();
    else if(Section%2==1) Hair.InkFrame(Section<3?-1:1);
    else Hair.InkTrain(Section<3?-1:1);
    auto& Raw=Source.Strands;
    const int32 Count=Raw.GetNumCurves(),Vertices=Raw.GetNumPoints();
    if(Count<64||Vertices<Count*3)return nullptr;
    Raw.StrandsCurves.CurvesLength.SetNumZeroed(Count);
    Raw.StrandsCurves.CurvesOffset.SetNumZeroed(Count+1);
    Raw.StrandsPoints.PointsCoordU.SetNumZeroed(Vertices);
    Source.Info.NumCurves=Count;
    Source.Info.NumCurveVertices=Vertices;

    auto* Asset=NewObject<UGroomAsset>(Actor,NAME_None,RF_Transient);
    Asset->SetNumGroup(1);
    auto& Mat=Asset->GetHairGroupsMaterials().AddDefaulted_GetRef();
    Mat.Material=Material;
    Mat.SlotName=Slot;
    auto& Render=Asset->GetHairGroupsRendering()[0];
    Render.MaterialSlotName=Slot;
    Render.GeometrySettings.HairWidth_Override=false;
    Render.GeometrySettings.HairRootScale=1.f;
    Render.GeometrySettings.HairTipScale=.84f;
    Render.AdvancedSettings.bUseStableRasterization=false;
    Render.ShadowSettings.bVoxelize=true;
    auto& Lod=Asset->GetHairGroupsLOD()[0];
    Lod.LODs.Reset();
    for(int32 I=0;I<3;++I)
    {
        auto& Level=Lod.LODs.AddDefaulted_GetRef();
        Level.BindingType=EGroomBindingType::Rigid;
        Level.GeometryType=EGroomGeometryType::Strands;
        Level.Simulation=EGroomOverrideType::Disable;
        Level.GlobalInterpolation=EGroomOverrideType::Disable;
        Level.ScreenSize=I==0?1.f:I==1?.38f:.15f;
        Level.CurveDecimation=I==0?1.f:I==1?.62f:.26f;
        Level.VertexDecimation=I==0?1.f:I==1?.78f:.56f;
        Level.ThicknessScale=I==0?1.f:I==1?1.14f:1.26f;
    }
    auto& Info=Asset->GetHairGroupsInfo()[0];
    auto& Data=Asset->GetHairGroupsPlatformData()[0];
    // UE walks all three resource arrays during initialization, including
    // empty card and mesh entries for strand-only LODs.
    Data.Cards.LODs.SetNum(Lod.LODs.Num());
    Data.Meshes.LODs.SetNum(Lod.LODs.Num());
    auto& Settings=Asset->GetHairGroupsInterpolation()[0];
    Settings.InterpolationSettings.HairToGuideDensity=.019f;
    FHairStrandsDatas Strands,Guides;
    FGroomBuilder::BuildData(Source,Settings,Info,Strands,Guides,true,false,false);
    if(!Strands.IsValid()||!Guides.IsValid())return nullptr;
    FGroomBuilder::BuildBulkData(Info,Guides,Data.Guides.BulkData,false);
    // Keep uncompressed endpoints for subpixel filaments.
    FGroomBuilder::BuildBulkData(Info,Strands,Data.Strands.BulkData,false);
    FGroomBuilder::BuildClusterBulkData(Strands,Strands.BoundingBox.GetExtent().Size(),Lod,Data.Strands.ClusterBulkData);
    Asset->UpdateHairGroupsInfo();
    if(!Asset->AreGroupsValid() || Info.NumCurves!=Count || Info.NumCurveVertices!=Vertices)return nullptr;
    Asset->InitResources();
    UE_LOG(LogTemp,Display,TEXT("Rift %sGroom section=%d curves=%d points=%d guides=%d width=%.5f rigid=%d strands=%d"),
        Look,Section,Count,Vertices,Info.NumGuides,2.f*Data.Strands.BulkData.Header.MaxRadius,
        int(Asset->GetBindingType(0,0)==EGroomBindingType::Rigid),int(Asset->HasGeometryType(EGroomGeometryType::Strands)));
    return Asset;
}

static void InstallSilkGroom(ASkyRiftFighter* Actor,const FTransform& Local,bool Pearl,bool Guardian)
{
    if(!IsHairStrandsEnabled(EHairStrandsShaderType::Strands,GMaxRHIShaderPlatform))return;
    const double Start=FPlatformTime::Seconds();
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/Cast/Hero/Hair/MI_Hero_Ink.MI_Hero_Ink"));
    auto* Tail=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/Cast/Hero/Hair/MI_Hero_Tail.MI_Hero_Tail"));
    if(!Base||!Tail)return;
    TArray<UGroomAsset*> Sections;
    for(int32 I=0;I<5;I++)
    {
        UGroomAsset* Asset=MakeSilkSection(Actor,I,I==2||I==4?Tail:Base,Pearl,Guardian);
        if(!Asset || !Asset->IsValid())return;
        Sections.Add(Asset);
    }
    auto& Installed=Pearl?Actor->PearlGrooms:Actor->Grooms;
    for(int32 I=0;I<Sections.Num();I++)
    {
        UGroomComponent* Hair=NewObject<UGroomComponent>(Actor,NAME_None,RF_Transient);
        Hair->SetupAttachment(Actor->Face,TEXT("head"));
        Hair->AttachmentName=TEXT("head");
        Hair->SetRelativeTransform(Local);
        Hair->SetGroomAsset(Sections[I],nullptr,false);
        Hair->SetCastShadow(false);
        Hair->SetLightingChannels(true,true,false);
        Hair->SetBoundsScale(1.35f);
        Hair->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Hair->SetVisibility(!Pearl);
        auto* Dye=Hair->CreateDynamicMaterialInstance(0);
        const bool Crown=I==0, Fall=I==2||I==4;
        if(Dye && Guardian)
        {
            // Scarlet side locks, cooler in the updraft. Let the pigment
            // carry the colour in shadow. The denser nape needs a wider,
            // weaker reflection than the separated locks at the cheeks.
            const bool Temple=!Crown&&!Fall;
            const bool Plume=Pearl&&Fall;
            Dye->SetScalarParameterValue(TEXT("Gray Hair Amount"),1.f);
            Dye->SetVectorParameterValue(TEXT("Gray Hair Tint 1"),Pearl?C(.842f,.013f,.115f):C(.807f,.011f,.023f));
            Dye->SetVectorParameterValue(TEXT("Gray Hair Tint 2"),Pearl?C(.998f,.049f,.261f):C(1.f,.039f,.055f));
            Dye->SetScalarParameterValue(TEXT("Gray Hair Value Min"),Pearl?(Temple?.086f:Crown?.026f:.049f):Temple?.041f:Crown?.011f:.013f);
            Dye->SetScalarParameterValue(TEXT("Gray Hair Value Max"),Pearl?(Temple?.39f:Crown?.13f:.284f):Temple?.185f:Crown?.051f:.109f);
            Dye->SetScalarParameterValue(TEXT("Roughness Min"),Crown?.58f:Plume?.552f:Temple?.447f:.563f);
            Dye->SetScalarParameterValue(TEXT("Roughness Max"),Crown?.69f:Plume?.682f:Temple?.545f:.633f);
            Dye->SetScalarParameterValue(TEXT("Specular Min"),Crown||Plume?.007f:Temple?.027f:.012f);
            Dye->SetScalarParameterValue(TEXT("Specular Max"),Crown?.019f:Plume?.022f:Temple?.068f:.024f);
            Dye->SetScalarParameterValue(TEXT("Transmission"),Crown?.074f:Plume?.062f:Pearl?.096f:Temple?.138f:.113f);
            Dye->SetScalarParameterValue(TEXT("Gray Hair Scatter"),Pearl?.127f:.118f);
            Dye->SetScalarParameterValue(TEXT("Scatter"),Pearl?.119f:.108f);
        }
        else if(Dye && Pearl)
        {
            // Same physical hair shader. Keep the warm inner fibres beneath
            // a nearly neutral cuticle, allowing the lights to colour the rim.
            Dye->SetScalarParameterValue(TEXT("Gray Hair Amount"),1.f);
            Dye->SetVectorParameterValue(TEXT("Gray Hair Tint 1"),Crown?C(.945f,.701f,.405f):C(.998f,.681f,.365f));
            Dye->SetVectorParameterValue(TEXT("Gray Hair Tint 2"),Crown?C(.989f,.875f,.661f):C(.982f,.907f,.794f));
            Dye->SetScalarParameterValue(TEXT("Gray Hair Value Min"),Crown?.052f:Fall?.096f:.112f);
            Dye->SetScalarParameterValue(TEXT("Gray Hair Value Max"),Crown?.162f:Fall?.373f:.288f);
            Dye->SetScalarParameterValue(TEXT("Roughness Min"),Fall?.42f:.453f);
            Dye->SetScalarParameterValue(TEXT("Roughness Max"),.597f);
            Dye->SetScalarParameterValue(TEXT("Specular Min"),.044f);
            Dye->SetScalarParameterValue(TEXT("Specular Max"),Crown?.068f:Fall?.127f:.09f);
            Dye->SetScalarParameterValue(TEXT("Transmission"),.071f);
            Dye->SetScalarParameterValue(TEXT("Gray Hair Scatter"),.129f);
            Dye->SetScalarParameterValue(TEXT("Scatter"),.132f);
            Dye->SetScalarParameterValue(TEXT("Offset"),.015f);
        }
        else if(Dye)
        {
            Dye->SetVectorParameterValue(TEXT("Gray Hair Tint 1"),C(.455f,.348f,.411f));
            Dye->SetVectorParameterValue(TEXT("Gray Hair Tint 2"),C(.757f,.635f,.668f));
            Dye->SetScalarParameterValue(TEXT("Gray Hair Value Min"),Crown?.004f:.003f);
            Dye->SetScalarParameterValue(TEXT("Gray Hair Value Max"),Fall?.026f:.023f);
            Dye->SetScalarParameterValue(TEXT("Roughness Min"),Fall?.284f:.315f);
            Dye->SetScalarParameterValue(TEXT("Roughness Max"),Fall?.429f:.464f);
            Dye->SetScalarParameterValue(TEXT("Specular Min"),.043f);
            Dye->SetScalarParameterValue(TEXT("Specular Max"),Crown?.082f:Fall?.203f:.135f);
            Dye->SetScalarParameterValue(TEXT("Transmission"),.103f);
            Dye->SetScalarParameterValue(TEXT("Gray Hair Scatter"),.029f);
        }
        Hair->PrecachePSOs();
        Hair->RegisterComponent();
        FString Profile;
        FParse::Value(FCommandLine::Get(),TEXT("RiftQuality="),Profile);
        if(Profile.Equals(TEXT("Cinematic"),ESearchCase::IgnoreCase))Hair->SetForcedLOD(0);
        Hair->AddTickPrerequisiteComponent(Actor->Face);
        Installed.Add(Hair);
    }
    UE_LOG(LogTemp,Display,TEXT("Rift %sGroom sections=%d mesh=0 build=%.3fs"),
        Guardian?(Pearl?TEXT("Wildfire"):TEXT("Garnet")):(Pearl?TEXT("Pearl"):TEXT("Ink")),Installed.Num(),FPlatformTime::Seconds()-Start);
}
