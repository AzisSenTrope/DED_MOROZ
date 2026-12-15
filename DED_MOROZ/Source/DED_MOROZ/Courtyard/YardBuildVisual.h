#pragma once

#include "CoreMinimal.h"
#include "YardTypes.h"

class UWidgetComponent;
class UStaticMeshComponent;
class SProgressBar;
class STextBlock;

namespace YardVisual
{
	inline constexpr auto Mint = TEXT("/Game/Courtyard/MI_Mint.MI_Mint");
	inline constexpr auto Wine = TEXT("/Game/Courtyard/MI_Wine.MI_Wine");
	UStaticMeshComponent* Block(AActor& Owner, USceneComponent* Parent, FVector Center, FVector Size, const TCHAR* Material);
	enum class EDetail { Body, Trim, Leaf, Band, Chevron };
	struct FPiece
	{
		FVector At;
		FVector Size;
		const TCHAR* Color;
		FRotator Angle = FRotator::ZeroRotator;
		EDetail Detail = EDetail::Body;
	};
	using FModel = TArray<FPiece,TInlineAllocator<12>>;
	FModel Building(EYardKind Kind, bool bDirection);
	inline int LocalTurns(EYardKind Kind) { return Kind==EYardKind::Gate ? 1 : 0; }

	struct FWorkGauge
	{
		TSharedPtr<SProgressBar> Bar;
		TSharedPtr<STextBlock> Countdown;
		int32 Seconds = INDEX_NONE;
		void Update(float Fraction, int32 NewSeconds);
	};
	UWidgetComponent* Label(AActor& Owner, USceneComponent* Parent, FVector At, const FText& Text,
		FLinearColor Color, FWorkGauge* Gauge = nullptr);
}
