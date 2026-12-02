#include "ActorPoolManager.h"

#include "PoolActor.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

AActorPoolManager::AActorPoolManager()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("PoolManagerRoot"));
}

void AActorPoolManager::BeginPlay()
{
	Super::BeginPlay();
	if (CanManagePool())
	{
		// Copy because a pooled actor's construction/BeginPlay may edit the manager.
		const TArray<FActorPoolConfig> Configs = PoolConfigs;
		for (const FActorPoolConfig& Config : Configs)
		{
			CreatePool(Config.ActorClass, Config.InitialSize, Config.MaxSize);
		}
	}
}

bool AActorPoolManager::CanManagePool() const
{
	const bool bAllowed =
		bLocalPool || (HasAuthority() && GetNetMode() != NM_Client);

	return bAllowed &&
		!bShuttingDown &&
		!IsActorBeingDestroyed() &&
		(HasActorBegunPlay() || IsActorBeginningPlay());
}

bool AActorPoolManager::CreatePool(TSubclassOf<APoolActor> ActorClass, int32 InitialSize, int32 MaxSize)
{
	if (!CanManagePool() || !ActorClass || ActorClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated) ||
		InitialSize < 0 || MaxSize < 0 || (MaxSize > 0 && InitialSize > MaxSize) || Pools.Contains(ActorClass))
	{
		return false;
	}
	Pools.Add(ActorClass).MaxSize = MaxSize;
	for (int32 Index = 0; Index < InitialSize; ++Index)
	{
		if (!SpawnPooledActor(ActorClass))
		{
			// A partial prewarm remains usable and may grow on subsequent acquires.
			return false;
		}
	}
	return true;
}

APoolActor* AActorPoolManager::SpawnPooledActor(TSubclassOf<APoolActor> ActorClass)
{
	const FActorPoolBucket* Bucket = Pools.Find(ActorClass);
	if (!CanManagePool() || !Bucket || (Bucket->MaxSize > 0 && Bucket->AllActors.Num() >= Bucket->MaxSize))
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.OverrideLevel = GetLevel();
	Params.bDeferConstruction = true;
	const FTransform InitialTransform = GetActorTransform();
	APoolActor* Actor = GetWorld()->SpawnActor<APoolActor>(ActorClass, InitialTransform, Params);
	if (!IsValid(Actor))
	{
		return nullptr;
	}
	Actor->PoolManager = this;
	Actor->bPoolActive = false;
	Pools.FindChecked(ActorClass).AllActors.Add(Actor);
	Actor->FinishSpawning(InitialTransform);
	// Never retain a map reference over construction scripts or user lifecycle hooks.
	if (!IsValid(Actor) || Actor->IsActorBeingDestroyed() || !CanManagePool())
	{
		ForgetActor(Actor);
		if (IsValid(Actor))
		{
			Actor->Destroy();
		}
		return nullptr;
	}
	Actor->ApplyPoolState();
	Actor->ClearPooledTimers();
	Pools.FindChecked(ActorClass).AvailableActors.Add(Actor);
	return Actor;
}

APoolActor* AActorPoolManager::AcquireActor(TSubclassOf<APoolActor> ActorClass, const FTransform& SpawnTransform)
{
	if (!CanManagePool() || SpawnTransform.ContainsNaN())
	{
		return nullptr;
	}
	FActorPoolBucket* Bucket = Pools.Find(ActorClass);
	if (!Bucket)
	{
		return nullptr;
	}
	if (Bucket->AvailableActors.IsEmpty())
	{
		if (!SpawnPooledActor(ActorClass))
		{
			return nullptr;
		}
		Bucket = Pools.Find(ActorClass);
	}
	APoolActor* Actor = Bucket->AvailableActors.Pop(false);
	Actor->bPoolTransitioning = true;
	Actor->FlushNetDormancy();
	Actor->SetNetDormancy(DORM_Awake);
	Actor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Actor->SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
	Actor->bPoolActive = true;
	Actor->ApplyPoolState();
	Actor->OnPoolActivated();
	Actor->bPoolTransitioning = false;
	if (!IsValid(Actor) || Actor->IsActorBeingDestroyed() || !CanManagePool())
	{
		return nullptr;
	}
	Actor->ForceNetUpdate();
	return Actor;
}

bool AActorPoolManager::ReleaseActor(APoolActor* Actor)
{
	if (!CanManagePool() || !IsValid(Actor) || Actor->IsActorBeingDestroyed() ||
		Actor->PoolManager.Get() != this || !Actor->bPoolActive || Actor->bPoolTransitioning)
	{
		return false;
	}
	Actor->bPoolTransitioning = true;
	Actor->FlushNetDormancy();
	Actor->SetNetDormancy(DORM_Awake);
	Actor->bPoolActive = false;
	Actor->ApplyPoolState();
	Actor->OnPoolDeactivated();
	if (!IsValid(Actor) || Actor->IsActorBeingDestroyed() || !CanManagePool())
	{
		Actor->bPoolTransitioning = false;
		return false;
	}
	Actor->ClearPooledTimers();
	Actor->SetOwner(nullptr);
	Actor->SetInstigator(nullptr);
	Actor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Actor->bPoolTransitioning = false;
	if (!IsValid(Actor) || Actor->IsActorBeingDestroyed() || !CanManagePool())
	{
		return false;
	}
	Actor->ForceNetUpdate();
	Pools.FindChecked(Actor->GetClass()).AvailableActors.Add(Actor);
	return true;
}

int32 AActorPoolManager::GetPoolSize(TSubclassOf<APoolActor> ActorClass) const
{
	const FActorPoolBucket* Bucket = Pools.Find(ActorClass);
	return Bucket ? Bucket->AllActors.Num() : 0;
}

int32 AActorPoolManager::GetAvailableCount(TSubclassOf<APoolActor> ActorClass) const
{
	const FActorPoolBucket* Bucket = Pools.Find(ActorClass);
	return Bucket ? Bucket->AvailableActors.Num() : 0;
}

void AActorPoolManager::ForgetActor(APoolActor* Actor)
{
	if (FActorPoolBucket* Bucket = Pools.Find(Actor->GetClass()))
	{
		Bucket->AllActors.RemoveSingleSwap(Actor);
		Bucket->AvailableActors.RemoveSingleSwap(Actor);
	}
}

void AActorPoolManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bShuttingDown = true;
	TArray<TObjectPtr<APoolActor>> ActorsToDestroy;
	for (const TPair<TSubclassOf<APoolActor>, FActorPoolBucket>& Entry : Pools)
	{
		ActorsToDestroy.Append(Entry.Value.AllActors);
	}
	Pools.Empty();
	for (APoolActor* Actor : ActorsToDestroy)
	{
		if (IsValid(Actor))
		{
			Actor->PoolManager.Reset();
			Actor->Destroy();
		}
	}
	Super::EndPlay(EndPlayReason);
}
