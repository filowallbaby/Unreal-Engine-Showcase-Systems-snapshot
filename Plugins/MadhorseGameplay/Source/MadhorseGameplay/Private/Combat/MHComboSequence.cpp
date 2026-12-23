#include "Combat/MHComboSequence.h"

FMHComboSequence::FMHComboSequence(int32 InComboCount)
{
    Configure(InComboCount);
}

void FMHComboSequence::Configure(int32 InComboCount)
{
    ComboCount = FMath::Max(1, InComboCount);
    Reset();
    LastAttackStartedAt = -1.0;
}

EMHAttackRequestResult FMHComboSequence::RequestAttack(double TimeSeconds, bool bCanAttack, double CooldownSeconds)
{
    if (!bCanAttack)
    {
        return EMHAttackRequestResult::Rejected;
    }

    if (bAttackActive)
    {
        if (bAttackQueued || CurrentIndex + 1 >= ComboCount)
        {
            return EMHAttackRequestResult::Rejected;
        }

        bAttackQueued = true;
        return EMHAttackRequestResult::Queued;
    }

    if (bWindowOpen)
    {
        // in the combo window go straight to the next attack, no cooldown check
        CurrentIndex = FMath::Min(CurrentIndex + 1, ComboCount - 1);
        bWindowOpen = false;
        bAttackActive = true;
        LastAttackStartedAt = TimeSeconds;
        return EMHAttackRequestResult::Started;
    }

    if (LastAttackStartedAt >= 0.0 && TimeSeconds - LastAttackStartedAt < FMath::Max(0.0, CooldownSeconds))
    {
        return EMHAttackRequestResult::Rejected;
    }

    CurrentIndex = 0;
    bAttackActive = true;
    LastAttackStartedAt = TimeSeconds;
    return EMHAttackRequestResult::Started;
}

EMHAttackFinishResult FMHComboSequence::FinishAttack(bool bCanContinueImmediately, double TimeSeconds)
{
    if (!bAttackActive)
    {
        return EMHAttackFinishResult::Ignored;
    }

    bAttackActive = false;

    if (bAttackQueued)
    {
        bAttackQueued = false;
        if (bCanContinueImmediately && CurrentIndex + 1 < ComboCount)
        {
            ++CurrentIndex;
            bAttackActive = true;
            LastAttackStartedAt = TimeSeconds;
            return EMHAttackFinishResult::Continued;
        }

        Reset();
        return EMHAttackFinishResult::Reset;
    }

    if (CurrentIndex + 1 < ComboCount)
    {
        bWindowOpen = true;
        return EMHAttackFinishResult::WindowOpened;
    }

    Reset();
    return EMHAttackFinishResult::Reset;
}

void FMHComboSequence::ExpireWindow()
{
    if (!bAttackActive)
    {
        Reset();
    }
}

void FMHComboSequence::Reset()
{
    // LastAttackStartedAt is not reset here, otherwise a combo reset would skip the cooldown
    CurrentIndex = 0;
    bAttackActive = false;
    bAttackQueued = false;
    bWindowOpen = false;
}

int32 FMHComboSequence::GetCurrentIndex() const
{
    return CurrentIndex;
}

bool FMHComboSequence::IsAttackActive() const
{
    return bAttackActive;
}

bool FMHComboSequence::IsAttackQueued() const
{
    return bAttackQueued;
}

bool FMHComboSequence::IsWindowOpen() const
{
    return bWindowOpen;
}
