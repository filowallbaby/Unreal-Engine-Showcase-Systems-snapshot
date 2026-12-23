#include "Combat/MHCombatAnimNotifies.h"

#include "Combat/MHCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"

void UMHAnimNotifyState_MeleeWindow::NotifyBegin(
    USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    float TotalDuration,
    const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
    if (MeshComp && MeshComp->GetOwner())
    {
        if (UMHCombatComponent* Combat = MeshComp->GetOwner()->FindComponentByClass<UMHCombatComponent>())
        {
            Combat->BeginMeleeWindow();
        }
    }
}

void UMHAnimNotifyState_MeleeWindow::NotifyEnd(
    USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyEnd(MeshComp, Animation, EventReference);
    if (MeshComp && MeshComp->GetOwner())
    {
        if (UMHCombatComponent* Combat = MeshComp->GetOwner()->FindComponentByClass<UMHCombatComponent>())
        {
            Combat->EndMeleeWindow();
        }
    }
}

FString UMHAnimNotifyState_MeleeWindow::GetNotifyName_Implementation() const
{
    return TEXT("Madhorse Melee Window");
}

void UMHAnimNotify_AttackFinished::Notify(
    USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    Super::Notify(MeshComp, Animation, EventReference);
    if (MeshComp && MeshComp->GetOwner())
    {
        if (UMHCombatComponent* Combat = MeshComp->GetOwner()->FindComponentByClass<UMHCombatComponent>())
        {
            Combat->NotifyAttackFinished();
        }
    }
}

FString UMHAnimNotify_AttackFinished::GetNotifyName_Implementation() const
{
    return TEXT("Madhorse Attack Finished");
}
