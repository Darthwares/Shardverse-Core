// Include at file scope in Bell.cpp. Only the reviewed, assembled, clothed UE
// Optimized player Blueprint belongs here. A Creator source asset cannot run.
// Optional local Config/DefaultGame.ini entry after reviewing the Blueprint,
// its construction script, dependencies, cook list and card-based hair LODs:
// [Bellwater.Appearance]
// AssembledClass=/Game/MetaHumans/Nera/BP_Nera.BP_Nera_C
#include "Animation/AnimClassInterface.h"
#include "Animation/Skeleton.h"
#include "Components/ChildActorComponent.h"
#include "Components/LODSyncComponent.h"
#include "Misc/ConfigCacheIni.h"

static void SetBellwaterHumanHidden(ATidekeeper* Pawn, bool bHidden)
{
    if (auto* Shell=Pawn->FindComponentByTag<UChildActorComponent>(TEXT("BellwaterAppearance")))
        if (auto* Child=Shell->GetChildActor())
            Child->SetActorHiddenInGame(bHidden);
}

static bool TryBellwaterHuman(ATidekeeper* Pawn, UClass* Locomotion)
{
    if (!Pawn || !Locomotion || Pawn->bWisp || Pawn->GetNetMode()==NM_DedicatedServer)
        return false;
    // The hidden pose driver must refresh its bones. Limit that cost to the
    // local hero. Proxies, spectators and dedicated servers retain their setup.
    if (!Pawn->IsLocallyControlled() && Pawn->GetLocalRole()!=ROLE_AutonomousProxy)
        return false;

    FString Requested;
    if (!GConfig || !GConfig->GetString(TEXT("Bellwater.Appearance"),TEXT("AssembledClass"),Requested,GGameIni)
        || Requested.IsEmpty())
        return false;
    // Never use a config value, player name or shard card as a load path.
    constexpr auto Approved=TEXT("/Game/MetaHumans/Nera/BP_Nera.BP_Nera_C");
    if (!Requested.Equals(Approved,ESearchCase::CaseSensitive) ||
        !FPackageName::DoesPackageExist(TEXT("/Game/MetaHumans/Nera/BP_Nera")))
    {
        UE_LOG(LogTemp,Warning,TEXT("Bellwater appearance unavailable or unapproved. Using template rig."));
        return false;
    }
    UClass* Assembly=FSoftClassPath(FString(Approved)).TryLoadClass<AActor>();
    if (!Assembly || Assembly->GetPathName()!=Approved || Assembly->IsChildOf(APawn::StaticClass()) ||
        Assembly->HasAnyClassFlags(CLASS_Abstract|CLASS_Deprecated) || Assembly->GetDefaultObject<AActor>()->GetIsReplicated())
    {
        UE_LOG(LogTemp,Warning,TEXT("Bellwater requires a nonreplicated cosmetic actor. Using template rig."));
        return false;
    }

    auto* Driver=Pawn->GetMesh();
    auto* Shell=NewObject<UChildActorComponent>(Pawn);
    Shell->ComponentTags.Add(TEXT("BellwaterAppearance"));
    Shell->SetupAttachment(Driver);
    Shell->SetChildActorClass(Assembly);
    Shell->RegisterComponent();
    auto Reject=[Shell](const TCHAR* Reason){
        UE_LOG(LogTemp,Warning,TEXT("Bellwater appearance rejected (%s). Using template rig."),Reason);
        Shell->DestroyComponent();
        return false;
    };
    AActor* Skin=Shell->GetChildActor();
    if (!IsValid(Skin) || Skin->GetIsReplicated()) return Reject(TEXT("assembly creation"));
    Skin->SetActorEnableCollision(false);

    USkeletalMeshComponent* Body=nullptr;
    USkeletalMeshComponent* Face=nullptr;
    bool bOutfit=false;
    TInlineComponentArray<USkinnedMeshComponent*> Parts;
    Skin->GetComponents(Parts);
    for (auto* Part:Parts)
    {
        if (!Part->GetSkinnedAsset()) continue;
        const FName Name=Part->GetFName();
        if (Name==TEXT("Body")) Body=Cast<USkeletalMeshComponent>(Part);
        else if (Name==TEXT("Face")) Face=Cast<USkeletalMeshComponent>(Part);
        else if (Part->IsVisible() && (Name==TEXT("Torso") || Name==TEXT("Outfit") ||
                 Part->GetClass()->GetFName()==TEXT("ChaosClothComponent")))
            bOutfit=true;
    }
    auto* Sync=Skin->FindComponentByClass<ULODSyncComponent>();
    if (!Body || !Face || !bOutfit || !Sync || !Body->IsVisible() || !Face->IsVisible())
        return Reject(TEXT("missing body, face, clothing or LODSync"));
    if (!Body->GetComponentTransform().Equals(Driver->GetComponentTransform(),.01f))
        return Reject(TEXT("body origin must match the animation driver"));

    auto* Mesh=Body->GetSkeletalMeshAsset();
    const auto* Interface=IAnimClassInterface::GetFromClass(Locomotion);
    auto* Source=Interface ? Interface->GetTargetSkeleton() : nullptr;
    if (!Mesh || !Source || !Mesh->GetSkeleton() || !Mesh->GetSkeleton()->IsCompatibleForRuntime(Source) ||
        !Source->IsCompatibleMesh(Mesh,false))
        return Reject(TEXT("requires reviewed template skeleton compatibility or offline retargeting"));
    for (FName Bone : {FName(TEXT("pelvis")),FName(TEXT("spine_01")),FName(TEXT("head")),
                      FName(TEXT("hand_l")),FName(TEXT("hand_r")),FName(TEXT("foot_l")),FName(TEXT("foot_r"))})
        if (Body->GetBoneIndex(Bone)==INDEX_NONE) return Reject(TEXT("incomplete locomotion skeleton"));

    // Keep the animation graph on the pawn so TryGetPawnOwner and the movement
    // component stay valid. Both components use the exact same body mesh. The
    // assembly retains its face copy-pose graph, clothing, materials and grooms.
    Driver->SetSkeletalMesh(Mesh);
    Driver->SetAnimInstanceClass(Locomotion);
    if (!Driver->GetAnimInstance())
    {
        Driver->SetAnimInstanceClass(nullptr);
        Driver->SetSkeletalMesh(nullptr);
        return Reject(TEXT("animation initialization"));
    }
    Driver->SetVisibility(false,false);
    Driver->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Body->SetLeaderPoseComponent(Driver);
    Face->AddTickPrerequisiteComponent(Driver);
    Sync->ForcedLOD=-1;
    if (Face->GetNumLODs()>1) Sync->MinLOD=FMath::Max(Sync->MinLOD,1);
    UE_LOG(LogTemp,Display,TEXT("Bellwater local assembled player active: %s"),Approved);
    return true;
}
