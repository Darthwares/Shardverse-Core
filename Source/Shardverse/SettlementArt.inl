// Settlement coordinates use metres. Rendered and dedicated builds use the same plots.
const FVector Outposts[]={{-1160,Coast::Ridge(-1160),0},{Coast::Strand(1160),1160,0},{-1160,Coast::Fork(-1160),0}};
enum class EEntry { None, House, Mill, Passage, Signal };
struct FCoastalPlot
{
    int32 Site;
    double X,Y,Yaw,Width,Depth,Height;
    const TCHAR* Local;
    const TCHAR* Fallback;
    EEntry Entrance=EEntry::None;
};
constexpr FCoastalPlot Plots[]={
    // High Watch. The long curtain joins the bell tower to a working signal mill.
    {0,-16,-14,0,7,7,12,TEXT("House_Tower"),TEXT("bell_tower")},
    {0,6,-15,0,6,6,17,nullptr,nullptr,EEntry::Signal},
    {0,-10,-15,90,2,6,5,TEXT("Castle_Wall"),nullptr},
    {0,-4,-15,90,2,6,5,TEXT("Castle_Wall"),nullptr},
    {0,1,-15,90,2,4,5,TEXT("Castle_Wall"),nullptr},
    {0,-15,16,-80,7,7,7,TEXT("House_02"),TEXT("blacksmith")},
    {0,14,13,-125,5,5,6,TEXT("House_01"),TEXT("house_1")},
    {0,-26,13,-30,5,5,5,TEXT("House_02"),TEXT("house_1")},
    // Brinefold. Trading stalls face the net yard between storehouses.
    {1,16,3,140,8,6,8,TEXT("WaterMill_House"),TEXT("inn"),EEntry::Mill},
    {1,-16,1,15,6,6,8,nullptr,TEXT("house_1"),EEntry::Passage},
    {1,0,-19,35,6,6,7,TEXT("House_02"),TEXT("blacksmith"),EEntry::House},
    {1,0,21,-80,5,6,5,TEXT("House_02"),TEXT("house_1"),EEntry::House},
    {1,-10,-7,15,3,3,3,nullptr,TEXT("market_stand_1")},
    {1,5,12,75,3,3,3,nullptr,TEXT("market_stand_2")},
    {1,24,-10,135,5,5,5,TEXT("House_02"),TEXT("house_1"),EEntry::House},
    // Widow's Fold. Small terraces follow the contours on either side of the ravine.
    {2,-19,4,5,6,6,8,TEXT("House_01"),TEXT("house_1")},
    {2,-25,-3,16,4,4,5,TEXT("House_02"),TEXT("house_1")},
    {2,-9,12,208,4,4,5,TEXT("Shrine"),TEXT("well")},
    {2,14,-5,195,5,5,9,TEXT("House_02"),TEXT("inn")},
    {2,24,1,185,4,4,6,TEXT("House_01"),TEXT("house_1")},
    {2,-16,-29,60,5,5,5,TEXT("House_02"),TEXT("house_1")},
};

// Follow the baked Reach triangles. Tools/Landscape.cpp switches from 2 m to
// 8 m samples outside the market. Tools/region.mjs uses the SW to NE diagonal.
double SettlementGround(double X,double Y)
{
    const double DX=(X>=-96. && X<96.)?2.:8., DY=(Y>=-96. && Y<96.)?2.:8.;
    const double A=std::floor(X/DX)*DX, B=std::floor(Y/DY)*DY;
    const double U=(X-A)/DX, V=(Y-B)/DY;
    return (1.-FMath::Max(U,V))*Coast::Height(A,B)+FMath::Min(U,V)*Coast::Height(A+DX,B+DY)
        +(U>V ? (U-V)*Coast::Height(A+DX,B) : (V-U)*Coast::Height(A,B+DY));
}

#include "Thresholds.inl"

