#include "FPSBehaviorTreeComponent.h"

#include "Engine/World.h"

void UFPSBehaviorTreeComponent::SetMinimumDecisionInterval(float Interval)
{
    const bool bPromoted = Interval < MinimumDecisionInterval;
    MinimumDecisionInterval = Interval;

    if (bPromoted && bDeferredByLOD && IsComponentTickEnabled() && IsRunning() && LastTreeTickTime >= 0.0)
    {
        const float Elapsed = static_cast<float>(GetWorld()->GetTimeSeconds() - LastTreeTickTime);
        // Bring the next update forward while retaining the wait requested by the tree itself.
        const float Remaining = FMath::Max(0.0f, FMath::Max(NextTickDeltaTime, Interval) - Elapsed);
        SetComponentTickIntervalAndCooldown(Remaining);
    }
}

void UFPSBehaviorTreeComponent::ResetDecisionTiming()
{
    SetMinimumDecisionInterval(0.0f);
    LastTreeTickTime = -1.0;
    bDeferredByLOD = false;
}

void UFPSBehaviorTreeComponent::TickComponent(
    float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    if (!IsRunning())
    {
        LastTreeTickTime = -1.0;
        bDeferredByLOD = false;
        Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
        return;
    }

    const double Now = GetWorld()->GetTimeSeconds();
    // A Blackboard or task event can wake the tree before its cooldown expires.
    const float Elapsed = LastTreeTickTime >= 0.0 ? static_cast<float>(Now - LastTreeTickTime) : DeltaTime;
    if (LastTreeTickTime >= 0.0 && Elapsed + KINDA_SMALL_NUMBER < MinimumDecisionInterval)
    {
        SetComponentTickIntervalAndCooldown(MinimumDecisionInterval - Elapsed);
        bDeferredByLOD = true;
        return;
    }

    if (bDeferredByLOD && NextTickDeltaTime == 0.0f)
    {
        // Suppress the engine's missed-next-frame diagnostic for an intentional LOD delay.
        LastRequestedDeltaTimeGameTime = static_cast<float>(Now);
    }

    LastTreeTickTime = Now;
    bDeferredByLOD = false;
    Super::TickComponent(Elapsed, TickType, ThisTickFunction);

    // UE may put an idle tree to sleep or schedule a node that is waiting for longer than the LOD interval.
    if (IsComponentTickEnabled() && IsRunning() && MinimumDecisionInterval > GetComponentTickInterval())
    {
        SetComponentTickIntervalAndCooldown(MinimumDecisionInterval);
        bDeferredByLOD = true;
    }
}
