#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/MHComboSequence.h"
#include "MHCombatComponent.generated.h"

class UDamageType;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMHResourceChangedSignature, float, CurrentValue, float, MaximumValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMHAttackStartedSignature, int32, ComboIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMHAttackQueuedSignature, int32, QueuedComboIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMHHitConfirmedSignature, AActor*, Target, float, Damage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMHCombatEventSignature);

UCLASS(ClassGroup = (Madhorse), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MADHORSEGAMEPLAY_API UMHCombatComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMHCombatComponent();

    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UFUNCTION(BlueprintCallable, Category = "Madhorse|Combat")
    bool RequestAttack();

    /** Called by the Attack Finished notify. Moves on to the queued attack, opens the combo window or resets the combo. */
    UFUNCTION(BlueprintCallable, Category = "Madhorse|Combat")
    void NotifyAttackFinished();

    /** Call this when an attack montage gets interrupted so the combo doesn't stay stuck. */
    UFUNCTION(BlueprintCallable, Category = "Madhorse|Combat")
    void CancelAttack();

    /** Called by the Madhorse Melee Window notify state. */
    UFUNCTION(BlueprintCallable, Category = "Madhorse|Combat")
    void BeginMeleeWindow();

    UFUNCTION(BlueprintCallable, Category = "Madhorse|Combat")
    void EndMeleeWindow();

    UFUNCTION(BlueprintCallable, Category = "Madhorse|Combat")
    bool StartBlocking();

    UFUNCTION(BlueprintCallable, Category = "Madhorse|Combat")
    void StopBlocking();

    UFUNCTION(BlueprintCallable, Category = "Madhorse|Combat")
    bool TryDodge();

    UFUNCTION(BlueprintPure, Category = "Madhorse|Combat")
    float GetHealth() const;

    UFUNCTION(BlueprintPure, Category = "Madhorse|Combat")
    float GetStamina() const;

    UFUNCTION(BlueprintPure, Category = "Madhorse|Combat")
    float GetMaxHealth() const;

    UFUNCTION(BlueprintPure, Category = "Madhorse|Combat")
    float GetMaxStamina() const;

    UFUNCTION(BlueprintPure, Category = "Madhorse|Combat")
    float GetHealthNormalized() const;

    UFUNCTION(BlueprintPure, Category = "Madhorse|Combat")
    float GetStaminaNormalized() const;

    UFUNCTION(BlueprintPure, Category = "Madhorse|Combat")
    int32 GetCurrentComboIndex() const;

    UFUNCTION(BlueprintPure, Category = "Madhorse|Combat")
    bool IsAttacking() const;

    UFUNCTION(BlueprintPure, Category = "Madhorse|Combat")
    bool IsBlocking() const;

    UFUNCTION(BlueprintPure, Category = "Madhorse|Combat")
    bool IsDodging() const;

    UFUNCTION(BlueprintPure, Category = "Madhorse|Combat")
    bool IsDead() const;

    /** Default is any valid actor except the owner. Override in BP for teams etc. */
    UFUNCTION(BlueprintNativeEvent, Category = "Madhorse|Combat")
    bool CanDamageActor(AActor* Target) const;

    UPROPERTY(BlueprintAssignable, Category = "Madhorse|Combat|Events")
    FMHResourceChangedSignature OnHealthChanged;

    UPROPERTY(BlueprintAssignable, Category = "Madhorse|Combat|Events")
    FMHResourceChangedSignature OnStaminaChanged;

    UPROPERTY(BlueprintAssignable, Category = "Madhorse|Combat|Events")
    FMHAttackStartedSignature OnAttackStarted;

    UPROPERTY(BlueprintAssignable, Category = "Madhorse|Combat|Events")
    FMHAttackQueuedSignature OnAttackQueued;

    UPROPERTY(BlueprintAssignable, Category = "Madhorse|Combat|Events")
    FMHHitConfirmedSignature OnHitConfirmed;

    UPROPERTY(BlueprintAssignable, Category = "Madhorse|Combat|Events")
    FMHCombatEventSignature OnBlockStarted;

    UPROPERTY(BlueprintAssignable, Category = "Madhorse|Combat|Events")
    FMHCombatEventSignature OnBlockStopped;

    UPROPERTY(BlueprintAssignable, Category = "Madhorse|Combat|Events")
    FMHCombatEventSignature OnDodgeStarted;

    UPROPERTY(BlueprintAssignable, Category = "Madhorse|Combat|Events")
    FMHCombatEventSignature OnDodgeFinished;

    UPROPERTY(BlueprintAssignable, Category = "Madhorse|Combat|Events")
    FMHCombatEventSignature OnDeath;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Health", meta = (ClampMin = "1.0"))
    float MaxHealth = 100.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Stamina", meta = (ClampMin = "1.0"))
    float MaxStamina = 100.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Stamina", meta = (ClampMin = "0.0"))
    float StaminaRegenPerSecond = 20.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Attack", meta = (ClampMin = "0.0"))
    float AttackStaminaCost = 20.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Attack", meta = (ClampMin = "0.0"))
    float AttackCooldown = 0.8f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Attack", meta = (ClampMin = "0.05"))
    float ComboWindowDuration = 0.6f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Attack")
    TArray<float> ComboDamageMultipliers = { 1.0f, 1.2f, 1.5f };

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Attack", meta = (ClampMin = "0.0"))
    float BaseDamage = 25.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Trace", meta = (ClampMin = "1.0"))
    float TraceRadius = 35.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Trace", meta = (ClampMin = "1.0"))
    float FallbackTraceLength = 180.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Trace")
    FName TraceStartSocket = TEXT("weapon_base");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Trace")
    FName TraceEndSocket = TEXT("weapon_tip");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Damage")
    TSubclassOf<UDamageType> DamageTypeClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Block", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float BlockDamageReduction = 0.65f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Dodge", meta = (ClampMin = "0.0"))
    float DodgeStaminaCost = 30.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|Combat|Dodge", meta = (ClampMin = "0.0"))
    float DodgeDuration = 0.45f;

private:
    UFUNCTION()
    void HandleOwnerDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

    void CommitAttack();
    void TraceMelee();
    void RegenerateStamina(float DeltaTime);
    void ConsumeStamina(float Amount);
    void ResetCombo();
    void FinishDodge();
    float GetCurrentDamage() const;
    int32 GetComboCount() const;

    FMHComboSequence ComboSequence;
    TSet<TWeakObjectPtr<AActor>> HitActors;
    FTimerHandle ComboWindowTimer;
    FTimerHandle DodgeTimer;
    float CurrentHealth = 0.0f;
    float CurrentStamina = 0.0f;
    bool bBlocking = false;
    bool bDodging = false;
    bool bMeleeWindowActive = false;
    bool bDead = false;
};
