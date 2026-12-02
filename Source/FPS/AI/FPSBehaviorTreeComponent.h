#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "FPSBehaviorTreeComponent.generated.h"

UCLASS()
class FPS_API UFPSBehaviorTreeComponent : public UBehaviorTreeComponent
{
    GENERATED_BODY()

public:
    void SetMinimumDecisionInterval(float Interval);
    void ResetDecisionTiming();

protected:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    float MinimumDecisionInterval = 0.0f;
    double LastTreeTickTime = -1.0;
    bool bDeferredByLOD = false;
};
