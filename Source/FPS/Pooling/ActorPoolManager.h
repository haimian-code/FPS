#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ActorPoolManager.generated.h"

class APoolActor;

USTRUCT(BlueprintType)
struct FActorPoolConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pooling")
	TSubclassOf<APoolActor> ActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pooling", meta = (ClampMin = "0"))
	int32 InitialSize = 10;

	/** Zero means unlimited growth. A positive value also limits prewarming. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pooling", meta = (ClampMin = "0"))
	int32 MaxSize = 0;
};

/** Strong references keep both checked-out and idle actors tracked by the manager. */
USTRUCT()
struct FActorPoolBucket
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TArray<TObjectPtr<APoolActor>> AllActors;

	UPROPERTY(Transient)
	TArray<TObjectPtr<APoolActor>> AvailableActors;

	int32 MaxSize = 0;
};

/** Place in the level or spawn on the server. Each exact actor class has its own pool. */
UCLASS(Blueprintable)
class FPS_API AActorPoolManager : public AActor
{
	GENERATED_BODY()

public:
	AActorPoolManager();

	/** Applied once during server BeginPlay. Runtime pools can use CreatePool instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pooling")
	TArray<FActorPoolConfig> PoolConfigs;

	/** Server only. Duplicate/abstract classes, negative sizes and InitialSize > MaxSize fail. */
	UFUNCTION(BlueprintCallable, Category = "Pooling")
	bool CreatePool(TSubclassOf<APoolActor> ActorClass, int32 InitialSize = 10, int32 MaxSize = 0);

	/** Server only. Returns null if the pool is unregistered, full or spawning fails. */
	UFUNCTION(BlueprintCallable, Category = "Pooling", meta = (DeterminesOutputType = "ActorClass"))
	APoolActor* AcquireActor(TSubclassOf<APoolActor> ActorClass, const FTransform& SpawnTransform);

	/** Server only. Rejects foreign actors and duplicate/reentrant returns. */
	UFUNCTION(BlueprintCallable, Category = "Pooling")
	bool ReleaseActor(APoolActor* Actor);

	UFUNCTION(BlueprintPure, Category = "Pooling")
	int32 GetPoolSize(TSubclassOf<APoolActor> ActorClass) const;

	UFUNCTION(BlueprintPure, Category = "Pooling")
	int32 GetAvailableCount(TSubclassOf<APoolActor> ActorClass) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pooling")
	bool bLocalPool = false;
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	friend class APoolActor;
	APoolActor* SpawnPooledActor(TSubclassOf<APoolActor> ActorClass);
	void ForgetActor(APoolActor* Actor);
	bool CanManagePool() const;

	UPROPERTY(Transient)
	TMap<TSubclassOf<APoolActor>, FActorPoolBucket> Pools;

	bool bShuttingDown = false;
};
