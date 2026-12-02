#include "PoolActor.h"

#include "ActorPoolManager.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Engine/LatentActionManager.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

APoolActor::APoolActor()
{
	
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;//bReplicates是父类AActor中的一个成员变量，为true说明允许复制
	SetReplicateMovement(true);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("PoolRoot"));
}

void APoolActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APoolActor, bPoolActive);
}

bool APoolActor::IsNetRelevantFor(const AActor* RealViewer, const AActor* ViewTarget,
	const FVector& SrcLocation) const
{
	// Hidden, non-colliding actors normally become irrelevant immediately. Keep nearby
	// idle copies relevant so their inactive state arrives and they can be reused too.
	if (!bPoolActive && !bOnlyRelevantToOwner && !bNetUseOwnerRelevancy &&
		IsWithinNetRelevancyDistance(SrcLocation))
	{
		return true;
	}
	return Super::IsNetRelevantFor(RealViewer, ViewTarget, SrcLocation);
}

void APoolActor::BeginPlay()
{
	Super::BeginPlay();
	// On the server the manager applies the initial idle state after the complete
	// derived BeginPlay, so native subclasses cannot accidentally leave ticks on.
	if (!PoolManager.IsValid())
	{
		ApplyPoolState();
	}
}

void APoolActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AActorPoolManager* Manager = PoolManager.Get())
	{
		Manager->ForgetActor(this);
	}
	PoolManager.Reset();
	Super::EndPlay(EndPlayReason);
}

AActorPoolManager* APoolActor::GetPoolManager() const
{
	return PoolManager.Get();
}

bool APoolActor::ReturnToPool()
{
	AActorPoolManager* Manager = PoolManager.Get();
	return HasAuthority() && Manager && Manager->ReleaseActor(this);
}

void APoolActor::OnRep_PoolActive()
{
	// Gameplay hooks run on the server. Clients apply presentation and tick state only.
	if (HasActorBegunPlay())
	{
		ApplyPoolState();
	}
}

void APoolActor::ApplyPoolState()
{
	if (bAppliedActive == bPoolActive)
	{
		return;
	}
	bAppliedActive = bPoolActive;
	if (bPoolActive)
	{
		SetActorHiddenInGame(false);
		SetActorEnableCollision(bSavedCollision);
		SetActorTickEnabled(bSavedActorTick);
		for (const TWeakObjectPtr<UActorComponent>& Component : SavedTickingComponents)
		{
			if (Component.IsValid())
			{
				Component->SetComponentTickEnabled(true);
			}
		}
		SavedTickingComponents.Reset();
	}
	else
	{
		bSavedCollision = GetActorEnableCollision();
		bSavedActorTick = IsActorTickEnabled();
		SavedTickingComponents.Reset();
		TInlineComponentArray<UActorComponent*> Components(this);
		for (UActorComponent* Component : Components)
		{
			if (Component->IsComponentTickEnabled())
			{
				SavedTickingComponents.Add(Component);
				Component->SetComponentTickEnabled(false);
			}
		}
		SetActorTickEnabled(false);
		SetActorEnableCollision(false);
		SetActorHiddenInGame(true);
	}
}

void APoolActor::ClearPooledTimers()
{
	SetLifeSpan(0.0f);
	GetWorldTimerManager().ClearAllTimersForObject(this);
	GetWorld()->GetLatentActionManager().RemoveActionsForObject(this);
}

void APoolActor::OnPoolActivated_Implementation()
{
}

void APoolActor::OnPoolDeactivated_Implementation()
{
}

bool APoolActor::SetPoolRootComponent(USceneComponent* NewRoot)
{
	if (!IsValid(NewRoot) || NewRoot->GetOwner() != this)
	{
		return false;
	}

	USceneComponent* PreviousRoot = GetRootComponent();

	if (PreviousRoot == NewRoot)
	{
		return true;
	}

	NewRoot->DetachFromComponent(
		FDetachmentTransformRules::KeepWorldTransform);

	const bool bChanged = SetRootComponent(NewRoot);

	if (bChanged && PreviousRoot)
	{
		PreviousRoot->AttachToComponent(
			NewRoot,
			FAttachmentTransformRules::KeepWorldTransform);
	}

	return bChanged;
}