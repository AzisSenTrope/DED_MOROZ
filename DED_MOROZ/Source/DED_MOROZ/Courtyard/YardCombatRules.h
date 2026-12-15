#pragma once

#include "CoreMinimal.h"
#include "YardTypes.h"
#include "YardCombatRules.generated.h"

class UNiagaraSystem;

USTRUCT(BlueprintType)
struct FYardAttack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Combat", meta=(ClampMin="1", Units="cm"))
	float Range = 215.f;

	UPROPERTY(EditAnywhere, Category="Combat", meta=(ClampMin="1"))
	int32 CharacterDamage = 12;

	UPROPERTY(EditAnywhere, Category="Combat", meta=(ClampMin="1"))
	int32 StructureDamage = 2;

	UPROPERTY(EditAnywhere, Category="Combat", meta=(ClampMin="1"))
	int32 SpeakerDamage = 2;

	UPROPERTY(EditAnywhere, Category="Combat", meta=(ClampMin="1"))
	int32 SiegeBonus = 1;

	UPROPERTY(EditAnywhere, Category="Combat", meta=(ClampMin="0"))
	float Windup = 0.4f;

	UPROPERTY(EditAnywhere, Category="Combat", meta=(ClampMin="0", ClampMax="1"))
	float ContactFraction = 0.8f;

	UPROPERTY(EditAnywhere, Category="Combat", meta=(ClampMin="0"))
	float Recovery = 0.55f;

	UPROPERTY(EditAnywhere, Category="Combat")
	TObjectPtr<UNiagaraSystem> ImpactEffect = nullptr;

	float ContactDelay() const { return Windup * ContactFraction; }

	int32 Damage(bool bSanta, EYardKind Target, bool bSiege) const
	{
		if (!bSanta)
		{
			return Target == EYardKind::Santa ? CharacterDamage : 0;
		}
		switch (Target)
		{
		case EYardKind::Survivor:
			return CharacterDamage;
		case EYardKind::Speaker:
			return SpeakerDamage;
		case EYardKind::Wall:
		case EYardKind::Gate:
		case EYardKind::Tower:
		case EYardKind::IceTower:
		case EYardKind::Headquarters:
		case EYardKind::Generator:
		case EYardKind::Barracks:
		case EYardKind::Workshop:
		case EYardKind::Festival:
		case EYardKind::Escape:
		case EYardKind::Barrier:
			return StructureDamage + (bSiege ? SiegeBonus : 0);
		default:
			return 0;
		}
	}
};

struct FYardAttackClock
{
	bool IsWindingUp() const { return bWindingUp; }
	bool IsReady(double Now) const { return !bWindingUp && Now >= ReadyAt; }

	bool Start(double Now, const FYardAttack& Attack)
	{
		if (!IsReady(Now))
		{
			return false;
		}
		bWindingUp = true;
		ContactAt = Now + Attack.ContactDelay();
		Recovery = Attack.Recovery;
		return true;
	}

	bool Contact(double Now)
	{
		if (!bWindingUp || Now < ContactAt)
		{
			return false;
		}
		bWindingUp = false;
		ReadyAt = Now + Recovery;
		return true;
	}

	// Прерывание броска или выход из зоны не обнуляют уже начатое восстановление.
	void Cancel() { bWindingUp = false; }

private:
	bool bWindingUp = false;
	double ContactAt = 0;
	double ReadyAt = 0;
	double Recovery = 0;
};
