#include "AI/MHEnemyAIController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "TimerManager.h"

AMHEnemyAIController::AMHEnemyAIController()
{
    AIPerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerception"));
    SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));

    SightConfig->SightRadius = 1500.0f;
    SightConfig->LoseSightRadius = 1800.0f;
    SightConfig->PeripheralVisionAngleDegrees = 70.0f;
    SightConfig->SetMaxAge(4.0f);
    SightConfig->DetectionByAffiliation.bDetectEnemies = true;
    SightConfig->DetectionByAffiliation.bDetectFriendlies = true;
    SightConfig->DetectionByAffiliation.bDetectNeutrals = true;

    AIPerception->ConfigureSense(*SightConfig);
    AIPerception->SetDominantSense(SightConfig->GetSenseImplementation());
    SetPerceptionComponent(*AIPerception);
}

void AMHEnemyAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    AIPerception->OnTargetPerceptionUpdated.AddDynamic(this, &AMHEnemyAIController::HandleTargetPerceptionUpdated);

    if (BehaviorTree)
    {
        RunBehaviorTree(BehaviorTree);
    }
}

void AMHEnemyAIController::OnUnPossess()
{
    AIPerception->OnTargetPerceptionUpdated.RemoveDynamic(this, &AMHEnemyAIController::HandleTargetPerceptionUpdated);
    GetWorldTimerManager().ClearTimer(ForgetTargetTimer);
    SetCombatTarget(nullptr);
    Super::OnUnPossess();
}

void AMHEnemyAIController::SetCombatTarget(AActor* NewTarget)
{
    CombatTarget = NewTarget;
    PendingLostTarget.Reset();
    GetWorldTimerManager().ClearTimer(ForgetTargetTimer);

    if (UBlackboardComponent* BlackboardComponent = GetBlackboardComponent())
    {
        BlackboardComponent->SetValueAsObject(TargetActorKey, NewTarget);
        BlackboardComponent->SetValueAsBool(HasTargetKey, IsValid(NewTarget));
        if (NewTarget)
        {
            BlackboardComponent->SetValueAsVector(LastKnownLocationKey, NewTarget->GetActorLocation());
        }
    }

    if (NewTarget)
    {
        SetFocus(NewTarget);
    }
    else
    {
        ClearFocus(EAIFocusPriority::Gameplay);
    }
}

AActor* AMHEnemyAIController::GetCombatTarget() const
{
    return CombatTarget;
}

bool AMHEnemyAIController::IsHostileTarget_Implementation(AActor* Candidate) const
{
    return IsValid(Candidate) && Candidate != GetPawn();
}

void AMHEnemyAIController::HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
    if (!IsHostileTarget(Actor))
    {
        return;
    }

    if (Stimulus.WasSuccessfullySensed())
    {
        SetCombatTarget(Actor);
        return;
    }

    if (CombatTarget != Actor)
    {
        return;
    }

    if (UBlackboardComponent* BlackboardComponent = GetBlackboardComponent())
    {
        BlackboardComponent->SetValueAsVector(LastKnownLocationKey, Stimulus.StimulusLocation);
    }

    PendingLostTarget = Actor;
    if (ForgetTargetDelay <= 0.0f)
    {
        ClearLostTarget();
    }
    else
    {
        // HasTarget stays true on the Blackboard during this delay, even though sight was lost.
        GetWorldTimerManager().SetTimer(
            ForgetTargetTimer,
            this,
            &AMHEnemyAIController::ClearLostTarget,
            ForgetTargetDelay,
            false);
    }
}

void AMHEnemyAIController::ClearLostTarget()
{
    if (CombatTarget == PendingLostTarget.Get())
    {
        SetCombatTarget(nullptr);
    }
}
