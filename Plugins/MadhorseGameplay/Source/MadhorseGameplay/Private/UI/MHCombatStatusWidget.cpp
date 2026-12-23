#include "UI/MHCombatStatusWidget.h"

#include "Combat/MHCombatComponent.h"
#include "GameFramework/Pawn.h"

void UMHCombatStatusWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (!CombatComponent)
    {
        if (APawn* Pawn = GetOwningPlayerPawn())
        {
            BindToCombatComponent(Pawn->FindComponentByClass<UMHCombatComponent>());
        }
    }
}

void UMHCombatStatusWidget::NativeDestruct()
{
    UnbindCombatComponent();
    Super::NativeDestruct();
}

void UMHCombatStatusWidget::BindToCombatComponent(UMHCombatComponent* NewCombatComponent)
{
    if (CombatComponent == NewCombatComponent)
    {
        return;
    }

    UnbindCombatComponent();
    CombatComponent = NewCombatComponent;
    if (!CombatComponent)
    {
        return;
    }

    CombatComponent->OnHealthChanged.AddDynamic(this, &UMHCombatStatusWidget::HandleHealthChanged);
    CombatComponent->OnStaminaChanged.AddDynamic(this, &UMHCombatStatusWidget::HandleStaminaChanged);
    CombatComponent->OnAttackStarted.AddDynamic(this, &UMHCombatStatusWidget::HandleAttackStarted);
    CombatComponent->OnDeath.AddDynamic(this, &UMHCombatStatusWidget::HandleDeath);

    HandleHealthChanged(CombatComponent->GetHealth(), CombatComponent->GetMaxHealth());
    HandleStaminaChanged(CombatComponent->GetStamina(), CombatComponent->GetMaxStamina());
}

UMHCombatComponent* UMHCombatStatusWidget::GetCombatComponent() const
{
    return CombatComponent;
}

void UMHCombatStatusWidget::HandleHealthChanged(float CurrentValue, float MaximumValue)
{
    BP_HealthChanged(CurrentValue, MaximumValue);
}

void UMHCombatStatusWidget::HandleStaminaChanged(float CurrentValue, float MaximumValue)
{
    BP_StaminaChanged(CurrentValue, MaximumValue);
}

void UMHCombatStatusWidget::HandleAttackStarted(int32 ComboIndex)
{
    BP_AttackStarted(ComboIndex);
}

void UMHCombatStatusWidget::HandleDeath()
{
    BP_Death();
}

void UMHCombatStatusWidget::UnbindCombatComponent()
{
    if (!CombatComponent)
    {
        return;
    }

    CombatComponent->OnHealthChanged.RemoveAll(this);
    CombatComponent->OnStaminaChanged.RemoveAll(this);
    CombatComponent->OnAttackStarted.RemoveAll(this);
    CombatComponent->OnDeath.RemoveAll(this);
    CombatComponent = nullptr;
}
