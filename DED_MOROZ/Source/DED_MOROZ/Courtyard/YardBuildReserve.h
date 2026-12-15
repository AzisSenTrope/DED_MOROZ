#pragma once

#include "CoreMinimal.h"
#include "YardTypes.h"
#include "YardTerrain.h"
#include "YardBuildReserve.generated.h"

USTRUCT(BlueprintType)
struct FYardBuildSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Build", meta=(ClampMin="0"))
	int32 StartingMaterials = 24;

	UPROPERTY(EditAnywhere, Category="Build", meta=(ClampMin="1"))
	int32 WallPrice = 3;

	UPROPERTY(EditAnywhere, Category="Build", meta=(ClampMin="1"))
	int32 GatePrice = 4;

	UPROPERTY(EditAnywhere, Category="Build", meta=(ClampMin="1"))
	int32 TowerPrice = 5;

	UPROPERTY(EditAnywhere, Category="Build", meta=(ClampMin="1"))
	int32 RepairPrice = 1;

	UPROPERTY(EditAnywhere, Category="Build", meta=(ClampMin="1"))
	int32 RepairAmount = 2;

	UPROPERTY(EditAnywhere, Category="Build", meta=(ClampMin="1"))
	int32 MaxHealth = 8;

	UPROPERTY(EditAnywhere, Category="Build", meta=(ClampMin="1"))
	int32 SpeakerHealth = 4;

	UPROPERTY(EditAnywhere, Category="Build", meta=(ClampMin="100", Units="cm"))
	int32 CellSize = 200;

	UPROPERTY(EditAnywhere, Category="Build", meta=(ClampMin="1", Units="cm"))
	double WorkDistance = 238;

	double HalfExtent() const { return CellSize * .49; }

	// Границы для центров клеток в координатах мира, см.
	UPROPERTY(EditAnywhere, Category="Build")
	FVector2D BuildMin = FVector2D(-1000, -1400);

	UPROPERTY(EditAnywhere, Category="Build")
	FVector2D BuildMax = FVector2D(1000, 1400);

	FYardTerrain Terrain;
	int32 Price(EYardKind Kind) const;
	TArray<FVector> Cells(EYardKind Type, FVector Start, FVector End) const;
	bool Contains(FVector Center) const;
};

class FYardBuildReserve
{
public:
	static int32 RepairedHealth(int32 Current, const FYardBuildSettings& Settings)
	{
		return Current + FMath::Min(Settings.MaxHealth - Current, Settings.RepairAmount);
	}

	bool TryBook(int32& Stock, int32 Price, int32 Count, bool bRepair = false)
	{
		const int32 Available = Stock + Reserved;
		if (Price <= 0 || Count <= 0 || Count > Available / Price)
		{
			return false;
		}

		Reserved = Price * Count;
		UnitPrice = Price;
		bIsRepair = bRepair;
		Stock = Available - Reserved;
		return true;
	}

	int32 Amount() const { return Reserved; }

	void FinishOne()
	{
		if (Reserved > 0)
		{
			Reserved -= UnitPrice;
		}
	}

	void Cancel(int32& Stock)
	{
		Stock += Reserved;
		Reserved = 0;
	}

	void TargetLost(int32& Stock)
	{
		if (!bIsRepair)
		{
			FinishOne();
		}
		Cancel(Stock);
	}

private:
	int32 Reserved = 0;
	int32 UnitPrice = 0;
	bool bIsRepair = false;
};
