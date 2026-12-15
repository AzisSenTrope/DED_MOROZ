#pragma once

#include "CoreMinimal.h"

// Каждая ровная площадка и оба въезда задаются в сантиметрах.
struct FYardTerrace
{
	FVector Center;
	double Half, Run, Lane;

	double Height(double X) const
	{
		return Center.Z * FMath::Clamp(1.-(FMath::Abs(X-Center.X)-Half)/Run,0.,1.);
	}

	bool Contains(FVector2D Point) const
	{
		const auto D = (Point-FVector2D(Center)).GetAbs();
		return (D.X<=Half && D.Y<=Half) || (D.X<=Half+Run && D.Y<=Lane);
	}

	bool Ramp(FVector2D Point) const
	{
		const auto D = (Point-FVector2D(Center)).GetAbs();
		return D.X>Half && D.X<Half+Run && D.Y<=Lane;
	}
};

struct FYardTerrain
{
	TArray<FYardTerrace> Terraces;

	// Оси схемы совпадают с видом сверху. Координаты в клетках.
	TArray<TArray<FVector2D>> Trails;
	TArray<FIntPoint> Glades, Houses, Timber, Metal;
	TMap<FIntPoint, bool> Barriers; // true — лес, false — камень
	void Create(double Cell);

	double Height(FVector Point) const
	{
		for (const auto& Area : Terraces)
			if (Area.Contains(FVector2D(Point))) return Area.Height(Point.X);
		return 0;
	}

	FVector Ground(FVector Point) const
	{
		Point.Z = Height(Point);
		return Point;
	}

	bool IsRamp(FVector Point) const
	{
		for (const auto& Area : Terraces)
			if (Area.Ramp(FVector2D(Point))) return true;
		return false;
	}

	// Опорная плоскость круга на прямом склоне и стыках с ровной землёй.
	FTransform DiskPlane(FVector Center, double Radius) const
	{
		for (const auto& Area : Terraces)
		{
			const double DX = Center.X-Area.Center.X;
			if (FMath::Abs(Center.Y-Area.Center.Y)>Area.Lane ||
				FMath::Abs(DX)<Area.Half-Radius || FMath::Abs(DX)>Area.Half+Area.Run+Radius) continue;
			const double Left = Area.Height(Center.X-Radius);
			const double Right = Area.Height(Center.X+Radius);
			const double Slope = (Right-Left)/(2*Radius);
			double Base = (Left+Right)*.5;
			// У верхнего края середина хорды может уходить под поверхность.
			for (double Offset : {Area.Half,Area.Half+Area.Run})
			{
				const double X = Area.Center.X+FMath::Sign(DX)*Offset;
				if (FMath::Abs(X-Center.X)<Radius)
					Base = FMath::Max(Base,Area.Height(X)-Slope*(X-Center.X));
			}
			Center.Z = Base+6;
			return FTransform(FVector(1,0,Slope).Rotation(),Center);
		}
		return FTransform(Center);
	}

	// Пересекаем луч с плоскостями ярусов и наклонных дорог, игнорируя объекты на земле.
	FVector UnderRay(FVector Eye,FVector Ray) const
	{
		const FVector Base = Eye-Ray*(Eye.Z/Ray.Z);
		FVector Result = Base;
		double Best = Height(Base)==0 ? -Eye.Z/Ray.Z : DBL_MAX;
		for (const auto& Area : Terraces)
		{
			for (int Side : {0,-1,1})
			{
				const double Slope = -Side*Area.Center.Z/Area.Run;
				const double Denominator = Ray.Z-Slope*Ray.X;
				if (FMath::IsNearlyZero(Denominator)) continue;
				const double Time = (Area.Center.Z-Eye.Z+Slope*(Eye.X-Area.Center.X-Side*Area.Half))/Denominator;
				if (Time<0 || Time>=Best) continue;
				const FVector Point = Eye+Ray*Time;
				if (Area.Contains(FVector2D(Point)) && FMath::IsNearlyEqual(Point.Z,Area.Height(Point.X),.01))
				{
					Result = Point;
					Best = Time;
				}
			}
		}
		return Ground(Result);
	}
};
