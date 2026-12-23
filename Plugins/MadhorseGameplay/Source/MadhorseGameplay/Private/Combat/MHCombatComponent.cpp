#include "Combat/MHCombatComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

UMHCombatComponent::UMHCombatComponent()
    : ComboSequence(3)
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UMHCombatComponent::BeginPlay()
{
    Super::BeginPlay();
    CurrentHealth = MaxHealth;
    CurrentStamina = MaxStamina;
    ComboSequence.Configure(GetComboCount());

    if (AActor* Owner = GetOwner())
    {
        Owner->OnTakeAnyDamage.AddDynamic(this, &UMHCombatComponent::HandleOwnerDamage);
    }

    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
    OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
}

void UMHCombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (AActor* Owner = GetOwner())
    {
        Owner->OnTakeAnyDamage.RemoveDynamic(this, &UMHCombatComponent::HandleOwnerDamage);
    }

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearAllTimersForObject(this);
    }

    Super::EndPlay(EndPlayReason);
}

void UMHCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!bDead && !bBlocking && !bDodging && !ComboSequence.IsAttackActive())
    {
        RegenerateStamina(DeltaTime);
    }

    if (bMeleeWindowActive && ComboSequence.IsAttackActive())
    {
        TraceMelee();
    }
}

bool UMHCombatComponent::RequestAttack()
{
    UWorld* World = GetWorld();
    if (!World || bDead || bBlocking || bDodging || CurrentStamina < AttackStaminaCost)
    {
        return false;
    }

    const EMHAttackRequestResult Result = ComboSequence.RequestAttack(
        World->GetTimeSeconds(),
        true,
        AttackCooldown);

    if (Result == EMHAttackRequestResult::Started)
    {
        World->GetTimerManager().ClearTimer(ComboWindowTimer);
        CommitAttack();
        return true;
    }

    if (Result == EMHAttackRequestResult::Queued)
    {
        OnAttackQueued.Broadcast(ComboSequence.GetCurrentIndex() + 1);
        return true;
    }

    return false;
}

void UMHCombatComponent::NotifyAttackFinished()
{
    if (bDead)
    {
        CancelAttack();
        return;
    }

    EndMeleeWindow();
    UWorld* World = GetWorld();
    const double TimeSeconds = World ? World->GetTimeSeconds() : 0.0;
    const EMHAttackFinishResult Result = ComboSequence.FinishAttack(
        CurrentStamina >= AttackStaminaCost,
        TimeSeconds);

    if (Result == EMHAttackFinishResult::Continued)
    {
        CommitAttack();
        return;
    }

    if (Result == EMHAttackFinishResult::WindowOpened)
    {
        if (World)
        {
            World->GetTimerManager().SetTimer(
                ComboWindowTimer,
                this,
                &UMHCombatComponent::ResetCombo,
                ComboWindowDuration,
                false);
        }
    }
}

void UMHCombatComponent::CancelAttack()
{
    ComboSequence.Reset();
    EndMeleeWindow();
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(ComboWindowTimer);
    }
}

void UMHCombatComponent::BeginMeleeWindow()
{
    if (!bDead && ComboSequence.IsAttackActive())
    {
        bMeleeWindowActive = true;
        TraceMelee();
    }
}

void UMHCombatComponent::EndMeleeWindow()
{
    bMeleeWindowActive = false;
}

bool UMHCombatComponent::StartBlocking()
{
    if (bDead || bBlocking || bDodging || ComboSequence.IsAttackActive() || CurrentStamina <= 0.0f)
    {
        return false;
    }

    ResetCombo();
    bBlocking = true;
    OnBlockStarted.Broadcast();
    return true;
}

void UMHCombatComponent::StopBlocking()
{
    if (!bBlocking)
    {
        return;
    }

    bBlocking = false;
    OnBlockStopped.Broadcast();
}

bool UMHCombatComponent::TryDodge()
{
    UWorld* World = GetWorld();
    if (!World || bDead || bBlocking || bDodging || ComboSequence.IsAttackActive() || CurrentStamina < DodgeStaminaCost)
    {
        return false;
    }

    CancelAttack();
    ConsumeStamina(DodgeStaminaCost);
    bDodging = true;
    OnDodgeStarted.Broadcast();

    if (DodgeDuration <= 0.0f)
    {
        FinishDodge();
    }
    else
    {
        World->GetTimerManager().SetTimer(DodgeTimer, this, &UMHCombatComponent::FinishDodge, DodgeDuration, false);
    }

    return true;
}

float UMHCombatComponent::GetHealth() const
{
    return CurrentHealth;
}

float UMHCombatComponent::GetStamina() const
{
    return CurrentStamina;
}

float UMHCombatComponent::GetMaxHealth() const
{
    return MaxHealth;
}

float UMHCombatComponent::GetMaxStamina() const
{
    return MaxStamina;
}

float UMHCombatComponent::GetHealthNormalized() const
{
    return MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f;
}

float UMHCombatComponent::GetStaminaNormalized() const
{
    return MaxStamina > 0.0f ? CurrentStamina / MaxStamina : 0.0f;
}

int32 UMHCombatComponent::GetCurrentComboIndex() const
{
    return ComboSequence.GetCurrentIndex();
}

