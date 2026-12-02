#include "FPSAIController.h"

#include "Engine/World.h"
#include "FPSBehaviorTreeComponent.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

namespace
{
    constexpr float DistanceCheckInterval = 0.2f;

    bool IsLivingPlayer(const APawn* Pawn)
    {
        if (!IsValid(Pawn))
        {
            return false;
        }

        // The player blueprint retains its health variable and leaves dead pawns possessed.
        static const FName PlayerHealthProperty(TEXT("玩家血量"));
        const auto* Health = FindFProperty<FDoubleProperty>(Pawn->GetClass(), PlayerHealthProperty);
        return !Health || Health->GetPropertyValue_InContainer(Pawn) > 0.0;
    }
}

AFPSAIController::AFPSAIController(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    BehaviorTreeComponent = CreateDefaultSubobject<UFPSBehaviorTreeComponent>(TEXT("BehaviorTreeComponent"));
    BrainComponent = BehaviorTreeComponent;
}

void AFPSAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    if (!HasAuthority() || !GetPawn())
    {
        return;
    }

    CurrentBehaviorLOD = EFPSAIBehaviorLOD::Uninitialized;
    UpdateBehaviorLOD();

    // Spread distance checks across frames when many AIs are spawned together.
    const float FirstDelay = DistanceCheckInterval * (1 + GetUniqueID() % 20) / 20.0f;
    GetWorldTimerManager().SetTimer(
        BehaviorLODTimer, this, &AFPSAIController::UpdateBehaviorLOD, DistanceCheckInterval, true, FirstDelay);
}

void AFPSAIController::OnUnPossess()
{
    GetWorldTimerManager().ClearTimer(BehaviorLODTimer);
    Super::OnUnPossess();
    BehaviorTreeComponent->ResetDecisionTiming();
    CurrentBehaviorLOD = EFPSAIBehaviorLOD::Uninitialized;
}

void AFPSAIController::UpdateBehaviorLOD()
{
    const APawn* ControlledPawn = GetPawn();
    if (!ControlledPawn)
    {
        return;
    }

    const float Near = FMath::Max(0.0f, NearDistance);
    const float Medium = FMath::Max(Near, MediumDistance);
    const float Hysteresis = FMath::Clamp(DistanceHysteresis, 0.0f, FMath::Min(Near, (Medium - Near) * 0.5f));
    const bool bInitialized = CurrentBehaviorLOD != EFPSAIBehaviorLOD::Uninitialized;
    const bool bNear = CurrentBehaviorLOD == EFPSAIBehaviorLOD::Near;
    const bool bFar = CurrentBehaviorLOD == EFPSAIBehaviorLOD::Far;
    const float NearLimit = Near + (bInitialized ? (bNear ? Hysteresis : -Hysteresis) : 0.0f);
    const float MediumLimit = Medium + (bInitialized ? (bFar ? -Hysteresis : Hysteresis) : 0.0f);

    const FVector AILocation = ControlledPawn->GetActorLocation();
    double NearestDistanceSquared = TNumericLimits<double>::Max();
    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        const APlayerController* Player = It->Get();
        const APawn* PlayerPawn = Player ? Player->GetPawn() : nullptr;
        if (IsLivingPlayer(PlayerPawn))
        {
            NearestDistanceSquared = FMath::Min(
                NearestDistanceSquared, FVector::DistSquared(AILocation, PlayerPawn->GetActorLocation()));
        }
    }

    const float NearInterval = FMath::Max(0.0f, NearDecisionInterval);
    const float MediumInterval = FMath::Max(NearInterval, MediumDecisionInterval);
    if (NearestDistanceSquared <= FMath::Square(static_cast<double>(NearLimit)))
    {
        CurrentBehaviorLOD = EFPSAIBehaviorLOD::Near;
        BehaviorTreeComponent->SetMinimumDecisionInterval(NearInterval);
    }
    else if (NearestDistanceSquared <= FMath::Square(static_cast<double>(MediumLimit)))
    {
        CurrentBehaviorLOD = EFPSAIBehaviorLOD::Medium;
        BehaviorTreeComponent->SetMinimumDecisionInterval(MediumInterval);
    }
    else
    {
        CurrentBehaviorLOD = EFPSAIBehaviorLOD::Far;
        BehaviorTreeComponent->SetMinimumDecisionInterval(FMath::Max(MediumInterval, FarDecisionInterval));
    }
}
