#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "YardCombatRules.h"
#include "YardHero.h"
#include "YardCombatComponent.generated.h"

class AYardCharacter;
class AYardMode;

UCLASS()
class UYardCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UYardCombatComponent();

	UPROPERTY(EditDefaultsOnly, Category="Combat")
	FYardAttack Strike;

	UPROPERTY(EditDefaultsOnly, Category="Combat")
	FYardAttack Throw;

	UPROPERTY(EditDefaultsOnly, Category="Combat", meta=(ClampMin="1", Units="cm/s"))
	float SnowballSpeed = 1400.f;

	UPROPERTY(EditDefaultsOnly, Category="Combat", meta=(ClampMin="1", Units="cm"))
	float DashDistance = 460.f;

	UPROPERTY(EditDefaultsOnly, Category="Combat", meta=(ClampMin="0", Units="s"))
	float DashCooldown = 4.f;

	#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
	int32 Throws = 0;
#endif
	bool CanAttack(AActor* Target) const { return DamageAgainst(Target)>0; }
	bool Attack(AActor* Target);
	UPROPERTY(EditDefaultsOnly, Category="Combat", meta=(ClampMin="0"))
	float ChainCells = 6;
	void RequestContinuation();
	void ContinueAttack();
	void DeferPickup(AActor* Target);
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
	int32 Searches = 0;
#endif
	void Defend(AActor* Target);
	bool bStationary = false;
	void DeferMove(FVector Position, EYardMove Movement);
	bool HasDeferredOrder() const { return Deferred.IsSet(); }
	AActor* Target() const { return TargetActor.Get(); }
	bool IsTargeting(const AActor* Other) const { return TargetActor.Get() == Other; }
	void Cancel();
	void ResetCombat();
	bool Dash(FVector Point);
	bool Use(EYardSkill Skill,FVector Point,AActor* Target);
	bool IsNova() const { return Casting == EYardSkill::Nova; }
	UPROPERTY(EditDefaultsOnly, Category="Combat|Skills", meta=(Units="cm"))
	float NovaRadius = 300.f;
	UPROPERTY(EditDefaultsOnly, Category="Combat|Skills", meta=(Units="s"))
	float NovaWindup = .5f;
	UPROPERTY(EditDefaultsOnly, Category="Combat|Skills", meta=(Units="s"))
	float HeavyWindup = .7f;
	UPROPERTY(EditDefaultsOnly, Category="Combat|Skills", meta=(Units="s"))
	float HeavyCooldown = 4;
	UPROPERTY(EditDefaultsOnly, Category="Combat|Skills", meta=(Units="s"))
	float NovaCooldown = 6;
	void Slow(float Factor, float Seconds);
	float WalkSpeed(const FYardHero& Loadout) const;
	void RefreshLoadout() { UpdateSpeed(); }
	float DashRemaining() const;
	bool IsWindingUp() const { return Clock.IsWindingUp(); }
	bool IsAttacking() const { return Clock.IsWindingUp() || TargetActor.IsValid(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	UPROPERTY()
	TObjectPtr<AYardCharacter> Fighter;

	UPROPERTY()
	TObjectPtr<AYardMode> Mode;

	EYardSkill Casting = EYardSkill::Empty;
	void ContactSkill(AActor* Target);
	FTimerHandle Sprint;
	float SlowFactor = 1.f;
	void UpdateSpeed();
	enum class EOrder : uint8 { Move, Attack, Dash, Skill, Pickup };
	struct FOrder
	{
		EOrder Kind;
		bool bArena;
		FVector Point;
		TWeakObjectPtr<AActor> Target;
		EYardMove Movement = EYardMove::Point;
		EYardSkill Skill = EYardSkill::Empty;
	};
	TOptional<FOrder> Deferred;
	// Смена жизни или зоны всегда проходит через StopOrder и увеличивает версию.
	struct FContinuation
	{
		uint32 Version;
		bool bArena;
		double Deadline;
	};
	TOptional<FContinuation> Continuation;
	uint32 OrderVersion = 0;
	bool StartAttack(AActor* Target, bool bAuto);
	TWeakObjectPtr<AActor> TargetActor;
	FVector LastGoal = FVector::ZeroVector;
	FYardAttackClock Clock;
	bool bWaitingForRepeat = false;
	double NextRepathAt = 0;
	double DashReadyAt = 0;
	FTimerHandle SlowTimer;
	bool bFast = false;
	void EndSprint();

	const FYardAttack& Settings() const;
	int32 DamageAgainst(AActor* Target) const;
	bool InReach(AActor* Target) const;
	void Defer(const FOrder& Order);
	void ExecuteDeferred();
	void ApproachTarget(AActor* Target, double Now);
	void ResolveContact(AActor* Target, int32 Damage);
	void EndSlow();
};
