#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PoolActor.generated.h"

class AActorPoolManager;
class UActorComponent;

/** Base for actors explicitly acquired from and returned to an ActorPoolManager. */
UCLASS(Blueprintable)
class FPS_API APoolActor : public AActor
{
	GENERATED_BODY()

public:
	APoolActor();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;//向UE的网络复制系统提供该类所需要进行复制的属性以及复制配置
	virtual bool IsNetRelevantFor(const AActor* RealViewer, const AActor* ViewTarget,
		const FVector& SrcLocation) const override;

	/** Server only. Returns false for unmanaged, already returned or transitioning actors. */
	UFUNCTION(BlueprintCallable, Category = "Pooling")
	bool ReturnToPool();

	UFUNCTION(BlueprintPure, Category = "Pooling")
	bool IsPoolActive() const { return bPoolActive; }

	/** The manager exists on the server. Client copies do not own a pool. */
	UFUNCTION(BlueprintPure, Category = "Pooling")
	AActorPoolManager* GetPoolManager() const;

	UFUNCTION(BlueprintCallable, Category = "Pooling")
	bool SetPoolRootComponent(USceneComponent* NewRoot);
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Server only, once per acquire, after placement and activation. Reset gameplay state here. */
	UFUNCTION(BlueprintNativeEvent, Category = "Pooling")
	void OnPoolActivated();
	virtual void OnPoolActivated_Implementation();

	/** Server only, once per return. Stop AI, effects and externally owned callbacks here. */
	UFUNCTION(BlueprintNativeEvent, Category = "Pooling")
	void OnPoolDeactivated();
	virtual void OnPoolDeactivated_Implementation();

private:
	friend class AActorPoolManager;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActorPoolManager> PoolManager;

	UPROPERTY(ReplicatedUsing = OnRep_PoolActive)
	bool bPoolActive = true;

	UFUNCTION()
	void OnRep_PoolActive();

	void ApplyPoolState();
	void ClearPooledTimers();

	bool bAppliedActive = true;
	bool bPoolTransitioning = false;
	bool bSavedActorTick = false;
	bool bSavedCollision = true;
	TArray<TWeakObjectPtr<UActorComponent>> SavedTickingComponents;
};
