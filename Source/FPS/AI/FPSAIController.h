#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "FPSAIController.generated.h"

class UFPSBehaviorTreeComponent;

UENUM(BlueprintType)
enum class EFPSAIBehaviorLOD : uint8
{
    Near,
    Medium,
    Far,
    Uninitialized UMETA(Hidden)
};

UCLASS(Abstract, Blueprintable)
class FPS_API AFPSAIController : public AAIController
{
    GENERATED_BODY()

public:
    AFPSAIController(const FObjectInitializer& ObjectInitializer);

protected:
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;

private:
    void UpdateBehaviorLOD();

    UPROPERTY(VisibleAnywhere, Category = "AI|Behavior LOD")
    TObjectPtr<UFPSBehaviorTreeComponent> BehaviorTreeComponent;

    UPROPERTY(EditDefaultsOnly, Category = "AI|Behavior LOD", meta = (ClampMin = "0", Units = "cm"))
    float NearDistance = 1200.0f;

    UPROPERTY(EditDefaultsOnly, Category = "AI|Behavior LOD", meta = (ClampMin = "0", Units = "cm"))
    float MediumDistance = 3000.0f;

    UPROPERTY(EditDefaultsOnly, Category = "AI|Behavior LOD", meta = (ClampMin = "0", Units = "cm"))
    float DistanceHysteresis = 200.0f;

    UPROPERTY(EditDefaultsOnly, Category = "AI|Behavior LOD", meta = (ClampMin = "0", Units = "s"))
    float NearDecisionInterval = 0.05f;

    UPROPERTY(EditDefaultsOnly, Category = "AI|Behavior LOD", meta = (ClampMin = "0", Units = "s"))
    float MediumDecisionInterval = 0.25f;

    UPROPERTY(EditDefaultsOnly, Category = "AI|Behavior LOD", meta = (ClampMin = "0", Units = "s"))
    float FarDecisionInterval = 0.75f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI|Behavior LOD", meta = (AllowPrivateAccess = "true"))
    EFPSAIBehaviorLOD CurrentBehaviorLOD = EFPSAIBehaviorLOD::Uninitialized;

    FTimerHandle BehaviorLODTimer;
};
