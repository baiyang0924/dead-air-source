// Orthographic coverage of the campus in UE's east / south coordinates.
// Each texel spans 25 cm. No GPU, editor world or extra source texture required.
static void BakeExposure(FKit& Kit)
{
    const FString Path=Asset(TEXT("Scans/T_WeatherRoof"));
    auto IsCover=[](const FJson& Item){
        const FString Group=S(Item,TEXT("group")).Left(2);
        const FString Name=S(Item,TEXT("name"));
        return !B(Item,TEXT("foliage")) && ((Group>=TEXT("01") && Group<=TEXT("08")) ||
               Name.StartsWith(TEXT("Waterway_Bridge")) || Name==TEXT("Arts_FoldedPavilion"));
    };
    FString Signature=TEXT("Cover1");
    for(const auto& Row:Kit.Spec->GetArrayField(TEXT("meshes"))){
        const auto O=Row->AsObject();
        if(!IsCover(O))continue;
        Signature+=S(O,TEXT("hash"));
        // The geometry hash doesn't necessarily change for a moved instance.
        for(const auto& Placement:O->GetArrayField(TEXT("placements")))
            for(const auto& V:Placement->AsArray()) Signature+=FString::Printf(TEXT(",%.6f"),V->AsNumber());
    }
    const FString Hash=FMD5::HashAnsiString(*Signature);
    UTexture* Cover=nullptr;
    if(!Kit.FreshArt && Kit.CanLoad(Path,Hash))Cover=LoadObject<UTexture>(nullptr,*WithSuffix(Path));
    if(Cover){
        Kit.Hold(Cover);Kit.Reused++;
    }else{
        constexpr int Side=4096;
        FImage Image(Side,Side,ERawImageFormat::G8,EGammaSpace::Linear);
        FMemory::Memzero(Image.RawData.GetData(),Image.RawData.Num());
        auto Height=Image.AsG8();
        int32 Missing=0;
        for(const auto& Row:Kit.Spec->GetArrayField(TEXT("meshes"))){
            const auto O=Row->AsObject();
            if(!IsCover(O))continue;
            const FString Name=S(O,TEXT("name"));
            TArray<uint8> Buffer;
            if(!FFileHelper::LoadFileToArray(Buffer,*(Kit.GeometryDir/(Name+TEXT(".zqb")))) || Buffer.Num()<12){
                ++Missing;continue;
            }
            // ZQB4 records, as in Surfaces.cpp. Read only position and corner indices.
            const auto* Words=reinterpret_cast<const uint32*>(Buffer.GetData());
            const uint32 NV=Words[1],NT=Words[2];
            if(Words[0]!=0x3442515a || 12LL+12LL*NV+88LL*NT!=Buffer.Num()){
                ++Missing;continue;
            }
            const float* Source=reinterpret_cast<const float*>(Words+3);
            const uint32* Faces=Words+3+NV*3;
            TArray<FVector3f> Points;
            Points.SetNumUninitialized(NV);
            for(const auto& Item:O->GetArrayField(TEXT("placements"))){
                const auto& R=Item->AsArray();
                const FTransform Pose(FRotator(0,-R[3]->AsNumber(),0),
                    FVector(R[0]->AsNumber(),-R[1]->AsNumber(),R[2]->AsNumber()),
                    FVector(R[4]->AsNumber(),R[5]->AsNumber(),R[6]->AsNumber()));
                for(uint32 I=0;I<NV;++I){
                    const auto* V=Source+3*I;
                    const FVector P=Pose.TransformPosition(FVector(V[0],-V[1],V[2]));
                    Points[I]=FVector3f(P.X*4+2047.5,P.Y*4+3071.5,P.Z);
                }
                for(uint32 I=0;I<NT;++I){
                    const uint32* T=Faces+22*I;
                    if(T[1]>=NV||T[8]>=NV||T[15]>=NV)continue;
                    const FVector3f A=Points[T[1]],B0=Points[T[8]],C=Points[T[15]];
                    if(FMath::Max3(A.Z,B0.Z,C.Z)<1.4f)continue;
                    const FVector3f U=B0-A,V=C-A;
                    const float Area=U.X*V.Y-U.Y*V.X;
                    if(FMath::Abs(Area)<.002f)continue;
                    const int X0=FMath::Max(0,FMath::CeilToInt(FMath::Min3(A.X,B0.X,C.X)));
                    const int X1=FMath::Min(Side-1,FMath::FloorToInt(FMath::Max3(A.X,B0.X,C.X)));
                    const int Y0=FMath::Max(0,FMath::CeilToInt(FMath::Min3(A.Y,B0.Y,C.Y)));
                    const int Y1=FMath::Min(Side-1,FMath::FloorToInt(FMath::Max3(A.Y,B0.Y,C.Y)));
                    for(int Y=Y0;Y<=Y1;++Y)for(int X=X0;X<=X1;++X){
                        const float S1=((X-A.X)*V.Y-(Y-A.Y)*V.X)/Area;
                        const float S2=((Y-A.Y)*U.X-(X-A.X)*U.Y)/Area;
                        if(S1<-.00001f||S2<-.00001f||S1+S2>1.00001f)continue;
                        auto& H=Height[Y*Side+X];
                        const float Z=A.Z+S1*U.Z+S2*V.Z;
                        H=FMath::Max(H,uint8(FMath::Clamp(FMath::RoundToInt(Z/.30f),0,255)));
                    }
                }
            }
        }
        if(Missing) UE_LOG(LogTemp,Display,TEXT("ZQ weather: %d missing geometry files, partial roof coverage"),Missing);
        UPackage* Package=CreatePackage(*Path);Package->FullyLoad();
        Cover=FImageUtils::CreateTexture(ETextureClass::TwoD,Image,Package,Leaf(Path),RF_Public|RF_Standalone,false);
        Cover->SRGB=false;
        Cover->CompressionSettings=TC_Grayscale;
        Cover->NeverStream=true;
        Cover->MipGenSettings=TMGS_NoMipmaps;
        Cover->PostEditChange();
        FAssetCompilingManager::Get().FinishAllCompilation();
        Kit.Persist(Cover,Missing?FString(TEXT("Partial")):Hash);
    }
    Kit.Textures.Add(TEXT("WeatherRoof"),Cover);
}
