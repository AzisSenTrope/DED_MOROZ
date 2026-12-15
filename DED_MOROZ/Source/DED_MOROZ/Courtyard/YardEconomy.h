#pragma once

#include "CoreMinimal.h"
#include "YardEconomy.generated.h"

USTRUCT()
struct FYardFunds
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta=(ClampMin="0"))
	int32 Wood = 0;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0"))
	int32 Gold = 0;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0"))
	int32 Metal = 0;

	bool operator==(const FYardFunds&) const = default;
	FYardFunds operator+(FYardFunds P) const { return {Wood+P.Wood, Gold+P.Gold, Metal+P.Metal}; }
	FYardFunds operator-(FYardFunds P) const { return {Wood-P.Wood, Gold-P.Gold, Metal-P.Metal}; }
	FYardFunds operator*(int32 N) const { return {Wood*N, Gold*N, Metal*N}; }
	bool Enough() const { return Wood >= 0 && Gold >= 0 && Metal >= 0; }
	FText Label() const
	{
		return FText::Format(NSLOCTEXT("Yard", "Cost", "{0}д {1}з {2}м"), Wood, Gold, Metal);
	}

	FText Deficit() const
	{
		const FYardFunds Missing{FMath::Max(0,-Wood), FMath::Max(0,-Gold), FMath::Max(0,-Metal)};
		return FText::Format(NSLOCTEXT("Yard", "Missing", "Не хватает · {0}"), Missing.Label());
	}
};

class FYardBooking
{
public:
	bool Book(FYardFunds& Stock, FYardFunds Unit, int32 Count = 1)
	{
		const auto Balance = Stock + Reserved - Unit*Count;
		if (Count <= 0 || !Unit.Enough() || !Balance.Enough())
		{
			return false;
		}
		Stock = Balance;
		Reserved = Unit*Count;
		Price = Unit;
		return true;
	}

	void Finish()
	{
		if ((Reserved - Price).Enough())
		{
			Reserved = Reserved - Price;
		}
	}

	void Return(FYardFunds& Stock)
	{
		Stock = Stock + Reserved;
		Reserved = {};
	}
	FYardFunds Rest() const { return Reserved; }

private:
	FYardFunds Reserved;
	FYardFunds Price;
};

enum class EYardJob { Worker, Soldier, Reinforce, Frost };

struct FYardJob
{
	EYardJob Type;
	FYardBooking Booking;
	double Seconds;
};

struct FYardQueue
{
	TArray<FYardJob> Jobs;
	double Due = 0;
	bool Add(FYardFunds& Stock, EYardJob Type, FYardFunds Price, double Duration, double Now)
	{
		FYardJob Order{Type,{},Duration};
		if (!Order.Booking.Book(Stock, Price)) return false;
		if (Jobs.IsEmpty()) Due = Now + Duration;
		Jobs.Add(Order);
		return true;
	}

	void Remove(int32 Index, double Now)
	{
		Jobs.RemoveAt(Index);
		if (!Index) Due = Jobs.IsEmpty() ? 0 : Now + Jobs[0].Seconds;
	}

	void Cancel(FYardFunds& Stock, int32 Index, double Now)
	{
		if (!Jobs.IsValidIndex(Index)) return;
		Jobs[Index].Booking.Return(Stock);
		Remove(Index, Now);
	}

	bool Ready(double Now) const { return !Jobs.IsEmpty() && Now >= Due; }

	void Destroy(FYardFunds& Stock)
	{
		for (int32 I=1; I<Jobs.Num(); ++I) Jobs[I].Booking.Return(Stock);
		Jobs.Reset();
		Due = 0;
	}
};

struct FYardSource
{
	int32 Left = 0;
	double Respawn = 0;
	int32 Take(int32 Count, double Now, double Period)
	{
		const int32 Amount = FMath::Min(Count,Left);
		Left -= Amount;
		if (Amount && !Left && Period > 0) Respawn = Now + Period;
		return Amount;
	}
	void Restore(double Now)
	{
		if (Respawn && Now >= Respawn)
		{
			Respawn = 0;
			Left = 1;
		}
	}
};

inline int32 YardIncome(double& From, double Now, double Period)
{
	const int32 Count = FMath::FloorToInt((Now-From)/Period);
	From += Count*Period;
	return Count;
}