bool UMHCombatComponent::IsAttacking() const
{
    return ComboSequence.IsAttackActive();
}

bool UMHCombatComponent::IsBlocking() const
{
    return bBlocking;
}

bool UMHCombatComponent::IsDodging() const
{
    return bDodging;
}

bool UMHCombatComponent::IsDead() const
{
    return bDead;
}

bool UMHCombatComponent::CanDamageActor_Implementation(AActor* Target) const
{
    return IsValid(Target) && Target != GetOwner();
}

void UMHCombatComponent::HandleOwnerDamage(
    AActor* DamagedActor,
    float Damage,
    const UDamageType* DamageType,
    AController* InstigatedBy,
    AActor* DamageCauser)
{
    if (bDead || bDodging || Damage <= 0.0f)
    {
        return;
    }

    const float AppliedDamage = bBlocking
        ? Damage * (1.0f - FMath::Clamp(BlockDamageReduction, 0.0f, 1.0f))
        : Damage;

    if (AppliedDamage <= 0.0f)
    {
        return;
    }

    CurrentHealth = FMath::Clamp(CurrentHealth - AppliedDamage, 0.0f, MaxHealth);
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

    if (CurrentHealth <= 0.0f)
    {
        bDead = true;
        StopBlocking();
        CancelAttack();
        OnDeath.Broadcast();
    }
}

void UMHCombatComponent::CommitAttack()
{
    // Two notify windows in the same attack still count as one hit per target.
    HitActors.Reset();
    ConsumeStamina(AttackStaminaCost);
    OnAttackStarted.Broadcast(ComboSequence.GetCurrentIndex());
}

void UMHCombatComponent::TraceMelee()
{
    AActor* Owner = GetOwner();
    UWorld* World = GetWorld();
    if (!Owner || !World)
    {
        return;
    }

    FVector Start = Owner->GetActorLocation() + Owner->GetActorForwardVector() * 50.0f;
    FVector End = Start + Owner->GetActorForwardVector() * FallbackTraceLength;

    // Only sockets on the character mesh count here, not sockets on a separate attached mesh.
    if (const ACharacter* Character = Cast<ACharacter>(Owner))
    {
        if (const USkeletalMeshComponent* Mesh = Character->GetMesh())
        {
            if (Mesh->DoesSocketExist(TraceStartSocket) && Mesh->DoesSocketExist(TraceEndSocket))
            {
                Start = Mesh->GetSocketLocation(TraceStartSocket);
                End = Mesh->GetSocketLocation(TraceEndSocket);
            }
        }
    }

    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MadhorseMeleeTrace), false, Owner);
    FCollisionObjectQueryParams ObjectParams;
    ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
    TArray<FHitResult> Hits;

    if (!World->SweepMultiByObjectType(
        Hits,
        Start,
        End,
        FQuat::Identity,
        ObjectParams,
        FCollisionShape::MakeSphere(TraceRadius),
        QueryParams))
    {
        return;
    }

    APawn* OwnerPawn = Cast<APawn>(Owner);
    AController* InstigatorController = OwnerPawn ? OwnerPawn->GetController() : nullptr;
    const float Damage = GetCurrentDamage();

    for (const FHitResult& Hit : Hits)
    {
        AActor* Target = Hit.GetActor();
        const TWeakObjectPtr<AActor> TargetKey(Target);
        if (!CanDamageActor(Target) || HitActors.Contains(TargetKey))
        {
            continue;
        }

        HitActors.Add(TargetKey);
        UGameplayStatics::ApplyDamage(Target, Damage, InstigatorController, Owner, DamageTypeClass);
        OnHitConfirmed.Broadcast(Target, Damage);
    }
}

void UMHCombatComponent::RegenerateStamina(float DeltaTime)
{
    if (CurrentStamina >= MaxStamina || StaminaRegenPerSecond <= 0.0f)
    {
        return;
    }

    const float PreviousStamina = CurrentStamina;
    CurrentStamina = FMath::Min(MaxStamina, CurrentStamina + StaminaRegenPerSecond * DeltaTime);
    if (!FMath::IsNearlyEqual(PreviousStamina, CurrentStamina))
    {
        OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
    }
}

void UMHCombatComponent::ConsumeStamina(float Amount)
{
    CurrentStamina = FMath::Clamp(CurrentStamina - FMath::Max(0.0f, Amount), 0.0f, MaxStamina);
    OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
}

void UMHCombatComponent::ResetCombo()
{
    ComboSequence.ExpireWindow();
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(ComboWindowTimer);
    }
}

void UMHCombatComponent::FinishDodge()
{
    if (!bDodging)
    {
        return;
    }

    bDodging = false;
    OnDodgeFinished.Broadcast();
}

float UMHCombatComponent::GetCurrentDamage() const
{
    const int32 Index = ComboSequence.GetCurrentIndex();
    const float Multiplier = ComboDamageMultipliers.IsValidIndex(Index) ? ComboDamageMultipliers[Index] : 1.0f;
    return FMath::Max(0.0f, BaseDamage * Multiplier);
}

int32 UMHCombatComponent::GetComboCount() const
{
    return FMath::Max(1, ComboDamageMultipliers.Num());
}
