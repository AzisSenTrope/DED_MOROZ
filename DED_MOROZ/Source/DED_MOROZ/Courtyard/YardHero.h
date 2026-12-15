#pragma once
#include "CoreMinimal.h"
#include "YardHero.generated.h"

enum class EYardItem : uint8
{
	Empty, Heal, Hammer, Maul, Coat, Fur, Charm, Hat, Gloves, Boots, Belt, Pants, LifeRing, HealRing
};
enum class EYardReward : uint8 { Speaker, Guard, Festival, Fair, Mill, Pier };

enum class EYardSkill : uint8 { Empty, Dash, Heavy, Nova, Haste, Ward, Siege, Test1, Test2, Test3, Test4, Test5 };

USTRUCT(BlueprintType)
struct FYardHeroSettings
{
	GENERATED_BODY()

	/** Опыт для уровней 2–5 в порядке возрастания. */
	UPROPERTY(EditAnywhere, Category="Rewards", EditFixedSize, meta=(ClampMin="1"))
	TArray<int32> Thresholds{2,5,9,14};
	UPROPERTY(EditAnywhere, Category="Rewards", meta=(ClampMin="1"))
	int32 KillXP = 1;
	UPROPERTY(EditAnywhere, Category="Rewards", meta=(ClampMin="0"))
	int32 QuestGold = 4;
	UPROPERTY(EditAnywhere, Category="Rewards", meta=(ClampMin="0"))
	int32 QuestXP = 1;
	UPROPERTY(EditAnywhere, Category="Rewards", meta=(ClampMin="0"))
	int32 GuardGold = 2;
	UPROPERTY(EditAnywhere, Category="Rewards", meta=(ClampMin="0"))
	int32 SettlementGold = 4;
	UPROPERTY(EditAnywhere, Category="Rewards", meta=(ClampMin="0"))
	int32 SettlementXP = 1;
	UPROPERTY(EditAnywhere, Category="Rewards", meta=(ClampMin="0"))
	int32 KillGold = 1;
	UPROPERTY(EditAnywhere, Category="Rewards", meta=(ClampMin="0"))
	int32 FirstGold = 4;
	UPROPERTY(EditAnywhere, Category="Rewards", meta=(ClampMin="0"))
	int32 FirstXP = 3;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 HealPrice = 1;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 HammerPrice = 4;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 MaulPrice = 6;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 CoatPrice = 3;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 FurPrice = 5;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 CharmPrice = 4;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 HatPrice = 3;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 GlovesPrice = 4;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 BootsPrice = 5;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 BeltPrice = 3;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 PantsPrice = 4;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 LifeRingPrice = 2;
	UPROPERTY(EditAnywhere, Category="Price", meta=(ClampMin="0"))
	int32 HealRingPrice = 3;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 HealHealth = 20;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0.05", Units="s"))
	float HealSeconds = 5.0;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 HammerDamage = 1;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 MaulDamage = 2;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 CoatHealth = 10;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 FurHealth = 20;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0", ClampMax="99"))
	int32 CharmPercent = 20;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 HatHealth = 5;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 GlovesDamage = 1;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 BootsPercent = 5;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 BeltHeal = 5;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 PantsHealth = 8;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 LifeRingHealth = 3;
	UPROPERTY(EditAnywhere, Category="Items", meta=(ClampMin="0"))
	int32 HealRingHeal = 2;
	UPROPERTY(EditAnywhere, Category="Skills", meta=(ClampMin="0"))
	int32 HeavyDamage = 2;
	UPROPERTY(EditAnywhere, Category="Skills", meta=(ClampMin="0"))
	int32 SiegeDamage = 1;
	UPROPERTY(EditAnywhere, Category="Skills", meta=(ClampMin="0", ClampMax="99"))
	int32 HastePercent = 20;
	UPROPERTY(EditAnywhere, Category="Skills", meta=(ClampMin="0.05", Units="s"))
	float SprintSeconds = 2.0;
	UPROPERTY(EditAnywhere, Category="Skills", meta=(ClampMin="0", ClampMax="99"))
	int32 WardPercent = 50;
};

// Единственная запись типа и идентификатора на вещь. Сетка хранит ссылки на начала прямоугольников.
struct FYardBag
{
	static constexpr int32 Columns = 10;
	static constexpr int32 Rows = 6;
	static constexpr int32 Capacity = Columns * Rows;
	static constexpr int32 EquipmentCount = 10;
	static constexpr int32 FirstRing = 8;
	static constexpr int32 SecondRing = 9;

	EYardItem Bag[Capacity]{};
	EYardItem Worn[EquipmentCount]{};
	int32 Revision = 0;

