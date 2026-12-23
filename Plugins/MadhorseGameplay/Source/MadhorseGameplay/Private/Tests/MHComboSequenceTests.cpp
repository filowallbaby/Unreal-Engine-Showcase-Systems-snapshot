#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/MHComboSequence.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FMHQueuedComboTest,
    "Madhorse.Gameplay.Combo.QueuedAttack",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMHQueuedComboTest::RunTest(const FString& Parameters)
{
    FMHComboSequence Sequence(3);
    TestTrue("First attack starts", Sequence.RequestAttack(10.0, true, 0.8) == EMHAttackRequestResult::Started);
    TestTrue("Second attack queues", Sequence.RequestAttack(10.1, true, 0.8) == EMHAttackRequestResult::Queued);
    TestTrue("Queued attack continues", Sequence.FinishAttack(true, 10.4) == EMHAttackFinishResult::Continued);
    TestEqual("Combo index advances", Sequence.GetCurrentIndex(), 1);
    TestTrue("Continued attack remains active", Sequence.IsAttackActive());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FMHComboWindowTest,
    "Madhorse.Gameplay.Combo.WindowInput",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMHComboWindowTest::RunTest(const FString& Parameters)
{
    FMHComboSequence Sequence(3);
    Sequence.RequestAttack(20.0, true, 0.8);
    TestTrue("Finishing opens a window", Sequence.FinishAttack(true, 20.4) == EMHAttackFinishResult::WindowOpened);
    TestTrue("Window is open", Sequence.IsWindowOpen());
    TestTrue("Input in the window starts", Sequence.RequestAttack(20.5, true, 0.8) == EMHAttackRequestResult::Started);
    TestEqual("Window input advances the combo", Sequence.GetCurrentIndex(), 1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FMHComboExpiryTest,
    "Madhorse.Gameplay.Combo.WindowExpiry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMHComboExpiryTest::RunTest(const FString& Parameters)
{
    FMHComboSequence Sequence(3);
    Sequence.RequestAttack(30.0, true, 0.8);
    Sequence.FinishAttack(true, 30.4);
    Sequence.ExpireWindow();
    TestFalse("Window closes", Sequence.IsWindowOpen());
    TestEqual("Combo resets", Sequence.GetCurrentIndex(), 0);
    TestTrue("Cooldown still applies", Sequence.RequestAttack(30.5, true, 0.8) == EMHAttackRequestResult::Rejected);
    TestTrue("Attack starts after cooldown", Sequence.RequestAttack(30.9, true, 0.8) == EMHAttackRequestResult::Started);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FMHComboLimitTest,
    "Madhorse.Gameplay.Combo.MaximumLength",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMHComboLimitTest::RunTest(const FString& Parameters)
{
    FMHComboSequence Sequence(2);
    Sequence.RequestAttack(40.0, true, 0.8);
    Sequence.RequestAttack(40.1, true, 0.8);
    Sequence.FinishAttack(true, 40.4);
    TestEqual("Final combo index is reached", Sequence.GetCurrentIndex(), 1);
    TestTrue("Extra attack cannot queue", Sequence.RequestAttack(40.5, true, 0.8) == EMHAttackRequestResult::Rejected);
    TestTrue("Final attack resets", Sequence.FinishAttack(true, 40.8) == EMHAttackFinishResult::Reset);
    TestEqual("Index resets after final attack", Sequence.GetCurrentIndex(), 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FMHDuplicateQueuedInputTest,
    "Madhorse.Gameplay.Combo.DuplicateQueuedInput",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMHDuplicateQueuedInputTest::RunTest(const FString& Parameters)
{
    FMHComboSequence Sequence(3);
    Sequence.RequestAttack(50.0, true, 0.8);
    TestTrue("First buffered input queues", Sequence.RequestAttack(50.1, true, 0.8) == EMHAttackRequestResult::Queued);
    TestTrue("Duplicate buffered input is rejected", Sequence.RequestAttack(50.2, true, 0.8) == EMHAttackRequestResult::Rejected);
    TestTrue("One attack remains queued", Sequence.IsAttackQueued());
    TestTrue("Buffered attack still continues", Sequence.FinishAttack(true, 50.4) == EMHAttackFinishResult::Continued);
    TestEqual("Combo advances once", Sequence.GetCurrentIndex(), 1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FMHRejectedAttackTest,
    "Madhorse.Gameplay.Combo.RejectedAttack",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMHRejectedAttackTest::RunTest(const FString& Parameters)
{
    FMHComboSequence Sequence(3);
    TestTrue("Attack is rejected when bCanAttack is false", Sequence.RequestAttack(60.0, false, 0.8) == EMHAttackRequestResult::Rejected);
    TestFalse("Rejected request does not start an attack", Sequence.IsAttackActive());
    TestEqual("Combo index is still 0", Sequence.GetCurrentIndex(), 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FMHQueuedAttackWithoutResourcesTest,
    "Madhorse.Gameplay.Combo.QueuedAttackWithoutResources",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMHQueuedAttackWithoutResourcesTest::RunTest(const FString& Parameters)
{
    FMHComboSequence Sequence(3);
    Sequence.RequestAttack(70.0, true, 0.8);
    Sequence.RequestAttack(70.1, true, 0.8);
    TestTrue("Queued attack resets when it can't continue", Sequence.FinishAttack(false, 70.4) == EMHAttackFinishResult::Reset);
    TestFalse("Sequence returns to idle", Sequence.IsAttackActive());
    TestFalse("Buffered input is cleared", Sequence.IsAttackQueued());
    TestEqual("Combo returns to the first index", Sequence.GetCurrentIndex(), 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FMHInactiveFinishTest,
    "Madhorse.Gameplay.Combo.InactiveFinish",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMHInactiveFinishTest::RunTest(const FString& Parameters)
{
    FMHComboSequence Sequence(3);
    TestTrue("Finishing an idle sequence is ignored", Sequence.FinishAttack(true, 80.0) == EMHAttackFinishResult::Ignored);
    TestFalse("Sequence remains idle", Sequence.IsAttackActive());
    TestFalse("Combo window remains closed", Sequence.IsWindowOpen());
    return true;
}

#endif
