#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlueprintBase.h"
#include "FPSAIAttackTask.generated.h"

UCLASS(Abstract, Blueprintable)
class FPS_API UFPSAIAttackTask : public UBTTask_BlueprintBase
{
    GENERATED_BODY()
};