	static FIntPoint Size(EYardItem Item);
	static int32 Slot(EYardItem Item);
	static bool FitsSlot(EYardItem Item,int32 Destination);
	int32 Origin(int32 Index) const;
	int32 IdAt(int32 Index) const;
	EYardItem ItemAt(int32 Index) const;
	int32 Count() const;
	bool Add(EYardItem Item);
	bool CanTransfer(int32 From,int32 To) const;
	bool Transfer(int32 From,int32 To);
	bool Equip(int32 Index,int32 Destination);
	bool Unequip(int32 Index);
	bool Quick(int32 Index);
	bool Sort();

protected:
	void Remove(int32 Start);

private:
	// В ячейке хранится начало + 1. Ноль означает свободную ячейку.
	uint8 Cells[Capacity]{};
	int32 Ids[Capacity+EquipmentCount]{};
	int32 NextId = 1;

	bool FitsBounds(EYardItem Item,int32 At) const;
	bool Place(EYardItem Item,int32 Id,int32 At);
	bool Insert(EYardItem Item,int32 Id);
	bool TryMove(int32 From,int32 To);
};

struct FYardHero : FYardBag
{
	FYardHeroSettings Settings;
	int32 Gold = 0;
	int32 Experience = 0;
	uint64 RewardFrame = 0;
	int32 CombatXP = 0;
	int32 BonusXP = 0;
	void Grant(int32 Combat, int32 Bonus)
	{
		if (RewardFrame != GFrameCounter)
		{
			RewardFrame = GFrameCounter;
			CombatXP = BonusXP = 0;
		}
		CombatXP += Combat;
		BonusXP += Bonus;
		Experience += Combat + Bonus;
	}
	TSet<EYardReward> Claimed;
	bool bArenaWon = false;
	int32 Pending = 0;
	TSet<EYardSkill> Learned{EYardSkill::Dash};
	EYardSkill Bar[10]{};
	double Ready[12]{};
	FYardHero() { Bar[4] = EYardSkill::Dash; }
	int32 Next() const
	{
		for (int32 Goal : Settings.Thresholds) if (Goal>Experience) return Goal-Experience;
		return 0;
	}
	int32 Level() const
	{
		int32 Value = 1;
		for (int32 Goal : Settings.Thresholds) Value += Experience >= Goal;
		return Value;
	}
	int32 Points() const { return Level()-Learned.Num(); }
	bool CanLearn(EYardSkill Skill) const
	{
		using S = EYardSkill;
		if (Skill < S::Heavy || Skill > S::Siege || Learned.Contains(Skill) || Points()<=0) return false;
		if (Skill >= S::Haste)
		{
			if (Level()<3 || !Learned.Contains(Skill == S::Siege ? S::Heavy : Skill == S::Ward ? S::Nova : S::Dash) ||
				(Skill == S::Siege && !bArenaWon)) return false;
		}
		return true;
	}
	bool Learn(EYardSkill Skill)
	{
		if (!CanLearn(Skill)) return false;
		Learned.Add(Skill);
		return true;
	}

	bool CanAssign(EYardSkill Skill,int32 Index) const
	{
		return Index>=0 && Index<10 && (Skill==EYardSkill::Empty ||
			(Learned.Contains(Skill) && (Skill>=EYardSkill::Haste)==(Index>=8)));
	}
	bool Assign(EYardSkill Skill,int32 Index)
	{
		if (!CanAssign(Skill,Index)) return false;
		for (auto& Value : Bar) if (Value == Skill) Value = EYardSkill::Empty;
		Bar[Index] = Skill;
		return true;
	}
	bool Active(EYardSkill Skill) const
	{
		for (auto Value : Bar) if (Skill == Value) return true;
		return false;
	}

	double HealReady = 0;
	int32 Price(EYardItem Item) const;
	bool Buy(EYardItem Item);
	bool Heal(int32& Health,int32 Max,double Now,int32 Index=INDEX_NONE);
	int32 Power() const;
	int32 Vitality() const;
	int32 Healing() const;
	int32 StrikeBonus() const;
	float WalkSpeed(float Base,bool bFast,float SlowFactor) const;
	float DashFactor() const;
	bool Claim(EYardReward Event)
	{
		if (Claimed.Contains(Event)) return false;
		Claimed.Add(Event);
		if (Event >= EYardReward::Fair)
		{
			Gold += Settings.SettlementGold;
			Grant(0, Settings.SettlementXP);
			return true;
		}
		Gold += Event == EYardReward::Guard ? Settings.GuardGold : Settings.QuestGold;
		if (Event != EYardReward::Guard) Grant(0, Settings.QuestXP);
		return true;
	}
	bool Settle(bool Cleared, double Now, double Deadline)
	{
		const int32 Earned = Pending;
		Pending = 0;
		if (!Cleared || Now >= Deadline || Earned != 4) return false;
		Gold += Earned * Settings.KillGold;
		if (!bArenaWon)
		{
			Gold += Settings.FirstGold;
			Grant(0, Settings.FirstXP);
		}
		bArenaWon = true;
		return true;
	}
};
