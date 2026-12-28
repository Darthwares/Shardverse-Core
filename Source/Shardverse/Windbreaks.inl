// Folds of scrub follow the contours above the paths. Keep silhouettes low
// around the passes. Grow birch along the wet gullies and pine on exposed ridges.
{
    const TCHAR* HazelPath=TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Bush_1");
    auto* Hazel=Scatter(HazelPath,true);
    if(Hazel){
        auto* SaltLeaf=UMaterialInstanceDynamic::Create(Hazel->GetStaticMesh()->GetMaterial(0),Land);
        SaltLeaf->SetVectorParameterValue(TEXT("Bottom Color"),FLinearColor(.037,.05,.014));
        SaltLeaf->SetVectorParameterValue(TEXT("Top Color"),FLinearColor(.186,.221,.063));
        SaltLeaf->SetVectorParameterValue(TEXT("Subsurface Color"),FLinearColor(.118,.129,.04));
        Hazel->SetMaterial(0,SaltLeaf);
    }
    if(!Hazel) Hazel=Scatter(TEXT("/Game/Bellwater/Market/Bush_Common_Flowers/StaticMeshes/Bush_Common_Flowers"),true);
    if(Hazel){
        Hazel->SetCastShadow(true);
        Hazel->SetAffectDistanceFieldLighting(false);
        Hazel->SetCullDistances(9700,14600);
        Hazel->SetWorldPositionOffsetDisableDistance(2400);
        FRandomStream Gust(4147);
        int Belts=0,Shrubs=0;
        auto Edge=[&](double X,double Y){
            if(!Vacant(X,Y,17.) || Coast::Orchard::Reserve(X,Y)) return false;
            if(X<-120 && Y>265){
                for(const auto& Stop:Western::Stops){
                    const FVector C=Western::RoadPoint(Stop.Course);
                    if(FMath::Square(C.X-X)+FMath::Square(C.Y-Y)<20.*20.) return false;
                }
            }
            return true;
        };
        auto Banks=[&](auto Route,double From,double To){
            for(double T=From;T<To;T+=Gust.FRandRange(17,33)){
                const FVector Road=Route(T);
                const FVector Side=FVector::CrossProduct((Route(T+1)-Road).GetSafeNormal(),FVector::UpVector);
                const FVector P=Road+Side*(Gust.FRandRange(24,102)*(Gust.FRand()>.5?1.:-1.));
                if(!Edge(P.X,P.Y)) continue;
                const double DX=SettlementGround(P.X+2,P.Y)-SettlementGround(P.X-2,P.Y);
                const double DY=SettlementGround(P.X,P.Y+2)-SettlementGround(P.X,P.Y-2);
                const FVector Slope=FVector(DX,DY,0).GetSafeNormal();
                const FVector Along=FVector(-Slope.Y,Slope.X,0);
                if(Slope.IsNearlyZero()) continue;
                const double Phase=Gust.FRand()*2*PI;
                const int Reach=Gust.RandRange(4,10);
                for(int J=-Reach;J<=Reach;++J){
                    const double Run=J*2.22+Gust.FRandRange(-.82,.82);
                    const FVector Q=P+Along*Run+Slope*(3*FMath::Sin(Phase+Run*.16)+Gust.FRandRange(-2,2));
                    if(!Edge(Q.X,Q.Y)) continue;
                    const double H=SettlementGround(Q.X,Q.Y);
                    if(H<1.2 || Gust.FRand()<.12) continue;
                    const double SX=SettlementGround(Q.X+1,Q.Y)-SettlementGround(Q.X-1,Q.Y);
                    const double SY=SettlementGround(Q.X,Q.Y+1)-SettlementGround(Q.X,Q.Y-1);
                    if(SX*SX+SY*SY>2.56) continue;
                    const double Fade=1.-.48*FMath::Abs(double(J)/Reach);
                    const double Height=Gust.FRandRange(1.05,2.9)*Fade;
                    PlaceWild(Hazel,Q.X,Q.Y,H,Height,Height*.23,Gust.FRand()*360);
                    ++Shrubs;
                    if(J%4==0 && Gust.FRand()<.68){
                        const auto Species=H>118?Pine:BirchAlt?BirchAlt:Elm;
                        const FVector Tree=Q+Slope*2.75;
                        if(Edge(Tree.X,Tree.Y))
                            PlaceWild(Species,Tree.X,Tree.Y,SettlementGround(Tree.X,Tree.Y),Gust.FRandRange(5,11)*Fade,.36,Gust.FRand()*360);
                    }
                }
                ++Belts;
            }
        };
        Banks([](double T){return FVector(-T,Coast::Ridge(-T),0);},96,1480);
        Banks([](double T){return FVector(Coast::Strand(T),T,0);},100,1500);
        Banks([](double T){return FVector(-T,Coast::Fork(-T),0);},80,1160);
        Banks([](double T){return FVector(-1160,T,0);},Coast::Ridge(-1160),Coast::Fork(-1160));
        // Remnants of the old snow fences. Three drifts leave a break
        // above the wreck and reappear on the sheltered face at Windward.
        auto Drift=[&](double X,double Y,double Bearing,int Patches){
            const FVector Run=FRotator(0,Bearing,0).Vector();
            const FVector Across=FVector::CrossProduct(FVector::UpVector,Run);
            for(int K=0;K<Patches;++K){
                const FVector C=FVector(X,Y,0)+Run*(K*7.4)+Across*(4.*FMath::Sin(K*.9));
                if(!Edge(C.X,C.Y)) continue;
                const double Crown=Gust.FRandRange(3.5,8.6);
                if(K%3!=1)
                    PlaceWild(Pine,C.X,C.Y,SettlementGround(C.X,C.Y),Crown,.46,Gust.FRand()*360);
                for(int J=0;J<13;++J){
                    const FVector P=C+Run*Gust.FRandRange(-4,4)+Across*Gust.FRandRange(-3.5,3.5);
                    if(!Edge(P.X,P.Y)) continue;
                    const double H=SettlementGround(P.X,P.Y);
                    const double Rise=Gust.FRandRange(1.,2.8);
                    PlaceWild(Hazel,P.X,P.Y,H,Rise,Rise*.29,Gust.FRand()*360);
                    ++Shrubs;
                }
                ++Belts;
            }
        };
        Drift(-707,Coast::Ridge(-707)-33,156,6);
        Drift(-716,Coast::Ridge(-716)-57,145,10);
        Drift(-769,Coast::Ridge(-769)-41,138,6);
        Drift(-744,Coast::Fork(-744)+31,206,6);
        Drift(-754,Coast::Fork(-754)+54,208,9);
        Drift(-801,Coast::Fork(-801)+30,193,4);
        UE_LOG(LogTemp,Display,TEXT("Bellwater windbreaks %d beds %d shrubs"),Belts,Shrubs);
    }
}
