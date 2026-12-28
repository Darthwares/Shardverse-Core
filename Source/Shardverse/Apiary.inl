// The beekeeper tells the hives every name spoken at the market bell.
namespace Apiary {
FVector Base(int I){
    return OrchardArt::Foot(-78.+(I==0?0.:.57),1113.+I*2.45);
}
void Build(AActor* Land){
    for(int I=-1;I<=1;++I){
        const auto P=Base(I);
        // One shared collision box per hive. Match the stool and the rotation of the landing board.
        const FRotator Facing(0,-I*18.,0);
        auto* Body=NewObject<UBoxComponent>(Land,FName(*FString::Printf(TEXT("Skep_%d"),I+1)));
        Body->SetNetAddressable();
        Body->SetupAttachment(Land->GetRootComponent());
        Body->SetMobility(EComponentMobility::Static);
        Body->SetRelativeLocationAndRotation(P+FVector(0,0,86),Facing);
        Body->SetBoxExtent(FVector(49,47,110));
        Body->SetCollisionProfileName(TEXT("BlockAll"));
        Body->SetCanEverAffectNavigation(false);
        Body->RegisterComponent();
        if(Land->GetNetMode()==NM_DedicatedServer) continue;
        auto* Hive=NewObject<UStaticMeshComponent>(Land);
        Hive->SetupAttachment(Land->GetRootComponent());
        Hive->SetMobility(EComponentMobility::Static);
        Hive->SetRelativeLocationAndRotation(P,Facing);
        Hive->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Bellwater/Skep/Skep/StaticMeshes/Skep")));
        Hive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Hive->SetCanEverAffectNavigation(false);
        Hive->SetCullDistance(16000);
        Hive->RegisterComponent();
        if(!Hive->GetStaticMesh() || !Hive->GetMaterial(0) || Hive->GetMaterial(0)->GetName()!=TEXT("M_Skep"))
            UE_LOG(LogTemp,Error,TEXT("Missing orchard hive or weave"));
    }
}
void Return(AActor* Memorial){
    auto* Swarm=NewObject<UInstancedStaticMeshComponent>(Memorial);
    Swarm->SetupAttachment(Memorial->GetRootComponent());
    Swarm->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere")));
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Bellwater/Skep/M_Goldwing"));
    if(!Glow){ UE_LOG(LogTemp,Error,TEXT("Missing Goldwing flight")); return; }
    Swarm->SetMaterial(0,Glow);
    Swarm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Swarm->SetCanEverAffectNavigation(false);
    Swarm->SetCastShadow(false);
    Swarm->SetAffectDistanceFieldLighting(false);
    Swarm->SetCullDistances(2400,3600);
    Swarm->SetBoundsScale(2.f);
    Swarm->InstancingRandomSeed=1831;
    FRandomStream Wings(818);
    for(int I=-1;I<=1;++I){
        const auto Gate=Base(I)+FRotator(0,-I*18.,0).Vector()*104+FVector(0,0,88);
        for(int J=0;J<12;++J){
            const auto At=Gate+FVector(Wings.FRandRange(-9,49),Wings.FRandRange(-52,52),Wings.FRandRange(-6,65));
            Swarm->AddInstance(FTransform(FRotator(0,J*31.,0),At,FVector(.061,.034,.036)));
        }
    }
    Swarm->ComponentTags.Add(TEXT("Goldwings"));
    Swarm->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("Kin Orchard three hives and %d goldwings"),Swarm->GetInstanceCount());
}
#if !UE_BUILD_SHIPPING
bool Answered(AActor* Memorial){
    if(!IsValid(Memorial) || Memorial->IsHidden()) return false;
    auto* Wings=Memorial->FindComponentByTag<UInstancedStaticMeshComponent>(TEXT("Goldwings"));
    return Wings && Wings->IsRegistered() && Wings->IsVisible() && Wings->GetInstanceCount()==36 &&
           Wings->GetStaticMesh() && Wings->GetMaterial(0) && Wings->GetMaterial(0)->GetName()==TEXT("M_Goldwing");
}
#endif
}
