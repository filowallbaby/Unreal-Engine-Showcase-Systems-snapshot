#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/MHCombatComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FMHRepeatedBlockRequestTest,
    "Madhorse.Gameplay.Combat.RepeatedBlockRequest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMHRepeatedBlockRequestTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull("Test world is created", World))
    {
        return false;
    }

    ON_SCOPE_EXIT
    {
        World->DestroyWorld(false);
    };

    AActor* Owner = World->SpawnActor<AActor>();
    if (!TestNotNull("Combat owner is spawned", Owner))
    {
        return false;
    }

    UMHCombatComponent* Combat = NewObject<UMHCombatComponent>(Owner);
    Owner->AddInstanceComponent(Combat);
    Combat->RegisterComponent();
    Owner->DispatchBeginPlay();

    if (!TestTrue("BeginPlay ran", Combat->HasBegunPlay()))
    {
        return false;
    }
    TestEqual("Stamina starts at max", Combat->GetStamina(), Combat->GetMaxStamina());

    TestTrue("First block request succeeds", Combat->StartBlocking());
    TestTrue("IsBlocking after StartBlocking", Combat->IsBlocking());
    TestFalse("Second StartBlocking returns false", Combat->StartBlocking());
    TestTrue("Still blocking after the second call", Combat->IsBlocking());

    Combat->StopBlocking();
    TestFalse("Not blocking after StopBlocking", Combat->IsBlocking());
    TestTrue("Can block again after stopping", Combat->StartBlocking());

    return true;
}

#endif
