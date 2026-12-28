// Deterministic scenery. Collision is built separately so the server skips all decorative instances.
void DressCoast(AActor* Land)
{
    if(Land->GetNetMode()==NM_DedicatedServer) return;
    FRandomStream R(78402);
    auto Rand=[&](float A,float B){return R.FRandRange(A,B);};
    const FLinearColor Oak(.123,.047,.024),Wood(.33,.145,.052), Slate(.13,.18,.23), Brass(.8,.396,.071),
        Sea(.023,.185,.187), Limestone(.63,.52,.38),Glass(1,.65,.16);
    TMap<uint64,UInstancedStaticMeshComponent*> Groups;
    const TCHAR* Types[]={TEXT("Cube"),TEXT("Cylinder"),TEXT("Sphere"),TEXT("Cone")};
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
    auto Put=[&](int Kind,FVector P,FVector Size,FLinearColor C,FRotator Rot=FRotator::ZeroRotator){
        uint64 Key=(uint64(Kind)<<32)|C.ToFColorSRGB().ToPackedARGB();
        auto*& Group=Groups.FindOrAdd(Key);
        if(!Group){
            Group=NewObject<UInstancedStaticMeshComponent>(Land);
            Group->SetupAttachment(Land->GetRootComponent());
            Group->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*(FString(TEXT("/Engine/BasicShapes/"))+Types[Kind])));
            Group->SetMobility(EComponentMobility::Static);
            Group->SetCullDistances(20000,30000);
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetCanEverAffectNavigation(false);
            auto* Surface=UMaterialInstanceDynamic::Create(Mat,Group);
            Surface->SetVectorParameterValue(TEXT("Color"),C);
            Group->SetMaterial(0,C==Glass?Finish(TEXT("Lantern")):
                C==Oak || C==Wood ? Finish(TEXT("Timber")) : Surface);
        }
        Group->AddInstance(FTransform(Rot,P,Size/100.));
    };
    auto Beam=[&](FVector A,FVector B,float Width,FLinearColor C){
        Put(0,(A+B)/2,{(B-A).Size(),Width,Width},C,(B-A).Rotation());
    };
    // One upload per species. Cluster the static, region-wide batches for ordinary
    // meshes. Nanite already handles cluster visibility on its own rendering path.
    using FSet = UInstancedStaticMeshComponent;
    TMap<FSet*,TArray<FTransform>> Batches;
    auto Scatter=[&](const TCHAR* Path,bool Regional=false)->FSet*{
        if(!FPackageName::DoesPackageExist(Path)) return nullptr;
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path);
        if(!Mesh) return nullptr;
        FSet* Set=Regional && !Mesh->HasValidNaniteData()
            ? NewObject<UHierarchicalInstancedStaticMeshComponent>(Land)
            : NewObject<FSet>(Land);
        Batches.Add(Set);
        Set->SetupAttachment(Land->GetRootComponent());
        Set->SetMobility(EComponentMobility::Static);
        Set->SetStaticMesh(Mesh);
        Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Set->SetCanEverAffectNavigation(false);
        return Set;
    };
    auto* Trees=Scatter(TEXT("/Game/Bellwater/Grove/Grove/StaticMeshes/Grove"));
    auto* Stone=Scatter(TEXT("/Game/Bellwater/rock_07/rock_07/StaticMeshes/rock_07"),true);
    auto* Brush=Scatter(TEXT("/Game/Bellwater/Brush/Brush/StaticMeshes/Brush"));
    auto* Grass=Scatter(TEXT("/Game/Bellwater/Bank/grass_medium_01/grass_medium_01/StaticMeshes/grass_medium_01_small_a_LOD0"),true);
    auto* Pine=Scatter(TEXT("/Game/Bellwater/Market/Pine_1/StaticMeshes/Pine_1"),true);
    auto* OakTree=Scatter(TEXT("/Game/Bellwater/Market/CommonTree_1/StaticMeshes/CommonTree_1"));
    auto* Elm=Scatter(TEXT("/Game/Bellwater/Market/CommonTree_3/StaticMeshes/CommonTree_3"),true);
    auto* Fern=Scatter(TEXT("/Game/Bellwater/Market/Fern_1/StaticMeshes/Fern_1"),true);
    auto* Bush=Scatter(TEXT("/Game/Bellwater/Market/Bush_Common_Flowers/StaticMeshes/Bush_Common_Flowers"),true);
    auto* Poppy=Scatter(TEXT("/Game/Bellwater/Market/Flower_3_Group/StaticMeshes/Flower_3_Group"),true);
    auto* Iris=Scatter(TEXT("/Game/Bellwater/Market/Flower_4_Group/StaticMeshes/Flower_4_Group"),true);
    if(Brush) Brush->SetCullDistances(3000,4900);
    auto Plant=[&](UInstancedStaticMeshComponent* Set,FVector P,double Scale){
        if(Set) Batches.FindChecked(Set).Emplace(FRotator(0,Rand(0,360),0),P,FVector(Scale));
    };
    // Fab packs stay in the owner's installation. Gameplay never depends on their presence.
    auto* Birch=Scatter(TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Trees/SM_Tree_Birch_1"),true);
    auto* Broadleaf=Scatter(TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Trees/SM_Tree_Broadleaf_1"),true);
    // Second silhouettes share the first pair's prepared trunk and leaf materials.
    auto* BirchAlt=Scatter(TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Trees/SM_Tree_Birch_2"),true);
    auto* BroadleafAlt=Scatter(TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Trees/SM_Tree_Broadleaf_2"),true);
    auto* Field=Scatter(TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Grass_Flowers_Foliage/Meshes/SM_Fol_Plant_1"));
    // Keep contact shadows on the canopy and bushes. Avoid shadow and
    // distance-field work for thousands of grass blades and flower clusters.
    for(auto* Small:{Grass,Field,Fern,Poppy,Iris}) if(Small){
        Small->SetCastShadow(false);
        Small->SetAffectDistanceFieldLighting(false);
        Small->SetCullDistances(2200,3500);
        Small->SetWorldPositionOffsetDisableDistance(1800);
    }
    if(Bush) Bush->SetCullDistances(3000,4900);
    auto* Moss=Scatter(TEXT("/Game/Fab/Megascans/3D/Icelandic_Mossy_Rock_tgykdcnba/High/tgykdcnba_tier_1/StaticMeshes/tgykdcnba_tier_1"),true);
    auto* Roots=Scatter(TEXT("/Game/Fab/Megascans/3D/Nordic_Forest_Ground_Patch_Root_tkwqbbofa/High/tkwqbbofa_tier_1/StaticMeshes/tkwqbbofa_tier_1"));
    auto* Cliff=Scatter(TEXT("/Game/Fab/Megascans/3D/Huge_Nordic_Coastal_Cliff_venrdcgga/High/venrdcgga_tier_1/StaticMeshes/venrdcgga_tier_1"),true);
    auto* Cypress=Scatter(TEXT("/Game/StylizedProvencal/Meshes/SM_Tree_Cypress"));
    auto* Barrel=Scatter(TEXT("/Game/StylizedProvencal/Meshes/SM_Barrel"));
    auto* Jar=Scatter(TEXT("/Game/StylizedProvencal/Meshes/SM_Jar_02"));
    auto* Shrine=Scatter(TEXT("/Game/StylizedProvencal/Meshes/SM_Shrine"));
    auto* Watch=Scatter(TEXT("/Game/StylizedProvencal/Meshes/SM_House_Tower"));
    auto* Barn=Scatter(TEXT("/Game/StylizedProvencal/Meshes/SM_House_Barn"));
    if(!Watch) Watch=Scatter(TEXT("/Game/Bellwater/Market/bell_tower/StaticMeshes/bell_tower"));
    if(!Barn) Barn=Scatter(TEXT("/Game/Bellwater/Market/house_1/StaticMeshes/house_1"));
    if(!Shrine) Shrine=Scatter(TEXT("/Game/Bellwater/Market/well/StaticMeshes/well"));
    for(double Side:{-1.,1.}){
        for(int I=0;I<5;I++){
            const FVector Base(-740.+1520*I,Side*635,1);
            Plant(Roots,Base+FVector(0,-112*Side,1),1.55);
            Plant(Moss,Base+FVector(-138,0,-15),.78);
        }
        for(int I=0;I<96;I++)
            Plant(Field,{Rand(-1000,5500),Side*Rand(338,680),0},Rand(.35,.84));
        for(int I=0;I<6;I++)Plant(Cypress,{-890.+I*1030,Side*1600,0},Rand(.92,1.66));
    }
    for(FVector P:{FVector(140,485,0),FVector(812,-520,0),FVector(1560,550,0),FVector(3210,-770,0)}){
        Plant(Barrel,P,.87);
        Plant(Jar,P+FVector(78,29,0),1.2);
        Plant(Jar,P+FVector(49,-48,0),.85);
    }
    Plant(Shrine,{9420,-518,-4},.74);
    Plant(Shrine,{1960,-396,0},.44);
    const FLinearColor Stones[]={{.44,.37,.29},{.53,.45,.34},{.39,.33,.28},{.48,.42,.37},Limestone};
    for(int Side:{-1,1}){
        double S=Side;
        for(int I=0;I<72;I++){
            double X=I*102.-1500;
            Put(0,{X,S*315,3},{100,30,Rand(12,21)},Stones[R.RandRange(0,4)],{0,Rand(-3,3),0});
            if(I%19==(Side>0?3:12)){
                FVector B(X,S*386,0);
                Put(1,B+FVector(0,0,105),{17,17,210},Oak);
                for(double H:{14.,116.,197.})Put(1,B+FVector(0,0,H),{28,28,12},Brass);
                Put(1,B+FVector(0,0,234),{40,40,56},Glass);
                for(int K=0;K<4;K++) Put(0,B+FRotator(0,K*90.,0).Vector()*20+FVector(0,0,234),{5,5,58},Oak);
                Put(3,B+FVector(0,0,277),{77,77,37},Sea);
                Put(2,B+FVector(0,0,299),{13,13,16},Brass);
            }
        }
        for(int I=0;I<1070;I++)
            Plant(Grass,{Rand(-1500,5940),S*Rand(286,880),0},Rand(1.7,4.2));
        for(int I=0;I<102;I++){
            double X=Rand(-1480,5870);
            Plant(Brush,{X,S*Rand(407,812),-2},Rand(.85,2.2));
            Plant(Stone,{X,S*Rand(340,635),-9},Rand(.5,2.9));
        }
        for(int I=0;I<5;I++)
            Plant(Trees,{-740.+1520*I,S*635,-7},Rand(.52,.74));
        for(int I=0;I<12;I++)
            Plant(I%3==0?Pine:I%3==1?Elm:OakTree,{I*620.-1550,S*(2190.+280*FMath::Sin(I*2.)),0},Rand(1.4,2.3));
        for(int I=0;I<22;I++)
            Plant(Pine,{Rand(-2000,6150),S*Rand(2220,3000),-55},Rand(.8,2.2));
        for(int I=0;I<100;I++){
            const double X=Rand(-1300,5850),Y=S*Rand(358,750);
            Plant(I%2?Fern:Bush,{X,Y,0},Rand(.36,.72));
            for(int J=0;J<4;J++)
                Plant(I%2?Poppy:Iris,{X+Rand(-76,76),Y+Rand(-35,35),0},Rand(.15,.39));
        }
        for(int I=0;I<55;I++)
            Plant(Stone,{Rand(-1600,5800),S*Rand(2030,2900),-70},Rand(16,49));
        for(int I=0;I<7;I++){
            double X=101+I*12;
            double Y=S*(39.+I*6);
            Plant(Cliff,{X*100,Y*100,Coast::Height(X,Y)*100-470},Rand(1.55,3.2));
        }
        for(int I=0;I<12;I++){
            double X=6150+I*231.;
            Put(1,{X,S*183,46},{20,20,137},Oak);
            Put(1,{X,S*183,99},{24,24,12},Brass);
            Beam({X,S*183,90},{X+115,S*183,67},5,Wood);
            Beam({X+115,S*183,67},{X+231,S*183,90},5,Wood);
        }
        // Buttresses, hanging pennants and voussoirs framing the bell.
        for(int I=0;I<13;I++)Put(0,{4000,S*440,42.+I*82},{186,186,79},Stones[I%5]);
        for(double Z:{65.,691.,1025.})Put(0,{4000,S*440,Z},{225,225,35},Slate);
        Put(0,{3890,S*440,486},{10,132,345},Sea);
        Put(0,{3882,S*440,482},{6,65,65},Brass,{0,0,45});
        for(int I=0;I<13;I++){
            double A=(I+.5)*PI/26;
            Put(0,{4000,S*439*FMath::Cos(A),682+439*FMath::Sin(A)},{196,152,52},Stones[I%5],{0,0,-S*A*180/PI});
        }
    }
    // Rubble, storage and a broken screen wall on the old ferry landing.
    for(double Side:{-1.,1.}){
        for(int I=0;I<18;I++){
            const double Angle=I*.157;
            const FVector P(9500+825*FMath::Cos(Angle),Side*825*FMath::Sin(Angle),-42);
            if(P.X<8890)continue;
            Plant(Moss,P,Rand(.68,1.25));
            Plant(Fern,P+FVector(-40,0,35),.65);
        }
        for(int I=0;I<6;I++)
            Plant(Barrel,{9090.+I*87,Side*Rand(485,578),1},Rand(.58,.83));
    }
    // Clear the settlement footprints before placing upland trees and rocks.
    const FVector Sites[]={{-1160,Coast::Ridge(-1160),0},{Coast::Strand(1160),1160,0},{-1160,Coast::Fork(-1160),0}};
    auto InVillage=[&](double X,double Y){
        for(const FVector& Site:Sites)
            if(FMath::Square(X-Site.X)+FMath::Square(Y-Site.Y)<42.*42.) return true;
        return false;
    };
    // Keep the four travel corridors open. Vary tree cover by altitude and drainage.
    for(int I=0;I<41500;I++){
        const double X=Rand(-1820,1820),Y=Rand(-1820,1820);
        const double H=Coast::Height(X,Y),D=Coast::Trail(X,Y);
        if(H<1 || D<8 || X*X+Y*Y<6500 || InVillage(X,Y)) continue;
        const double Density=FMath::Sin(.025*X)+FMath::Cos(.041*Y)+Rand(-1,1);
        FVector P(X*100,Y*100,H*100-78);
        if(Density<-.68){
            if(I%7==1) Plant(Cliff,P-FVector(0,0,280),Rand(.66,1.73));
            continue;
        }
        auto* Species=H>136 ? Pine : (I%3==0 && Birch ? Birch : Broadleaf ? Broadleaf : Elm);
        if(I%5<2 && H<=136){
            if(Species==Birch && BirchAlt) Species=BirchAlt;
            else if(Species==Broadleaf && BroadleafAlt) Species=BroadleafAlt;
        }
        Plant(Species,P,Rand(.85,2.34));
    }
    for(auto* Set:{Birch,BirchAlt,Broadleaf,BroadleafAlt,Pine,Elm,OakTree,Trees,Cypress}) if(Set){
        Set->SetCullDistances(41000,54000);
        Set->SetWorldPositionOffsetDisableDistance(5500);
    }
    if(Cliff) Cliff->SetCullDistances(49000,68000);
    if(Stone) Stone->SetCullDistances(12000,16500);
    if(Shrine) Shrine->SetCullDistances(16000,24000);
    if(Barn) Barn->SetCullDistances(38000,49000);
    if(Watch) Watch->SetCullDistances(65000,84000);
    // Road surfaces follow the same four curves as the terrain. Local tangent aligns each course.
    auto* Path=Scatter(TEXT("/Engine/BasicShapes/Cube"),true);
    Path->SetMaterial(0,Finish(TEXT("Block")));
    Path->SetCullDistances(11000,18000);
    Path->SetCastShadow(false);
    Path->SetAffectDistanceFieldLighting(false);
    auto& Courses=Batches.FindChecked(Path);
    auto Route=[&](auto Point,double From,double To){
        for(double T=From;T<To;T+=2.){
            FVector A=Point(T),B=Point(T+2.);
            A.Z=Coast::Height(A.X,A.Y); B.Z=Coast::Height(B.X,B.Y);
            if(A.Z<-.3) continue;
            if(T>70){
                const FVector Side=FVector::CrossProduct((B-A).GetSafeNormal(),FVector::UpVector).GetSafeNormal();
                auto Verge=[&](UInstancedStaticMeshComponent* Set,double Offset,double Scale,double Sink){
                    auto P=A+Side*Offset;
                    if(Coast::Trail(P.X,P.Y)<2.3 || (Offset*Offset>64. && InVillage(P.X,P.Y))) return;
                    P.Z=Coast::Height(P.X,P.Y);
                    Plant(Set,P*100-FVector(0,0,Sink),Scale);
                };
                const double Sign=Rand(-1,1)>0?1.:-1.;
                const double Density=FMath::Sin(T*.035);
                if(Density>-.75){
                    Verge(Moss,Sign*Rand(4,8),Rand(.51,1.28),20);
                    Verge(Bush,Sign*Rand(3.6,6.9),Rand(.61,1.4),9);
                    Verge(Fern,Sign*Rand(3.1,5.),Rand(.39,.97),6);
                    if(Rand(0,1)<.25) Verge(A.Z>95?Pine:Birch,Sign*Rand(9,28),Rand(.85,1.8),52);
                }
                if(Rand(0,1)<.1) Verge(Stone,-Sign*Rand(4.5,10),Rand(6,14),41);
                for(int I=0;I<3;I++){
                    Verge(Grass,-Sign*Rand(2.45,4.8),Rand(2,5),2);
                    Verge(Density>0?Poppy:Iris,Sign*Rand(2.65,4.1),Rand(.21,.47),6);
                }
            }
            Courses.Emplace((B-A).Rotation(),(A+B)*50-FVector(0,0,7),FVector((B-A).Size()+.18,4.4,.19));
        }
    };
    Route([](double T){return FVector(-T,Coast::Ridge(-T),0);},15,1490);
    Route([](double T){return FVector(Coast::Strand(T),T,0);},7,1520);
    Route([](double T){return FVector(-T,Coast::Fork(-T),0);},0,1160);
    Route([](double T){return FVector(-1160,T,0);},Coast::Ridge(-1160),Coast::Fork(-1160));
    for(const FVector& P:Sites){
        auto House=[&](auto* Set,double X,double Y,double Scale){
            X+=P.X; Y+=P.Y;
            Plant(Set,{X*100,Y*100,Coast::Height(X,Y)*100-40},Scale);
        };
        House(Watch,21,18,1.9);
        House(Barn,-21,26,1.25);
        House(Shrine,10,-10,1);
    }
    for(auto* Set:{Moss,Roots,Barrel,Jar})if(Set)Set->SetCullDistances(6000,11500);
    int32 Total=0, Clustered=0;
    for(auto& Batch:Batches){
        if(Batch.Value.IsEmpty()) continue;
        auto* Set=Batch.Key;
        Set->AddInstances(Batch.Value,false,false,false);
        Set->RegisterComponent();
        Total+=Batch.Value.Num();
        if(Set->IsA<UHierarchicalInstancedStaticMeshComponent>()) Clustered+=Batch.Value.Num();
        UE_LOG(LogTemp,Verbose,TEXT("Bellwater scenery %s %d"),*Set->GetStaticMesh()->GetPathName(),Batch.Value.Num());
    }
    UE_LOG(LogTemp,Display,TEXT("Bellwater scenery: %d instances, %d hierarchical, forest variants %d, Provencal tower %d"),
        Total,Clustered,int32(Birch!=nullptr)+int32(BirchAlt!=nullptr)+int32(Broadleaf!=nullptr)+int32(BroadleafAlt!=nullptr),
        Watch && Watch->GetStaticMesh()->GetName()==TEXT("SM_House_Tower") ? 1 : 0);
    for(auto& Pair:Groups)Pair.Value->RegisterComponent();
}


// Ground footprints use centimetres. Keep collision cheap and identical on both peers.
void Market(AActor* Land)
{
    const bool bRender=Land->GetNetMode()!=NM_DedicatedServer;
    int Site=0,LocalHouses=0;
    auto Place=[&](const TCHAR* Id,FVector P,double Yaw,double Scale,FVector HalfSize,const TCHAR* Local=nullptr){
        const FRotator Rot(0,Yaw,0);
        auto* Hit=NewObject<UBoxComponent>(Land,FName(*FString::Printf(TEXT("Foundation_%d"),Site++)));
        Hit->SetNetAddressable();
        Hit->SetupAttachment(Land->GetRootComponent());
        Hit->SetMobility(EComponentMobility::Static);
        Hit->SetBoxExtent(HalfSize*Scale);
        Hit->SetRelativeLocationAndRotation(P+FVector(0,0,HalfSize.Z*Scale),Rot);
        Hit->SetCollisionProfileName(TEXT("BlockAll"));
        Hit->RegisterComponent();
        if(!bRender) return;
        auto* Model=NewObject<UStaticMeshComponent>(Land);
        Model->SetupAttachment(Land->GetRootComponent());
        Model->SetMobility(EComponentMobility::Static);
        Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Model->SetCanEverAffectNavigation(false);
        // These individual facades retain their authored multi-material slots.
        // Fit the eaves to the shared footprint regardless of source units or pivot.
        auto* House=Local && FPackageName::DoesPackageExist(Local) ? LoadObject<UStaticMesh>(nullptr,Local) : nullptr;
        if(House && House->GetBounds().BoxExtent.GetMin()>0.01){
            const FBoxSphereBounds Bounds=House->GetBounds();
            const FVector Extent=Bounds.BoxExtent;
            const FVector Bottom=Bounds.Origin-FVector(0,0,Extent.Z);
            const FVector Target=HalfSize*Scale*1.09;
            const FVector Fit(Target.X/Extent.X,Target.Y/Extent.Y,FMath::Sqrt(Target.X*Target.Y/(Extent.X*Extent.Y)));
            Model->SetStaticMesh(House);
            Model->SetRelativeTransform(FTransform(Rot,P-Rot.RotateVector(Bottom*Fit)-FVector(0,0,4),Fit));
            ++LocalHouses;
        }else{
            const FString Path=FString::Printf(TEXT("/Game/Bellwater/Market/%s/StaticMeshes/%s"),Id,Id);
            Model->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
            Model->SetRelativeTransform(FTransform(Rot,P,FVector(Scale)));
        }
        Model->RegisterComponent();
    };
    Place(TEXT("inn"),{680,-1290,0},84,2.84,{162,165,116});
    Place(TEXT("blacksmith"),{1400,1310,0},-87,2.84,{125,132,100});
    Place(TEXT("well"),{1820,-620,0},-30,3.1,{30,30,64});
    Place(TEXT("cart"),{260,481,0},-41,2.8,{21,30,27});
    Place(TEXT("market_stand_1"),{1060,-550,0},94,2.65,{39,47,42});
    Place(TEXT("market_stand_2"),{1820,543,0},-93,2.8,{23,46,41});
    Place(TEXT("market_stand_1"),{2630,650,0},-78,2.55,{39,47,42});
    Place(TEXT("cart"),{3160,-555,0},12,2.4,{21,30,27});
    Place(TEXT("bell_tower"),{5110,-1140,0},-12,4.4,{83,86,172});
    Place(TEXT("bell_tower"),{9890,445,0},30,3.1,{83,86,172});
    const TCHAR* Round=TEXT("/Game/StylizedProvencal/Meshes/SM_House_01");
    const TCHAR* Gable=TEXT("/Game/StylizedProvencal/Meshes/SM_House_02");
    for(double S:{-1.,1.}){
        Place(TEXT("house_1"),{-670,S*1180,0},-S*90,3.3,{95,107,110},S<0 ? Round : Gable);
        Place(TEXT("house_1"),{2820,S*1310,0},-S*82,3.8,{95,107,110},S<0 ? Gable : Round);
    }
    if(bRender) UE_LOG(LogTemp,Display,TEXT("Bellwater market: %d Provencal house placements"),LocalHouses);
    if(bRender)
        if(auto* Motes=LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/Variant_Horror/Blueprints/Light/Assets/NS_DustMote")))
            for(int I=0;I<5;I++)
                UNiagaraFunctionLibrary::SpawnSystemAtLocation(Land,Motes,{I*990.,I%2?185.:-185.,175});
}
