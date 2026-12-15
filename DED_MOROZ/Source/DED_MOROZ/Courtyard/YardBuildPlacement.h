#pragma once

#include "CoreMinimal.h"

namespace YardBuild
{
	inline bool OutsideCells(FVector Position, TConstArrayView<FVector> Cells, double HalfSize, double Radius)
	{
		// В проекции на землю проверяем расстояние от центра капсулы до края каждой секции.
		for (const FVector& Cell : Cells)
		{
			const double X = FMath::Max(0., FMath::Abs(Position.X - Cell.X) - HalfSize);
			const double Y = FMath::Max(0., FMath::Abs(Position.Y - Cell.Y) - HalfSize);
			if (X * X + Y * Y <= Radius * Radius)
			{
				return false;
			}
		}
		return true;
	}

	inline bool FindStand(FVector From, FVector Point, double Distance, TConstArrayView<FVector> Cells,
		double HalfSize, double Radius, TFunctionRef<bool(FVector)> Available, FVector& Result)
	{
		TArray<FVector, TInlineAllocator<8>> Candidates;
		for (int32 Angle = 0; Angle < 360; Angle += 45)
		{
			const FVector Candidate = Point + FVector(Distance, 0, 0).RotateAngleAxis(Angle, FVector::UpVector);
			if (OutsideCells(Candidate, Cells, HalfSize, Radius))
			{
				Candidates.Add(Candidate);
			}
		}
		// Округление убирает погрешность поворота. При равенстве сохраняем порядок углов от +X.
		Candidates.StableSort([From](const FVector& A, const FVector& B)
		{
			return FMath::RoundToInt64(FVector::DistSquared2D(From, A))
				< FMath::RoundToInt64(FVector::DistSquared2D(From, B));
		});
		for (const FVector& Candidate : Candidates)
		{
			if (Available(Candidate))
			{
				Result = Candidate;
				return true;
			}
		}
		return false;
	}
}
