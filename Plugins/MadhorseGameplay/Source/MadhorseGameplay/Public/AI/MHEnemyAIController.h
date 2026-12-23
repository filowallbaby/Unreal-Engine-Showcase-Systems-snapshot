#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "MHEnemyAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UBehaviorTree;

UCLASS(BlueprintType, Blueprintable)
class MADHORSEGAMEPLAY_API AMHEnemyAIController : public AAIController
{
    GENERATED_BODY()

public:
    AMHEnemyAIController();

    /** Sets focus and the Blackboard keys. LastKnownLocation is only updated when NewTarget isn't null. */
    UFUNCTION(BlueprintCallable, Category = "Madhorse|AI")
    void SetCombatTarget(AActor* NewTarget);

    UFUNCTION(BlueprintPure, Category = "Madhorse|AI")
    AActor* GetCombatTarget() const;

    UFUNCTION(BlueprintNativeEvent, Category = "Madhorse|AI")
    bool IsHostileTarget(AActor* Candidate) const;

protected:
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;
    virtual bool IsHostileTarget_Implementation(AActor* Candidate) const;

    UFUNCTION()
    void HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Madhorse|AI")
    TObjectPtr<UAIPerceptionComponent> AIPerception;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Madhorse|AI")
    TObjectPtr<UAISenseConfig_Sight> SightConfig;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|AI")
    TObjectPtr<UBehaviorTree> BehaviorTree;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|AI|Blackboard")
    FName TargetActorKey = TEXT("TargetActor");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|AI|Blackboard")
    FName LastKnownLocationKey = TEXT("LastKnownLocation");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|AI|Blackboard")
    FName HasTargetKey = TEXT("HasTarget");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Madhorse|AI", meta = (ClampMin = "0.0"))
    float ForgetTargetDelay = 2.5f;

private:
    void ClearLostTarget();

    UPROPERTY()
    TObjectPtr<AActor> CombatTarget;

    TWeakObjectPtr<AActor> PendingLostTarget;
    FTimerHandle ForgetTargetTimer;
};
