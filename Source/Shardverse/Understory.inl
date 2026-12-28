// Local ground cover. Five tiles across keeps newly recycled edges beyond
// the draw distance. Never seed from frame time, camera direction or LOD.
namespace Understory {
constexpr int Side=5, Span=Coast::SoilTile::Span;
using FBatch=UInstancedStaticMeshComponent;
struct FTile {
    FIntPoint Cell{MAX_int32,MAX_int32};
    FBatch *Rushes=nullptr,*Fronds=nullptr;
};
struct FGarden {
    FTile Tiles[Side*Side];
    TArray<FVector> Clearings;
    bool Economy=false, Local=false, Review=false;
#if !UE_BUILD_SHIPPING
    bool ProbeTurn=false;
    int TurnStep=0;
    FIntPoint TurnOrigin{MAX_int32,MAX_int32};
#endif
    FIntPoint Settled{MAX_int32,MAX_int32};

    void Fill(FTile& Tile,FIntPoint Cell){
        Tile.Cell=Cell;
        TArray<FTransform> Rushes,Fronds;
        Rushes.Reserve(256);
        Fronds.Reserve(32);
        const Coast::SoilTile Soil(Cell.X,Cell.Y);
        // A plot can affect this tile only if its exclusion circle reaches
        // the tile rectangle. Keep the exact circular test for those nearby.
        TArray<FVector,TInlineAllocator<16>> Nearby;
        auto Keep=[&](const FVector& Centre,double Radius){
            if(Centre.X<Soil.X-Radius || Centre.X>Soil.X+Span+Radius ||
               Centre.Y<Soil.Y-Radius || Centre.Y>Soil.Y+Span+Radius) return;
            Nearby.Emplace(Centre.X,Centre.Y,Radius*Radius);
        };
        for(const auto& Centre:Outposts) Keep(Centre,25.);
        for(const auto& Centre:Clearings) Keep(Centre,5.);
        auto Reserved=[&](double X,double Y){
            if(X*X+Y*Y<76.*76.) return true;
            for(const auto& Plot:Nearby)
                if(FMath::Square(Plot.X-X)+FMath::Square(Plot.Y-Y)<Plot.Z) return true;
            return Coast::RoadCoverage(X,Y)>.045;
        };
        FRandomStream R(int32(uint32(Cell.X)*73856093u ^ uint32(Cell.Y)*19349663u ^ 0x8579u));
        // Jittered sites, thinned in patches by wind exposure and height.
        constexpr int Rows=22;
        for(int I=0;I<Rows*Rows;++I){
            const double X=Span*(Cell.X+(I%Rows+R.FRand())/Rows);
            const double Y=Span*(Cell.Y+(I/Rows+R.FRand())/Rows);
            const double Chance=R.FRand(), Size=R.FRand(), Angle=R.FRand()*360.;
            const bool Fern=R.FRand()<.065;

            const double Rate=(Fern?.85:1.)*(Economy?.56:1.);
            if(Chance>Rate) continue;
            const double Patch=.68*Coast::Vein(X,Y,6.)+.32*Coast::Vein(X+63,Y,2.);
            const double Abundance=Coast::Ease(.22,.73,Patch);
            if(Chance>Rate*(.07+.92*Abundance)) continue;
            if(Reserved(X,Y)) continue;
            const auto [Z,GX,GY]=Soil.At(X,Y);
            if(Z<.45) continue;
            if(GX*GX+GY*GY>.62) continue;
            const FVector Up=FVector(-GX,-GY,1.).GetSafeNormal();
            const FQuat Align=FQuat::FindBetweenNormals(FVector::UpVector,Up);
            const double Width=Fern?.28+.39*Size:(.74+.59*Size)*(Local?1.:1.24);
            const double Height=Width*(.58+.39*Abundance)*(Z>145?.75:1.)*((Fern || Local)?1.:.74);
            const FVector Root(X*100,Y*100,Z*100-(Fern?5.:2.));
            (Fern?Fronds:Rushes).Emplace(Align*FRotator(0,Angle,0).Quaternion(),Root,FVector(Width,Width,Height));
        }
        auto Upload=[](FBatch* Set,const TArray<FTransform>& Poses){
            Set->ClearInstances();
            if(Poses.Num()) Set->AddInstances(Poses,false,false,false);
        };
        Upload(Tile.Rushes,Rushes);
        Upload(Tile.Fronds,Fronds);
    }
    void Refresh(AActor* Land){
        const auto* PC=Land->GetWorld()->GetFirstPlayerController();
        if(!PC || !PC->GetPawn()) return;
        const FVector P=PC->GetPawn()->GetActorLocation()/(Span*100.);
        FIntPoint Here(FMath::FloorToInt(P.X),FMath::FloorToInt(P.Y));
#if !UE_BUILD_SHIPPING
        // Exercise a diagonal reversal during survey warm-up, without
        // teleporting the pawn or filling more tiles than normal per frame.
        // A cooked launch can finish the spawn cell before the survey
        // places the pawn. Only count a return to the actual start cell.
        if(ProbeTurn && (TurnStep==1 || TurnStep==2) && Here!=TurnOrigin)
            TurnStep=0;
        if(ProbeTurn && TurnStep==1){
            Here+=FIntPoint(1,1);
            ++TurnStep;
        }
#endif
        if(Here==Settled) return;
        // Recycling even one row invalidates the previous centre. A player
        // reversing mid-refill must repair it before it can be skipped again.
        Settled=FIntPoint(MAX_int32,MAX_int32);
        auto Index=[](int N){return (N%Side+Side)%Side;};
        const double StartTime=Review?FPlatformTime::Seconds():0.;
        int Uploaded=0;
        for(int Ring=0;Ring<=Side/2 && Uploaded<2;++Ring)
            for(int Y=-Ring;Y<=Ring && Uploaded<2;++Y) for(int X=-Ring;X<=Ring && Uploaded<2;++X){
                if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=Ring) continue;
                const FIntPoint Cell=Here+FIntPoint(X,Y);
                auto& Tile=Tiles[Index(Cell.X)+Side*Index(Cell.Y)];
                if(Tile.Cell==Cell) continue;
                Fill(Tile,Cell);
                ++Uploaded;
            }
        if(Uploaded<2) Settled=Here;
        if(Review && Here==Settled){
            int Count=0;
            for(auto& T:Tiles){
                if(FMath::Abs(T.Cell.X-Here.X)>Side/2 || FMath::Abs(T.Cell.Y-Here.Y)>Side/2)
                    UE_LOG(LogTemp,Error,TEXT("Understory stale tile"));
                Count+=T.Rushes->GetInstanceCount()+T.Fronds->GetInstanceCount();
            }
#if !UE_BUILD_SHIPPING
            if(ProbeTurn && TurnStep==0){ TurnOrigin=Here; ++TurnStep; }
            else if(ProbeTurn && TurnStep==2){
                UE_LOG(LogTemp,Display,TEXT("Understory diagonal reversal restored"));
                ++TurnStep;
            }
#endif
            UE_LOG(LogTemp,Display,TEXT("Understory ready %d %d instances %d"),Here.X,Here.Y,Count);
        }
        if(Review && Uploaded)
            UE_LOG(LogTemp,Display,TEXT("Understory refill %d tiles %.3f ms"),Uploaded,(FPlatformTime::Seconds()-StartTime)*1000.);
    }
};
void Start(AActor* Land,bool Economy){
    TSharedRef<FGarden> Garden=MakeShared<FGarden>();
    Garden->Economy=Economy;
    Garden->Review=FParse::Param(FCommandLine::Get(),TEXT("BellRoadSurvey"));
#if !UE_BUILD_SHIPPING
    Garden->ProbeTurn=Garden->Review && FParse::Param(FCommandLine::Get(),TEXT("BellVergeTurn"));
#endif
    for(const auto& Stop:Western::Stops){
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Western::Direction(Stop.Course));
        Garden->Clearings.Add(Western::RoadPoint(Stop.Course)+Across*(10.5*Stop.Side));
    }
    for(const auto& Plot:Plots){
        Garden->Clearings.Add(Outposts[Plot.Site]+FVector(Plot.X,Plot.Y,0));
    }
    const TCHAR* Path=TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Grass_Clump_1");
    const TCHAR* Salt=TEXT("/Game/BellwaterLocal/Verge/MI_SaltGrass");
    auto* Gradient=FPackageName::DoesPackageExist(Path) && FPackageName::DoesPackageExist(Salt)
        ? LoadObject<UMaterialInterface>(nullptr,Salt):nullptr;
    auto* Grass=Gradient?LoadObject<UStaticMesh>(nullptr,Path):nullptr;
    Garden->Local=Grass!=nullptr;
    if(!Grass) Grass=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Bellwater/Bank/Marram/StaticMeshes/Marram"));
    auto* Fern=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Bellwater/Market/Fern_1/StaticMeshes/Fern_1"));
    if(!Grass || !Fern) return;
    UMaterialInterface* Blade=nullptr;
    if(Garden->Local){
        auto* Tint=UMaterialInstanceDynamic::Create(Gradient,Land);
        Tint->SetVectorParameterValue(TEXT("Base Color"),FLinearColor(.089,.116,.031));
        Tint->SetVectorParameterValue(TEXT("Top Color"),FLinearColor(.32,.40,.104));
        Tint->SetScalarParameterValue(TEXT("Normal Map Flatten"),.78f);
        Tint->SetScalarParameterValue(TEXT("Wind Intensity"),.26f);
        Blade=Tint;
    }else{
        Blade=Grass->GetMaterial(0);
        if(!Blade || Blade->GetName()!=TEXT("M_Marram")){
            UE_LOG(LogTemp,Error,TEXT("Missing shared grass material"));
            return;
        }
    }
    UMaterialInterface* Leaf=Finish(TEXT("Frond"));
    auto Batch=[&](UStaticMesh* Mesh){
        auto* Set=NewObject<FBatch>(Land);
        Set->SetupAttachment(Land->GetRootComponent());
        Set->SetMobility(EComponentMobility::Movable);
        Set->SetStaticMesh(Mesh);
        Set->SetMaterial(0,Mesh==Grass?Blade:Leaf);
        Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Set->SetCanEverAffectNavigation(false);
        Set->SetCastShadow(false);
        Set->SetAffectDistanceFieldLighting(false);
        Set->SetCullDistances(Economy?1500:2100,Economy?2200:2900);
        // Marram sinks over the cull interval using world position offset.
        if(Mesh!=Grass || Garden->Local) Set->SetWorldPositionOffsetDisableDistance(1450);
        Set->RegisterComponent();
        return Set;
    };
    for(auto& Tile:Garden->Tiles){
        Tile.Rushes=Batch(Grass);
        Tile.Fronds=Batch(Fern);
    }
    UE_LOG(LogTemp,Display,TEXT("Understory pool %d tiles mesh %s"),Side*Side,*Grass->GetName());
    FTimerHandle Timer;
    FTimerManagerTimerParameters Loop;
    Loop.bLoop=true;
    Loop.bMaxOncePerFrame=true;
    Land->GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Land,
        [Garden,Land](){Garden->Refresh(Land);}),.055f,Loop);
}
}
