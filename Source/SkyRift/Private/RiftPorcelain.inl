// Pigment source lives in Tools/cast/porcelain.cpp. All facial LODs share
// one sRGB chain, including the eyelid and lip folds on the moving skin.
// The lip rolls out as the jaw relaxes. The dark look's neutral crease
// otherwise remains on the exterior surface as a second contact line.
// Cache only the small UV rectangle shared by both skins. No CPU readback,
// recook, material swaps or texture allocations on a held expression.
struct FRiftLipFold
{
    static constexpr int32 Levels=6;
    static constexpr int32 X=768,Y=1024,W=512,H=448;
    TArray<uint8> Samples[2][Levels];
    int32 Previous=0;

    void Cache(int32 Form,const TArray<uint8>& Data)
    {
        int32 Offset=0;
        for(int32 I=0;I<Levels;++I)
        {
            const int32 Size=2048>>I,RowBytes=4*(W>>I);
            auto& Region=Samples[Form][I];
            Region.SetNumUninitialized((H>>I)*RowBytes);
            for(int32 Row=0;Row<(H>>I);++Row)
            {
                const int32 At=Offset+4*((Row+(Y>>I))*Size+(X>>I));
                FMemory::Memcpy(Region.GetData()+Row*RowBytes,Data.GetData()+At,RowBytes);
            }
            Offset+=Size*Size*4;
        }
    }

    void Apply(UTexture2D* Ink,float Amount)
    {
        const int32 Step=FMath::Clamp(FMath::RoundToInt(Amount*32.f),0,32);
        if(Step==Previous||!Ink||!Ink->GetResource()||!Ink->GetResource()->GetTexture2DResource()
            ||Samples[1][0].IsEmpty()||Samples[0][0].IsEmpty())return;
        // NeverStream transient texture. Keep the payload and the region
        // alive until the RHI upload completes, even through an actor reset.
        struct FPatch
        {
            FUpdateTextureRegion2D Region;
            TArray<uint8> Pixels;
        };
        for(int32 I=0;I<Levels;++I)
        {
            const auto& A=Samples[0][I];
            const auto& B=Samples[1][I];
            const int32 Width=W>>I,Height=H>>I;
            auto Upload=MakeShared<FPatch,ESPMode::ThreadSafe>();
            Upload->Region=FUpdateTextureRegion2D(X>>I,Y>>I,0,0,Width,Height);
            Upload->Pixels.SetNumUninitialized(A.Num());
            for(int32 J=0;J<A.Num();++J)
                Upload->Pixels[J]=uint8(((32-Step)*int32(A[J])+Step*int32(B[J])+16)>>5);
            Ink->UpdateTextureRegions(I,1,&Upload->Region,Width*4,4,Upload->Pixels.GetData(),
                [Upload](uint8*,const FUpdateTextureRegion2D*){(void)Upload;});
        }
        Previous=Step;
    }
};

// The transformed guardian retains corneal normals, eyelid occlusion and
// eye tracking. Only the baked diffuse white of the eye goes dark.
static UTexture2D* GuardScleraPigment()
{
    auto* Ink=UTexture2D::CreateTransient(8,8,PF_B8G8R8A8);
    auto& Level=Ink->GetPlatformData()->Mips[0];
    auto* Pixels=static_cast<FColor*>(Level.BulkData.Lock(LOCK_READ_WRITE));
    for(int32 I=0;I<64;++I)Pixels[I]=FColor(52,11,19,255);
    Level.BulkData.Unlock();
    Ink->SRGB=true;
    Ink->NeverStream=true;
    Ink->UpdateResource();
    return Ink;
}

