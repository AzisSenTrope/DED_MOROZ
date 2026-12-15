#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"

class AYardController;
class AYardMode;
class AYardStructure;
class FSlateWindowElementList;
struct FGeometry;

struct FYardMapProjection
{
	FYardMapProjection(FBox2D Zone, FVector2D Center, double Span, bool bRound);
	FVector2D Project(FVector2D Ground) const;
	TOptional<FVector2D> GroundAt(FVector2D Local) const;

	FBox2D Field;
	FVector2D GroundCenter;
	double Scale = 1;
};

enum class EYardMapInput { Press, Move, Release };

struct FYardMap
{
	void Invalidate() { bRefresh = true; }
	void Paint(const FGeometry& Geometry, FSlateWindowElementList& Draw, int32 Layer, AYardController& PC, AYardMode& Mode) const;
	bool Aim(FVector2D Local, FVector2D Size, AYardController& PC, AYardMode& Mode, EYardMapInput Input) const;
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
	mutable int32 Samples = 0;
	mutable FVector2D LastLocal, LastGround;
	mutable TArray<FVector2D> Painted;
	bool MatchesView(FVector2D Size, AYardController& PC, AYardMode& Mode) const;
#endif

private:
	mutable TStrongObjectPtr<UTexture2D> Backgrounds[3];
	mutable TArray<TWeakObjectPtr<AYardStructure>> Structures;
	mutable bool bRefresh = true;
};
