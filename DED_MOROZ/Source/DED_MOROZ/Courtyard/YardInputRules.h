#pragma once

#include "CoreMinimal.h"
#include "YardTypes.h"

namespace YardInput
{
	inline bool IsDoubleClick(double PreviousTime, FVector2D PreviousPoint, double Now, FVector2D Point,
		double Seconds, double Pixels)
	{
		return Now >= PreviousTime && Now <= PreviousTime + Seconds &&
			(Point - PreviousPoint).SizeSquared() <= FMath::Square(Pixels);
	}

	inline bool IsBuilding(EYardKind Kind, int32 Health)
	{
		return Health > 0 && IsYardBuilding(Kind);
	}

	inline bool InViewport(FVector2D Center, FIntPoint Size)
	{
		return Center.X >= 0 && Center.Y >= 0 && Center.X < Size.X && Center.Y < Size.Y;
	}

	enum class EHit { Miss, Ground, Santa, Damaged, Full, InProgress, Unavailable };
	enum class EOrder { Ignore, CancelPlacement, Move, Attack, Repair, NeedBuilder, NoRepair, Building, Invalid };

	inline EOrder RightClick(bool bHud, bool bPlacement, bool bMobile, bool bSingleBuilder, EHit Hit)
	{
		if (bHud)
		{
			return EOrder::Ignore;
		}
		if (bPlacement)
		{
			return EOrder::CancelPlacement;
		}
		if (!bMobile)
		{
			return EOrder::Ignore;
		}
		switch (Hit)
		{
		case EHit::Ground: return EOrder::Move;
		case EHit::Santa: return EOrder::Attack;
		case EHit::Damaged: return bSingleBuilder ? EOrder::Repair : EOrder::NeedBuilder;
		case EHit::Full: return EOrder::NoRepair;
		case EHit::InProgress: return EOrder::Building;
		case EHit::Unavailable: return EOrder::Invalid;
		default: return EOrder::Ignore;
		}
	}

	inline bool TouchesDisk(FVector2D Center,double Radius,FVector2D A,FVector2D B)
	{
		const FVector2D AB = B-A;
		const double LengthSq = AB.SizeSquared();
		const double T = LengthSq > 0 ? FMath::Clamp(((Center-A)|AB)/LengthSq,0.,1.) : 0.;
		return (A+AB*T-Center).SizeSquared() <= Radius*Radius;
	}

	inline bool IsMarquee(FVector2D Start, FVector2D End, double Threshold)
	{
		return (Start - End).SizeSquared() >= FMath::Square(Threshold);
	}

	inline FVector2D Scroll(FVector2D Center, FVector2D Cursor, FVector2D View, double EdgePixels,
		double Distance, const FBox2D& Limits, bool bAllowed)
	{
		if (!bAllowed || Cursor.X < 0 || Cursor.Y < 0 || Cursor.X >= View.X || Cursor.Y >= View.Y)
		{
			return Center;
		}
		// В ракурсе двора вверх по экрану соответствует +X мира, вправо — +Y.
		const double Forward = Cursor.Y < EdgePixels ? 1 : Cursor.Y >= View.Y - EdgePixels ? -1 : 0;
		const double Right = Cursor.X < EdgePixels ? -1 : Cursor.X >= View.X - EdgePixels ? 1 : 0;
		const FVector2D Direction = FVector2D(Forward,Right).GetSafeNormal();
		return Limits.GetClosestPointTo(Center + Direction * Distance);
	}
}
