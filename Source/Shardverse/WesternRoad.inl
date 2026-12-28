// Included once in DressCoast, before the batch upload. The clerk's wagons
// follow the wedding rings west. Beyond the register only the tide posts remain.
{
    using namespace Western;
    // Avoid trees through roofs and boulders on the cart beds. Filter only
    // existing scatter, before adding the twelve authored groups.
    TArray<FVector> Clearings;
    for(const FStop& Stop:Stops){
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Direction(Stop.Course));
        Clearings.Add((RoadPoint(Stop.Course)+Across*(10.5*Stop.Side))*100.);
    }
    for(auto* Set:{Birch,BirchAlt,Broadleaf,BroadleafAlt,Pine,Elm,OakTree,Stone,Moss,Cliff}){
        if(!Set) continue;
        const double Radius=Set==Cliff ? 1350. : 620.;
        Batches.FindChecked(Set).RemoveAll([&](const FTransform& Instance){
            const FVector P=Instance.GetLocation();
            if(P.X>-12000. || P.Y<28000.) return false;
            for(const FVector& C:Clearings)
                if(FVector::DistSquared2D(C,P)<Radius*Radius) return true;
            return false;
        });
    }

    auto* Plinth=Scatter(TEXT("/Engine/BasicShapes/Cube"),true);
    Plinth->SetMaterial(0,Finish(TEXT("Block")));
    Plinth->SetCullDistances(12500,18000);
    auto* Shelter=Scatter(TEXT("/Game/StylizedProvencal/Meshes/SM_House_Barn"),true);
    if(Shelter) Shelter->SetCullDistances(13000,18000);
    auto OptionalMesh=[](const TCHAR* Local,const TCHAR* Shared){
        auto* Model=FPackageName::DoesPackageExist(Local)?LoadObject<UStaticMesh>(nullptr,Local):nullptr;
        return Model?Model:LoadObject<UStaticMesh>(nullptr,Shared);
    };
    // Cart and stall keep their authored material slots. Neither material
    // requires an instancing flag on a fresh marketplace install.
    auto* CartMesh=OptionalMesh(TEXT("/Game/StylizedProvencal/Meshes/SM_Cart"),
        TEXT("/Game/Bellwater/Market/cart/StaticMeshes/cart"));
    auto* StallMesh=Shelter?nullptr:LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/Bellwater/Market/market_stand_1/StaticMeshes/market_stand_1"));
    FRandomStream Wildflowers(61241);
    int GaugeNumber=0;
    for(const FStop& Stop:Stops){
        const FVector Along=Direction(Stop.Course);
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Along)*Stop.Side;
        const FVector Centre=RoadPoint(Stop.Course)+Across*10.5;
        const FRotator Facing=Along.Rotation();
        auto Foot=[&](double U,double V,double Lift=0.){
            FVector P=Centre+Along*U+Across*V;
            P.Z=SettlementGround(P.X,P.Y)+Lift;
            return P*100.;
        };
        // Seat every object at the bottom of its mesh bounds, including
        // fallback assets with different origin points and import units.
        auto Fit=[&](FSet* Set,UStaticMesh* Single,FVector Base,double Span,FRotator Rotation){
            UStaticMesh* Mesh=Single;
            if(Set) Mesh=Set->GetStaticMesh();
            if(!Mesh) return;
            const FBoxSphereBounds Bounds=Mesh->GetBounds();
            const double Diameter=2.*FMath::Max(Bounds.BoxExtent.X,Bounds.BoxExtent.Y);
            if(Diameter<.01) return;
            const double Scale=Span/Diameter;
            const FVector Heel=Bounds.Origin-FVector(0,0,Bounds.BoxExtent.Z);
            const FTransform Pose(Rotation,Base-Rotation.RotateVector(Heel*Scale),FVector(Scale));
            if(Set){
                Batches.FindChecked(Set).Add(Pose);
            }else{
                auto* View=NewObject<UStaticMeshComponent>(Land);
                View->SetupAttachment(Land->GetRootComponent());
                View->SetMobility(EComponentMobility::Static);
                View->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                View->SetCanEverAffectNavigation(false);
                View->SetStaticMesh(Mesh);
                View->SetRelativeTransform(Pose);
                View->SetCullDistance(17500);
                View->RegisterComponent();
            }
        };
        auto Terrace=[&](double Width){
            double High=Foot(0,0).Z,Low=High;
            for(int U=-3;U<=3;++U){
                for(int V=-3;V<=3;++V){
                    const double Z=Foot(U*Width/600.,V*Width/600.).Z;
                    Low=FMath::Min(Low,Z);
                    High=FMath::Max(High,Z);
                }
            }
            const double Cap=High+9.,Base=Low-24.;
            const FVector Top(Centre.X*100.,Centre.Y*100.,Cap);
            Batches.FindChecked(Plinth).Emplace(Facing,Top-FVector(0,0,(Cap-Base)*.5),
                FVector(Width,Width,Cap-Base)/100.);
            return Top;
        };
        const bool Wreck=Stop.Kind==EStop::Wreck;
        if(Stop.Kind==EStop::Wain || Wreck){
            // Wheels sit on the slope itself. The wreck leans into the bank.
            FVector Up=FVector::CrossProduct(Foot(1,0)-Foot(-1,0),Foot(0,1)-Foot(0,-1)).GetSafeNormal();
            if(Up.Z<0) Up=-Up;
            FRotator Tilt=FRotationMatrix::MakeFromXZ(Along.RotateAngleAxis(Wreck?32.:-6.,FVector::UpVector),Up).Rotator();
            if(Wreck) Tilt.Roll+=17.;
            Fit(nullptr,CartMesh,Foot(0,0,Wreck?.07:-.03),248,Tilt);
            for(int I=0;I<4;++I){
                const FVector Cargo=Foot(2.2+.61*I,(I%2?.25:-.62)-I*.21,-.08);
                Fit(I%2 && Jar?Jar:Barrel?Barrel:Stone,nullptr,Cargo,I%2?45.:71.,Facing);
            }
        }else if(Stop.Kind==EStop::Shelter){
            const FVector Deck=Terrace(445.);
            Fit(Shelter,StallMesh,Deck-FVector(0,0,3),412,Facing);
            for(int I=0;I<3;++I)
                Fit(Barrel?Barrel:Stone,nullptr,Deck+Along*(I*83.-82.)+Across*82.,72.,Facing);
            Fit(Jar?Jar:Bush,nullptr,Foot(-2.78,-.9,-.07),72.,Facing);
        }else if(Stop.Kind==EStop::Votive){
            const FVector Deck=Terrace(275.);
            Fit(Shrine,nullptr,Deck-FVector(0,0,3),248.,Facing);
            // Every shrine carries two offerings. One cup is always dark.
            for(double U:{-1.,1.}){
                const FVector Cup=Deck+Along*(U*94.)-Across*109.;
                Put(1,Cup+FVector(0,0,19),{24,24,38},Brass);
                Put(2,Cup+FVector(0,0,42),{18,18,24},U==Stop.Side?Glass:Slate);
                Fit(Cypress?Cypress:Pine,nullptr,Foot(U*3.,1.8,-.32),207.,Facing);
            }
        }else{
            // A higher band of pale salt survives on each successive marker.
            const double Tide=135.+(++GaugeNumber)*78.;
            const FVector Start=Foot(-1.8,0,-.36),End=Foot(1.8,0,-.36);
            for(const FVector& Post:{Start,End}){
                Put(1,Post+FVector(0,0,264),{34,34,528},Oak);
                for(int H=100;H<=450;H+=50)
                    Put(1,Post+FVector(0,0,H),{39,39,6},Brass);
                Put(1,Post+FVector(0,0,Tide),{42,42,28},Limestone);
                Fit(Moss?Moss:Stone,nullptr,Post,144.,Facing);
            }
            Beam(Start+FVector(0,0,492),End+FVector(0,0,492),25.,Wood);
            for(int I=0;I<5;++I){
                const double Drop=71.+I*14.;
                const FVector Flag=FMath::Lerp(Start,End,(I+1)/6.)+FVector(0,0,487.-Drop*.5);
                Put(0,Flag,{41,4,Drop},I==2?Clay:Sea,Facing);
            }
        }
        // Amber waylights remain visible after dusk without extra light actors.
        const FVector Wick=Foot(-3.6,-2.7,-.17);
        Put(1,Wick+FVector(0,0,131),{17,17,262},Oak);
        Put(1,Wick+FVector(0,0,281),{26,26,41},Glass);
        Put(3,Wick+FVector(0,0,314),{56,56,26},Slate);
        for(int I=0;I<14;++I){
            const double U=Wildflowers.FRandRange(-4.2f,4.2f);
            const double V=Wildflowers.FRandRange(-3.5f,-2.5f);
            Fit(I%4==0?Fern:Stop.Side>0?Iris:Poppy,nullptr,Foot(U,V,-.06),
                Wildflowers.FRandRange(32.f,74.f),FRotator(0,Wildflowers.FRandRange(0.f,360.f),0));
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Bellwater west: %d roadside groups, %d high-water gauges"),Clearings.Num(),GaugeNumber);
}
