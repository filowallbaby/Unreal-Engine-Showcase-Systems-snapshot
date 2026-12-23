#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MHCombatStatusWidget.generated.h"

class UMHCombatComponent;

UCLASS(Abstract, BlueprintType, Blueprintable)
class MADHORSEGAMEPLAY_API UMHCombatStatusWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Madhorse|UI")
    void BindToCombatComponent(UMHCombatComponent* NewCombatComponent);

    UFUNCTION(BlueprintPure, Category = "Madhorse|UI")
    UMHCombatComponent* GetCombatComponent() const;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UFUNCTION(BlueprintImplementableEvent, Category = "Madhorse|UI", meta = (DisplayName = "Health Changed"))
    void BP_HealthChanged(float CurrentValue, float MaximumValue);

    UFUNCTION(BlueprintImplementableEvent, Category = "Madhorse|UI", meta = (DisplayName = "Stamina Changed"))
    void BP_StaminaChanged(float CurrentValue, float MaximumValue);

    UFUNCTION(BlueprintImplementableEvent, Category = "Madhorse|UI", meta = (DisplayName = "Attack Started"))
    void BP_AttackStarted(int32 ComboIndex);

    UFUNCTION(BlueprintImplementableEvent, Category = "Madhorse|UI", meta = (DisplayName = "Death"))
    void BP_Death();

private:
    UFUNCTION()
    void HandleHealthChanged(float CurrentValue, float MaximumValue);

    UFUNCTION()
    void HandleStaminaChanged(float CurrentValue, float MaximumValue);

    UFUNCTION()
    void HandleAttackStarted(int32 ComboIndex);

    UFUNCTION()
    void HandleDeath();

    void UnbindCombatComponent();

    UPROPERTY(Transient)
    TObjectPtr<UMHCombatComponent> CombatComponent;
};
