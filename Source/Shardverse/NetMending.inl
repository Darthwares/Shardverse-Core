// Nessa's line is a shared repair. Neither step grants personal equipment.
namespace Mending {
FVector Reel(int Step){
    if(Step==0)
        return Ferry::Point(-2.9,-1.4)*100.+Ferry::Bearing.RotateVector({0,34,126});
    const double X=Outposts[1].X+7.55,Y=Outposts[1].Y+9.75;
    return FVector(X*100.,Y*100.,SettlementGround(X,Y)*100.+115.);
}
bool Reach(const ATidekeeper* P,const ATideState* S,int Step){
    if(!P || !S || !P->Health || P->bWisp || S->bInvalidHistory ||
        S->MendingStep!=Step || Step<0 || Step>=2) return false;
    const auto Here=P->GetActorLocation(), Target=Reel(Step);
    return Tide::Mend(S->Signals,Step,FVector::Dist(Here,Target)) &&
        !P->GetWorld()->LineTraceTestByChannel(Here,Target,ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(FerryReel),false,P));
}
void Rig(AActor* Streets,AActor* Loose,AActor* Ready,AActor* Caught){
    const auto Wind=Reel(1);
    auto* Upright=Shape(Streets,TEXT("Cylinder"),Wind+FVector(28,0,-42),{24,24,192},Clay,true);
    if(Streets->GetNetMode()==NM_DedicatedServer){
        Upright->SetVisibility(false);
        return;
    }
    Upright->SetMaterial(0,Finish(TEXT("Timber")));
    for(int Step:{0,1}){
        const auto Hub=Reel(Step);
        const auto Facing=Step==0?FRotator(0,34,0):FRotator(0,180,0);
        auto Part=[&](AActor* Owner,const TCHAR* Mesh,FVector Offset,FVector Size,FLinearColor Colour){
            auto* C=Shape(Owner,Mesh,Hub+Facing.RotateVector(Offset),Size,Colour);
            C->SetRelativeRotation(Facing);
            C->SetCullDistance(9500);
            return C;
        };
        // A brass crank and paired wooden flanges around the blue winding.
        for(double Z:{-27.,27.}){
            Part(Streets,TEXT("Cylinder"),{0,0,Z},{53,53,8},Clay)->SetMaterial(0,Finish(TEXT("Timber")));
            Part(Streets,TEXT("Cylinder"),{0,0,Z+2},{54,54,3},Gold);
        }
        Part(Streets,TEXT("Cylinder"),{0,0,0},{23,23,75},Ink);
        Part(Streets,TEXT("Cube"),{0,16,38},{7,41,6},Gold);
        Part(Streets,TEXT("Cylinder"),{0,34,46},{8,8,20},Clay);
        auto* Active=Step==0?Loose:Ready;
        for(int I=-3;I<=3;++I){
            auto* Coil=Part(Active,TEXT("Cylinder"),{0,0,I*6.5},{44,44,6.2},Teal);
            if(!I) Coil->SetMaterial(0,Finish(TEXT("Lantern")));
        }
    }
    // Two catches of three flank the long seventh fish on the centre knot.
    auto* Fish=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Bellwater/Vows/ShoreFish/StaticMeshes/ShoreFish"));
    const auto Net=[](double Y){
        const double X=Outposts[1].X+9;
        return FVector(X,Y,SettlementGround(X,Y)-.18)*100.;
    };
    const auto A=Net(Outposts[1].Y+3), B=Net(Outposts[1].Y+10);
    for(int Dye=0;Dye<2;++Dye){
        auto* Batch=NewObject<UInstancedStaticMeshComponent>(Caught);
        Batch->SetupAttachment(Caught->GetRootComponent());
        Batch->SetMobility(EComponentMobility::Static);
        Batch->SetStaticMesh(Fish);
        Batch->SetMaterial(0,Finish(Dye?TEXT("FishLagoon"):TEXT("FishCoral")));
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCullDistances(8500,12000);
        Batch->SetWorldPositionOffsetDisableDistance(5100);
        for(int J=-3;J<=3;++J){
            if((FMath::Abs(J)%2)!=Dye) continue;
            const double U=.5+J*.136;
            const FVector Knot=FMath::Lerp(A,B,U)+FVector(0,0,315.-45.*FMath::Sin(PI*U));
            auto* Tie=Shape(Caught,TEXT("Cube"),Knot-FVector(24,0,1),{57,4,4},Gold);
            Tie->SetCullDistance(12000);
            Batch->AddInstance(FTransform(FRotator(0,90+J*3,0),Knot-FVector(48,0,2),FVector(J==0?1.12:.83)));
        }
        Batch->RegisterComponent();
    }
}
bool Visible(const ATideState* S){
    if(S->MendingViews.Num()!=3) return false;
    for(int I=0;I<3;++I){
        auto* View=S->MendingViews[I].Get();
        if(!View || View->IsHidden()==(S->Signals>0 && I==S->MendingStep)) return false;
    }
    TInlineComponentArray<UInstancedStaticMeshComponent*> Sets(S->MendingViews[2].Get());
    int Count=0;
    for(auto* Set:Sets){
        if(!Set->GetStaticMesh() || !Set->GetMaterial(0) || !Set->IsRegistered()) return false;
        Count+=Set->GetInstanceCount();
    }
    return Count==7;
}
}
