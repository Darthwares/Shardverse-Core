// Heath follows the contours between the short grass and the high canopy.
// Keep the random stream independent of installed foliage and village gardens.
{
    FSet* Heath=Scatter(TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Bush_2"),true);
    if(Heath){
        auto* Leaf=UMaterialInstanceDynamic::Create(Heath->GetStaticMesh()->GetMaterial(0),Land);
        Leaf->SetVectorParameterValue(TEXT("Bottom Color"),FLinearColor(.021,.022,.008));
        Leaf->SetVectorParameterValue(TEXT("Top Color"),FLinearColor(.142,.108,.033));
        Leaf->SetVectorParameterValue(TEXT("Subsurface Color"),FLinearColor(.068,.058,.015));
        Heath->SetMaterial(0,Leaf);
    }else if(Bush){
        Heath=Scatter(TEXT("/Game/Bellwater/Market/Bush_Common_Flowers/StaticMeshes/Bush_Common_Flowers"),true);
        // Keep flowers in the gardens. The exposed hills use the leaf finish throughout.
        for(int I=0;I<Heath->GetNumMaterials();++I){
            auto* Leaf=Heath->GetMaterial(I);
            if(Leaf && Leaf->GetName().Contains(TEXT("Leaves"))){
                for(int J=0;J<Heath->GetNumMaterials();++J) Heath->SetMaterial(J,Leaf);
                break;
            }
        }
    }
    if(Heath && Stone){
        Heath->SetAffectDistanceFieldLighting(false);
        Heath->SetWorldPositionOffsetDisableDistance(1800);
        Heath->SetCullDistances(16500,22500);
        FRandomStream Wind(14487);
        auto Range=[&](float A,float B){return Wind.FRandRange(A,B);};
        int Groves=0;
        for(int I=0;I<6500;++I){
            const double X=Range(-1750,1750),Y=Range(-1750,1750);
            if(!Vacant(X,Y,22.) || Coast::Orchard::Reserve(X,Y)) continue;
            const double H=SettlementGround(X,Y);
            if(H<3.) continue;
            const double DX=SettlementGround(X+1,Y)-SettlementGround(X-1,Y);
            const double DY=SettlementGround(X,Y+1)-SettlementGround(X,Y-1);
            const double Grade=FMath::Sqrt(DX*DX+DY*DY)*.5;
            if(Grade>.78 || Grade<.07 || Coast::Vein(X,Y,62)<.39) continue;
            const double Angle=FMath::Atan2(DY,DX);
            const double A=FMath::Cos(Angle),B=FMath::Sin(Angle);
            const int Reach=Wind.RandRange(2,6);
            for(int J=-Reach;J<=Reach;++J){
                const double Along=J*1.88+Range(-.8,.8), Cross=Range(-1.65,1.65);
                const double U=X-B*Along+A*Cross,V=Y+A*Along+B*Cross;
                if(!Vacant(U,V,19.) || Coast::Orchard::Reserve(U,V)) continue;
                const double Z=SettlementGround(U,V);
                if(Z<1.) continue;
                const double Size=Range(1.25,3.4)*(1.-.49*FMath::Abs(double(J)/Reach));
                PlaceWild(Heath,U,V,Z,Size,Size*.31,Range(0,360));
                if(!J && Range(0,1)<.29 && Grade<.51)
                    PlaceWild(Z>125.?Pine:Elm,U,V,Z,Range(4.,9.),.46,Range(0,360));
            }
            ++Groves;
        }
        const int Regional=Batches.FindChecked(Heath).Num();
        // Old field boundaries on the hillside beside Kin Orchard. Low courses of
        // stone break at a footpath. The planting runs out before the fifteenth tree.
        const int Start=Batches.FindChecked(Stone).Num();
        for(int Row=0;Row<4;++Row){
            for(int I=0;I<47;++I){
                const double X=-70.-Row*10.2-Row*Row*.86-2.35*FMath::Sin((.088+.017*Row)*I+Row);
                if((Row==2 && I>24) || (Row==3 && I<14) || (Row==0 && I>35)) continue;
                const double Y=1105.+I*.81;
                if(Coast::Orchard::Reserve(X,Y) || FMath::Abs(Y-(1117.-Row*.55))<1.65 || Coast::Trail(X,Y)<8. ||
                   FVector::Dist2D(FVector(X,Y,0),Outposts[1])<26.) continue;
                const double H=SettlementGround(X,Y);
                if(Range(0,1)>.13){
                    const double Size=Range(.48,.84);
                    PlaceWild(Stone,X,Y,H,Size,.49*Size,Range(-14.,14.));
                }
                if(Wind.FRand()>(Row%2==0?.77:.38)) continue;
                const double U=X-Range(.42,1.25), V=Y+Range(-.4,.4);
                const double Size=Range(.65,1.95);
                PlaceWild(Heath,U,V,SettlementGround(U,V),Size,.23*Size,Range(0,360));
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Reach heath %d groves %d shrubs %d orchard bushes %d stones %s"),
            Groves,Regional,Batches.FindChecked(Heath).Num()-Regional,Batches.FindChecked(Stone).Num()-Start,
            *Heath->GetStaticMesh()->GetName());
        // Young trees and low stones break up the view across the road
        // from the hives. Retain the open dip between the two groves.
        for(auto Foot:{FVector(-34,1107,7),FVector(-29,1105,4),FVector(-20,1113,9),
                       FVector(-14,1115,6),FVector(-24,1137,5),FVector(-19,1140,8)}){
            if(Coast::Trail(Foot.X,Foot.Y)<9.) continue;
            PlaceWild(Foot.Z>6.?OakTree:Elm,Foot.X,Foot.Y,SettlementGround(Foot.X,Foot.Y),
                      Foot.Z,.32,Range(0,360));
            for(int J=0;J<17;++J){
                const double X=Foot.X+Range(-4,4),Y=Foot.Y+Range(-6,6);
                if(Coast::Trail(X,Y)<7.) continue;
                const double Size=Range(.72,2.25);
                PlaceWild(J%4?Heath:Stone,X,Y,SettlementGround(X,Y),Size,Size*(J%4?.25:.65),Range(0,360));
            }
        }
    }
}
