#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "YardCombatRules.h"
#include "YardSnowball.generated.h"

UCLASS()
class AYardSnowball : public AActor
{
	GENERATED_BODY()

public:
	AYardSnowball();
	void Launch(const FYardAttack& Attack, float Speed);
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	FYardAttack Shot;

	float SpeedCmPerSecond = 0.f;
	float RemainingCm = 0.f;
};