// Follow the animated neck on the head's own UVs. The lowest stroke
// finishes above the clavicle overlap on both sides, even in the outer
// panel. Use a colour chain for each form so the marks turn with the
// skin and never float off the throat when the head twists.
static void GuardThroatPigment(TArray<uint8>& Atlas,bool Fire)
{
    using rift::sstep;
    int32 At=0;
    for(int32 N=2048; N>=32; N/=2)
    {
        const int32 Scale=2048/N;
        // The glabella contracts with the second form. Continue the
        // narrow garnet point with two soft furrows towards the nose.
        if(Fire)for(int32 J=602/Scale; J<910/Scale; ++J)
        {
            const float Y=(J+.5f)*Scale;
            const float Ridge=19.f+.0027f*(Y-737.f)*(Y-737.f);
            for(int32 I=0;I<408/Scale;++I)
            {
                const float X=(I+.5f)*Scale;
                const auto Spot=[&](float U,float V,float W,float H)
                {
                    return FMath::Exp(-FMath::Square((X-U)/W)-FMath::Square((Y-V)/H));
                };
                // The fire form has a separate, tapered band of kohl.
                const float Lower=(.64f*Spot(231,741.f-.097f*(X-240.f),178,69)
                    +.462f*Spot(207,812-.058f*X,148,38))
                    *sstep(607,660,Y)*sstep(895,857,Y)*sstep(401,333,X);
                const float Wrinkle=.67f*Spot(Ridge,704,8.5f+.24f*Scale,41)
                    +.71f*Spot(0,747+.005f*X*X,37,5.1f+.24f*Scale);
                const float Highlight=.32f*Spot(0,761,26,10)+.25f*Spot(Ridge+11,690,11,45);
                const FVector3f Crease(87,26,24),Light(239,185,158),Kohl(37,5,12);
                for(const int32 U:{N/2+I,N/2-I-1})
                {
                    uint8* Pixel=Atlas.GetData()+At+4*(J*N+U);
                    for(int32 Channel=0;Channel<3;++Channel)
                    {
                        const float Dark=FMath::Lerp(float(Pixel[Channel]),Kohl[2-Channel],FMath::Min(1.f,Lower));
                        const float Groove=FMath::Lerp(Dark,Crease[2-Channel],FMath::Min(1.f,Wrinkle));
                        Pixel[Channel]=uint8(.5f+FMath::Lerp(Groove,Light[2-Channel],Highlight));
                    }
                }
            }
        }
        for(int32 J=1536/Scale; J<1792/Scale; ++J)
        {
            const float Y=(J+.5f)*Scale;
            const auto Branch=[&](float From,float To,float A,float B,float D,float E,float Width,
                                   float Intensity=1.f)
            {
                if(Y<=From||Y>=To)return;
                const float T=(Y-From)/(To-From),R=1.f-T;
                const float Axis=A*R*R*R+3.f*B*T*R*R+3.f*D*T*T*R+E*T*T*T
                    +(Fire?4.f*FMath::Sin(16.f*T+.1f*A)*R*T*3.1f:0.f);
                const float Shape=FMath::Sin(UE_PI*T);
                const float Half=Width*(.11f+.89f*Shape)*(.84f+.32f*T);
                const float Glow=Fire?3.7f:1.55f;
                const float Reach=Half*Glow+Scale;
                const int32 Start=FMath::Max(0,FMath::FloorToInt((Axis-Reach)/Scale));
                const int32 End=FMath::Min(N/2-1,FMath::CeilToInt((Axis+Reach)/Scale));
                for(int32 I=Start;I<=End;++I)
                {
                    const float X=(I+.5f)*Scale,Distance=FMath::Abs(X-Axis);
                    const float AA=.58f*Scale;
                    const float Ink=Intensity*FMath::Min(1.f,4.6f*Shape)
                        *sstep(Half+AA,Half-AA,Distance);
                    const float Halo=Intensity*Shape*sstep(Reach,Half*.27f,Distance);
                    const float Spine=sstep(Half*.86f+AA,.0f,Distance)*Shape;
                    const FVector3f Core=Fire?FVector3f(255,35+91*Spine,32+19*Spine)
                                             :FVector3f(244,181+49*Spine,78+49*Spine);
                    const FVector3f Dye=Fire?FVector3f(211,12,25):FVector3f(117,46,19);
                    for(int32 U:{N/2+I,N/2-I-1})
                    {
                        uint8* Pixel=Atlas.GetData()+At+4*(J*N+U);
                        for(int32 Channel=0; Channel<3; ++Channel)
                        {
                            const float P=FMath::Lerp(float(Pixel[Channel]),Dye[2-Channel],Halo*(Fire?.70f:.52f));
                            Pixel[Channel]=uint8(.5f+FMath::Lerp(P,Core[2-Channel],Ink));
                        }
                    }
                }
            };
            if(Fire)
            {
                Branch(1585,1778,119,124,89,37,8.1f);
                Branch(1632,1742,154,130,137,69,4.7f);
                Branch(1664,1774,58,66,21,29,4.4f);
                Branch(1554,1778,255,170,260,116,9.3f);
                Branch(1611,1709,280,201,264,190,4.4f);
                Branch(1652,1772,148,191,158,103,3.8f);
                Branch(1542,1773,390,316,420,228,8.3f);
                Branch(1614,1714,414,388,395,324,4.5f);
            }
            else
            {
                Branch(1539,1772,430,449,353,308,5.9f);
                Branch(1553,1627,457,472,439,413,3.4f);
                Branch(1591,1690,382,409,404,369,3.8f);
                Branch(1626,1739,414,417,337,335,3.4f);
                Branch(1678,1771,336,283,310,284,3.3f);
            }
        }
        At+=4*N*N;
    }
}

