#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "YardBuildVisual.h"
#include "YardProgress.h"
#include "YardTypes.h"
#include "YardEconomy.h"
#include "YardHero.h"
#include "YardStructure.generated.h"

class UBoxComponent;
class UWidgetComponent;

UENUM(BlueprintType)
enum class EYardAssembly : uint8
{
	Started, Raising, Completed, Interrupted
};

UCLASS()
class AYardStructure : public AActor
{
	GENERATED_BODY()

public:
	AYardStructure();

	EYardKind Kind = EYardKind::None;
	int32 Health = 0;
	bool bComplete = false;
	int32 MaxHealth = 0;
	EYardItem Loot = EYardItem::Empty;
	FYardSource Resource;
	double IncomeFrom = 0;
	bool IsSource() const { return Kind == EYardKind::Tree || Kind == EYardKind::Scrap; }
	void UpdateLabel();
	void Reinforce();
	float FrostFactor() const;
	bool bOpen = false;

	void Setup(EYardKind Type, bool bReady);
	void Complete();
	bool RequestToggle();
	void BeginWork(const FYardProgress& Work);
	void UpdateWork(const FYardProgress& Work);
	void EndWork(bool bSuccess);

	UPROPERTY(EditDefaultsOnly, Category="Assembly", meta=(ClampMin="0.05", ClampMax="0.9"))
	float FoundationHeight = .28f;

	UPROPERTY(EditDefaultsOnly, Category="Assembly", meta=(ClampMin="0.05", ClampMax="0.95"))
	float UnfinishedHeight = .82f;

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic, Category="Assembly")
	void OnAssembly(EYardAssembly Phase, float Fraction);

	DECLARE_MULTICAST_DELEGATE_TwoParams(FAssemblySignal, EYardAssembly, float);
	FAssemblySignal AssemblySignal;
	void Repair();
	void Hurt(int32 Damage);
	void Shutdown();
	bool IsRecruiter() const { return Kind == EYardKind::Headquarters || Kind == EYardKind::Barracks; }
	FYardQueue Queue;
	TOptional<FVector> Rally;
	TWeakObjectPtr<AYardStructure> RallySource;
	EYardKind RallyKind = EYardKind::None;
	bool bBlocked = false;
	bool bSealed = false;
	FText ExitStatus() const;
	void SetRally(TOptional<FVector> Point, AYardStructure* Target = nullptr);
	void RefreshExit();
	void Produce(EYardJob Type);
	void CancelJob(int32 Index);

	UPROPERTY(EditDefaultsOnly, Category="Defense", meta=(ClampMin="1"))
	float TowerRange = 700.f;

	UPROPERTY(EditDefaultsOnly, Category="Defense", meta=(ClampMin="0.05"))
	float ShotInterval = 1.5f;

	UPROPERTY(EditDefaultsOnly, Category="Defense", meta=(ClampMin="1"))
	int32 TowerDamage = 8;

	UPROPERTY(EditDefaultsOnly, Category="Defense", meta=(ClampMin="1"))
	int32 FrostDamage = 4;

	UPROPERTY(EditDefaultsOnly, Category="Defense", meta=(ClampMin="0.01", ClampMax="1"))
	float FrostSpeedFactor = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category="Defense", meta=(ClampMin="0.05"))
	float FrostSeconds = 2.25f;

private:
	UPROPERTY()
	TObjectPtr<UBoxComponent> Body;
	UPROPERTY()
	TObjectPtr<UWidgetComponent> Label;
	UPROPERTY()
	TObjectPtr<USceneComponent> Model;
	UPROPERTY()
	TObjectPtr<USceneComponent> Leaf;

	UPROPERTY()
	TArray<TObjectPtr<class UStaticMeshComponent>> Flag;
	FTimerHandle TowerTimer;
	FTimerHandle QueueTimer;
	void Schedule();
	void Deliver();
	FYardProgress ActiveWork;
	YardVisual::FWorkGauge Gauge;
	void Assembly(EYardAssembly Phase, float Fraction);
	void ApplyCollision();
	void MakeModel();
	void Shoot();
	void Shatter();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
};
