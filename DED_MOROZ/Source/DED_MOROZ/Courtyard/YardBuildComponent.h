#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "YardBuildReserve.h"
#include "YardProgress.h"
#include "YardEconomy.h"
#include "YardTypes.h"
#include "YardBuildComponent.generated.h"

class AYardStructure;

namespace YardBuild
{
	bool Occupied(UWorld& World, FVector Point, AActor* Ignore = nullptr, AActor* Replaced = nullptr);
	FText Name(EYardKind Kind);
}

UCLASS()
class UYardBuildComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void Preview(EYardKind Kind, FVector Start, FVector End, uint8 Rotation);
	void ClearPreview();
	const FText& Estimate() const { return PlacementText; }
	const FText& PreviewReason() const { return PreviewError; }
	int64 PreviewCost() const { return PreviewPrice; }
	bool Order(EYardKind Kind, FVector Start, FVector End, AYardStructure* Target = nullptr, uint8 Rotation = 0);
	void Cancel();
	void TargetLost(AYardStructure* Target);
	FText Status() const;
	FYardProgress Progress() const;
	int32 Reserved() const { return Reserve.Rest().Wood; }
	FYardFunds Held() const { return Reserve.Rest(); }
	float Duration(EYardKind Kind) const;

	UPROPERTY(EditDefaultsOnly, Category="Build", meta=(ClampMin="0.05"))
	float SectionSeconds = 6.f;

	UPROPERTY(EditDefaultsOnly, Category="Build", meta=(ClampMin="0.05"))
	float RepairSeconds = 1.5f;

private:
	EYardKind Action = EYardKind::None;
	TArray<FVector> Row;
	bool bClearWholeRow = false;
	int32 Index = 0;
	uint8 OrderRotation = 0;
	uint8 PreviewRotation = 0;
	TWeakObjectPtr<AYardStructure> Workpiece;
	FTimerHandle WorkTimer;
	FTimerHandle WorkVisualTimer;
	FTimerHandle ApproachTimer;
	FYardBooking Reserve;

	TArray<FVector> PreviewCells;
	EYardKind PreviewType = EYardKind::None;
	FText PreviewError;
	FText PlacementText;
	UPROPERTY()
	TObjectPtr<class UInstancedStaticMeshComponent> Ghost;
	UPROPERTY()
	TObjectPtr<class UInstancedStaticMeshComponent> Trim;
	UPROPERTY()
	TObjectPtr<class UInstancedStaticMeshComponent> Outline;
	UPROPERTY()
	TObjectPtr<class UInstancedStaticMeshComponent> Arrows;
	void DrawPlan();
	int64 PreviewPrice = 0;
	double CheckAgainAt = 0;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Markers;

	FText Validate(EYardKind Kind, const TArray<FVector>& Cells, AYardStructure* Target, FVector& WorkPosition) const;
	TConstArrayView<FVector> Clearance() const;
	bool FindWorkPosition(FVector Point, AYardStructure* Target, TConstArrayView<FVector> Area, FVector& Result) const;
	void Approach(FVector WorkPosition);
	void CheckArrival();
	void NextSection();
	void RefreshWorkVisual();
	void StopWorkVisual(bool bSuccess);
	void Finish();
	void Abort(FText Reason);
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
};