void BuildOutposts(AActor* Land,Thresholds::FStones& Steps,ATideState* State)
{
    const bool Render=Land->GetNetMode()!=NM_DedicatedServer;
    UInstancedStaticMeshComponent* Stonework=nullptr;
    if(Render){
        Stonework=NewObject<UInstancedStaticMeshComponent>(Land);
        Stonework->SetupAttachment(Land->GetRootComponent());
        Stonework->SetMobility(EComponentMobility::Static);
        Stonework->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube")));
        Stonework->SetMaterial(0,Finish(TEXT("Block")));
        Stonework->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Stonework->SetCanEverAffectNavigation(false);
        Stonework->SetCullDistances(65000,84000);
    }
    int32 Index=0,LocalCount=0;
    for(const FCoastalPlot& Plot:Plots){
        const FRotator Facing(0,Plot.Yaw,0);
        const FVector Centre=Outposts[Plot.Site]+FVector(Plot.X,Plot.Y,0);
        const FVector Size(Plot.Width,Plot.Depth,Plot.Height);
        const double SurveyDepth=Plot.Entrance==EEntry::Passage?12.4:Size.Y;
        double Low=SettlementGround(Centre.X,Centre.Y),High=Low;
        // Sample the edges as well as the interior to sink the downhill skirt.
        for(int X=0;X<=8;++X){
            for(int Y=0;Y<=8;++Y){
                const FVector Foot=Centre+Facing.RotateVector(FVector((X-4)*Size.X/8.,(Y-4)*SurveyDepth/8.,0));
                const double Z=SettlementGround(Foot.X,Foot.Y);
                Low=FMath::Min(Low,Z);
                High=FMath::Max(High,Z);
            }
        }
        const double Floor=High+.12, Bottom=Low-.40;
        if(Render && Plot.Site==1 && Plot.Fallback && FCString::Strcmp(Plot.Fallback,TEXT("market_stand_2"))==0)
            Steps.NetStall=FTransform(Facing,(Centre+FVector(0,0,Floor))*100.);
        auto HitBox=[&](FVector Mid,FVector Extent){
            auto* Hit=NewObject<UBoxComponent>(Land,FName(*FString::Printf(TEXT("OutpostFoundation_%d"),Index++)));
            Hit->SetNetAddressable();
            Hit->SetupAttachment(Land->GetRootComponent());
            Hit->SetMobility(EComponentMobility::Static);
            Hit->SetBoxExtent(Extent*100.);
            Hit->SetRelativeLocationAndRotation(Mid*100.,Facing);
            Hit->SetCollisionProfileName(TEXT("BlockAll"));
            Hit->RegisterComponent();
        };
        auto Facade=[&](UStaticMesh* Mesh,FVector Foot,FVector Dimensions,bool QuarterTurn=false){
            if(!Mesh) return;
            const auto Bounds=Mesh->GetBounds();
            if(Bounds.BoxExtent.GetMin()<=.01) return;
            FRotator Rotation=Facing;
            if(QuarterTurn){
                Rotation.Yaw-=90;
                Swap(Dimensions.X,Dimensions.Y);
            }
            const FVector Scale=Dimensions*50./Bounds.BoxExtent;
            const FVector Pivot=Bounds.Origin-FVector(0,0,Bounds.BoxExtent.Z);
            auto* View=NewObject<UStaticMeshComponent>(Land);
            View->SetupAttachment(Land->GetRootComponent());
            View->SetMobility(EComponentMobility::Static);
            View->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            View->SetCanEverAffectNavigation(false);
            View->SetStaticMesh(Mesh);
            View->SetCullDistance(Dimensions.Z>=10. ? 82000.f : Dimensions.Z>=5. ? 48000.f : 16500.f);
            View->SetRelativeTransform(FTransform(Rotation,Foot*100.-Rotation.RotateVector(Pivot*Scale),Scale));
            View->RegisterComponent();
        };
        if(Plot.Entrance!=EEntry::None && Plot.Entrance!=EEntry::Signal) Steps.Build(Plot,Centre,Floor,Bottom);
        if(Plot.Entrance==EEntry::Passage){
            // Leave a clear through route between the salt workshops.
            for(double Side:{-1.,1.}){
                const FVector Wing=Centre+Facing.RotateVector(FVector(0,4.2*Side,0));
                const double Base=Bottom;
                const double Height=Side<0?6.2:7.4;
                HitBox(Wing+FVector(0,0,(Base+Floor+Height*.8)*.5),{2.95,2.,(Floor+Height*.8-Base)*.5});
                if(!Render) continue;
                Stonework->AddInstance(FTransform(Facing,(Wing+FVector(0,0,(Floor+Base)*.5))*100.,
                    FVector(6,4.,Floor-Base)));
                auto* Workshop=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Bellwater/Market/house_1/StaticMeshes/house_1"));
                Facade(Workshop,Wing+FVector(0,0,Floor-.025),{6.,4.,Height});
            }
            continue;
        }
        HitBox(Centre+FVector(0,0,(Bottom+Floor+Size.Z*.78)*.5),
               {Size.X*.48,Size.Y*.48,(Floor+Size.Z*.78-Bottom)*.5});
        if(!Render) continue;

        auto Masonry=[&](FVector Offset,FVector Dimensions){
            Stonework->AddInstance(FTransform(Facing,(Centre+Facing.RotateVector(Offset))*100.,Dimensions));
        };
        Masonry({0,0,(Floor+Bottom)*.5},{Size.X*.965,Size.Y*.965,Floor-Bottom});
        Masonry({0,0,Floor-.10},{Size.X+.08,Size.Y+.08,.2});
        if(Plot.Entrance==EEntry::Signal){
            // Keep the established six metre footprint. Only the bearing moves.
            Masonry({0,0,Floor+3.85},{6,6,7.7});
            Masonry({0,4.56,Floor+10.},{.45,.47,.45});
            auto Part=[&](const TCHAR* Name,FVector Offset,bool Moving){
                auto* View=NewObject<UStaticMeshComponent>(Land);
                View->SetupAttachment(Land->GetRootComponent());
                View->SetMobility(Moving?EComponentMobility::Movable:EComponentMobility::Static);
                View->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                View->SetCanEverAffectNavigation(false);
                View->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Name));
                View->SetCullDistance(82000.f);
                View->SetRelativeLocationAndRotation((Centre+Offset)*100.,FRotator(0,90,Moving?37.:0.));
                View->RegisterComponent();
                return View;
            };
            Part(TEXT("/Game/Bellwater/Watch/SignalHouse/StaticMeshes/SignalHouse"),{0,0,Floor},false);
            State->SignalSails=Part(TEXT("/Game/Bellwater/Watch/SignalSails/StaticMeshes/SignalSails"),{0,4.78,Floor+10.},true);
            continue;
        }
        UStaticMesh* Mesh=nullptr;
        if(Plot.Local){
            FString Path=FString::Printf(TEXT("/Game/StylizedProvencal/Meshes/SM_%s"),Plot.Local);
            if(FPackageName::DoesPackageExist(Path)) Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
            if(Mesh) ++LocalCount;
        }
        // The public houses present their entrance on +Y. Keep the shared
        // collision footprint while bringing the entrance around to +X.
        const bool TurnHouse=!Mesh && Plot.Entrance==EEntry::House;
        if(!Mesh && Plot.Fallback){
            const FString Path=FString::Printf(TEXT("/Game/Bellwater/Market/%s/StaticMeshes/%s"),Plot.Fallback,Plot.Fallback);
            Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
        }
        if(!Mesh){
            // The public curtain uses the same foundation, wall thickness and parapet line.
            Masonry({0,0,Floor+Size.Z*.5-.3},{Size.X,Size.Y,Size.Z-.6});
            for(int N=-1;N<=1;N++) Masonry({0,N*Size.Y/3.,Floor+Size.Z-.3},{Size.X,Size.Y/6.,.6});
            continue;
        }
        // Back the one-sided rampart with stone on the courtyard side.
        if(!Plot.Fallback && Plot.Site==0)
            Masonry({0,0,Floor+Size.Z*.445},{Size.X*.68,Size.Y,Size.Z*.89});
        Facade(Mesh,Centre+FVector(0,0,Floor-.03),Size,TurnHouse);
    }
    Steps.FinishBuild();
    if(Stonework) Stonework->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("Bellwater outposts: %d shared footprints, %d Provencal facades"),Index,LocalCount);
}

