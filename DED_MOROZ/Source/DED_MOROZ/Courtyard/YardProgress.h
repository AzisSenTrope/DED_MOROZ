#pragma once

#include "CoreMinimal.h"

class AYardStructure;

struct FYardProgress
{
	AYardStructure* Part = nullptr;
	float Fraction = 0.f;
	int32 Seconds = 0;
	bool bRepair = false;

	void Sample(float Duration, float Remaining)
	{
		Fraction = FMath::Clamp(1.f - Remaining / Duration, 0.f, 1.f);
		Seconds = FMath::CeilToInt(Remaining);
	}
};