static UTexture2D* PortraitPigment(bool Rival,bool Pale=false,FRiftLipFold* Fold=nullptr,
                                  TStrongObjectPtr<UTexture2D>* FireTone=nullptr)
{
    const TCHAR* Name=Rival?TEXT("Boss"):Pale?TEXT("HeroPearl"):TEXT("Hero");
    const FString Path=FPaths::ProjectDir()/TEXT("Art/Portrait")/(FString(Name)+TEXT(".mips"));
    TArray<uint8> Data;
    constexpr int32 Size=2048;
    int32 Bytes=0;
    for(int32 N=Size;N;N/=2)Bytes+=N*N*4;
    if(!FFileHelper::LoadFileToArray(Data,*Path)||Data.Num()!=Bytes)
    {
        UE_LOG(LogTemp,Warning,TEXT("Rift pigment fallback %s"),*Path);
        return nullptr;
    }
    if(Rival)
    {
        // Old crown pigment was baked into UV0. Blend the fork back
        // into adjacent forehead skin before mounting the two separate
        // pieces of filigree. Keep both lip surfaces on the same atlas.
        int32 At=0;
        // Both wings have to sample the untouched pigment. Reading from
        // earlier pixels in the same scanline produced a vertical seam.
        TArray<uint8> SourceRow;
        SourceRow.SetNumUninitialized(4*Size);
        for(int32 N=Size;N>=32;N/=2)
        {
            const int32 Scale=Size/N;
            for(int32 J=0;J<FMath::Min(N,1536/Scale);++J)
            {
                if((J+1)*Scale>511 && J*Scale<716)
                    FMemory::Memcpy(SourceRow.GetData(),Data.GetData()+At+4*J*N,4*N);
                for(int32 I=0;I<N;++I)
                {
                    const float X=FMath::Abs((I+.5f)*Scale-1024.f),Y=(J+.5f)*Scale;
                    auto* Pixel=Data.GetData()+At+4*(J*N+I);
                    auto Wash=[&](FVector3f RGB,float Weight){
                        const float K=FMath::Clamp(Weight,0.f,1.f);
                        for(int32 Channel=0;Channel<3;++Channel)
                            Pixel[Channel]=uint8(.5f+FMath::Lerp(float(Pixel[Channel]),RGB[2-Channel],K));
                    };
                    auto Spot=[&](float U,float V,float W,float H){
                        return FMath::Exp(-FMath::Square((X-U)/W)-FMath::Square((Y-V)/H));
                    };
                    // UV0 wraps to both sides of the nape. Only the scalp
                    // strip and occipital skin sit below this root layer.
                    const float TopLine=391.f+166.f*rift::sstep(375,642,X)
                        +181.f*rift::sstep(640,760,X)+442.f*rift::sstep(830,977,X);
                    const float Scalp=rift::sstep(131,246,Y)*rift::sstep(TopLine+31.f,TopLine-72.f,Y);
                    const float Back=rift::sstep(814.f,945.f,X)*rift::sstep(1143.f,993.f,Y)*rift::sstep(230.f,320.f,Y);
                    const float Root=FMath::Max(Back,Scalp);
                    if(Root>0.f)
                        Wash({72,10,23},.987f*Root);
                    if(X>512.f||Y<489.f)continue;
                    const float Fork=rift::sstep(512,538,Y)*rift::sstep(715,693,Y)*
                        rift::sstep(15.f+.58f*(701.f-Y),2.f+.53f*(701.f-Y),X);
                    if(Fork>0.f)
                    {
                        const int32 Reach=FMath::Clamp(FMath::CeilToInt((29.f+.61f*(705.f-Y))/Scale),1,N/2-1);
                        const uint8* Side=SourceRow.GetData()+4*(N/2+(I<N/2?-Reach-1:Reach));
                        Wash({float(Side[2]),float(Side[1]),float(Side[0])},Fork);
                    }
                    // Boss.mips already carries a plum lid and the lash line.
                    // Let the lower lid catch the key light. Keep pigment off
                    // the tear trough and turn its outer end up with the brow.
                    const float Lid=748.f-.081f*(X-232.f);
                    Wash({66,19,32},.144f*Spot(234,Lid,151,46));
                    Wash({193,131,125},.196f*Spot(221,Lid+91.f,157,53)
                        *rift::sstep(793,822,Y));
                    // Two glabellar furrows taper into the crease joining
                    // the brows. Retain the centre highlight over the bridge.
                    Wash({111,44,41},.61f*Spot(21+.005f*(Y-730)*(Y-730),709,11,44)
                        +.30f*Spot(0,747+.005f*X*X,42,6));
                    Wash({234,180,158},.31f*Spot(0,764,24,11));
                    Wash({212,145,133},.27f*Spot(214,971,193,127)+.43f*Spot(355,1182,177,177));
                    Wash({203,144,131},.32f*Spot(61,981,117,71));
                    // Follow the paired alar folds into their recessed openings
                    // on this head's UVs, retaining a half-tone over the septum.
                    // Arc sampled on the original FBX. The nose turns under at
                    // v=999; the old tint started inside the actual nostril.
                    Wash({136,68,65},.37f*Spot(76,998,35,19));
                    Wash({78,27,34},.70f*Spot(73,997-.12f*(X-73),21,11.8f));
                    Wash({122,51,54},.39f*Spot(62,991-.22f*(X-62),22,10.8f));
                    Wash({237,171,153},.68f*Spot(15,1007,36,23));
                    Wash({222,147,135},.39f*Spot(92,1017,36,23));
                    // Lose the hard smile lines from the source head before
                    // drawing a short lip seam with a cool upper roll.
                    Wash({195,139,133},.44f*Spot(145+.51f*(Y-1067),1108,69,105));
                    const float Edge=rift::sstep(177,126,X);
                    const float Bow=1135.f-11.f*Spot(35,Y,23,1)+.0017f*X*X;
                    Wash({111,37,48},.64f*Edge*rift::sstep(Bow-6.f,Bow+7.f,Y)*rift::sstep(1206,1188,Y));
                    Wash({149,51,65},Edge*.76f*Spot(19,1241,130,38));
                    Wash({47,17,26},.81f*Edge*Spot(0,1181+.00065f*X*X,164,9));
                    const float LipLine=FMath::Sin(.82f*X+.18f*Y+1.65f*FMath::Sin(.54f*X));
                    Wash({241,156,155},.63f*Spot(20,1241,66,14)*(.65f+.35f*LipLine));
                    Wash({133,73,71},.31f*Spot(0,1302,124,30));
                }
            }
            At+=4*N*N;
        }
    }
    if(Fold)Fold->Cache(int32(Pale),Data);
    const auto UploadTone=[](const TArray<uint8>& Pixels)
    {
        constexpr int32 Texels=2048;
        auto* Ink=UTexture2D::CreateTransient(Texels,Texels,PF_B8G8R8A8);
        auto& Chain=Ink->GetPlatformData()->Mips;
        int32 Offset=0;
        for(int32 N=Texels;N;N/=2)
        {
            auto* Level=N==Texels?&Chain[0]:new FTexture2DMipMap(N,N,1);
            if(N<Texels)Chain.Add(Level);
            Level->BulkData.Lock(LOCK_READ_WRITE);
            FMemory::Memcpy(Level->BulkData.Realloc(N*N*4),Pixels.GetData()+Offset,N*N*4);
            Level->BulkData.Unlock();
            Offset+=N*N*4;
        }
        Ink->SRGB=true;
        Ink->NeverStream=true;
        Ink->UpdateResource();
        return Ink;
    };
    if(Rival&&FireTone)
    {
        TArray<uint8> FirePixels=Data;
        GuardThroatPigment(FirePixels,true);
        FireTone->Reset(UploadTone(FirePixels));
        GuardThroatPigment(Data,false);
    }
    UTexture2D* Result=UploadTone(Data);
    UE_LOG(LogTemp,Display,TEXT("Rift pigment %s loaded %d mips"),Name,Result->GetPlatformData()->Mips.Num());
    return Result;
}