namespace Western {
    enum class EStop { Wain, Shelter, Votive, Gauge, Wreck };
    struct FStop { double Course, Side; EStop Kind; };
    // Negative coordinates are X on the register road. Positive ones are Y on
    // the southbound ridge. Offsets below are in the local frame of the road.
    constexpr FStop Stops[]={
        {-151,1,EStop::Wain}, {-311,-1,EStop::Shelter}, {-409,-1,EStop::Votive},
        {-582,-1,EStop::Gauge}, {-747,1,EStop::Wreck}, {-929,1,EStop::Shelter},
        {-1071,-1,EStop::Votive}, {955,1,EStop::Wreck}, {826,-1,EStop::Shelter},
        {675,1,EStop::Gauge}, {462,-1,EStop::Votive}, {342,1,EStop::Gauge}
    };
    FVector Direction(double Course){
        return Course<0 ? FVector(-1.,-1.08*FMath::Cos(.006*Course),0).GetSafeNormal() : FVector(0,-1,0);
    }
    FVector RoadPoint(double Course){
        return Course<0 ? FVector(Course,Coast::Fork(Course),0) : FVector(-1160,Course,0);
    }
}
void WesternCollision(AActor* Land)
{
    using namespace Western;
    int Index=0;
    for(const FStop& Stop:Stops){
        const FVector Along=Direction(Stop.Course);
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Along)*Stop.Side;
        const FVector Centre=RoadPoint(Stop.Course)+Across*10.5;
        auto Block=[&](FVector P,double HalfX,double HalfY,double Height){
            auto* Hit=NewObject<UBoxComponent>(Land,FName(*FString::Printf(TEXT("WestRoad_%d"),Index++)));
            Hit->SetNetAddressable();
            Hit->SetupAttachment(Land->GetRootComponent());
            Hit->SetMobility(EComponentMobility::Static);
            Hit->SetBoxExtent(FVector(HalfX,HalfY,(Height+120)*.5));
            P.Z=SettlementGround(P.X,P.Y);
            Hit->SetRelativeLocationAndRotation(100.*P+FVector(0,0,(Height-120)*.5),Along.Rotation());
            Hit->SetCollisionProfileName(TEXT("BlockAll"));
            Hit->RegisterComponent();
        };
        if(Stop.Kind==EStop::Gauge){
            for(double U:{-1.8,1.8}) Block(Centre+U*Along,17,17,492);
        }else if(Stop.Kind==EStop::Shelter) Block(Centre,188,155,350);
        else if(Stop.Kind==EStop::Votive) Block(Centre,88,88,175);
        else Block(Centre,109,73,126);
    }
}
