#pragma once

#include "CoreMinimal.h"
#include "DED_MOROZCharacter.h"
#include "YardTypes.h"
#include "YardCharacter.generated.h"

struct FYardTerrain;
class UNavigationPath;
class AYardStructure;
class UYardBuildComponent;
class UYardCombatComponent;
class UAnimMontage;
class UAnimSequence;

UENUM(BlueprintType)
enum class EYardPose : uint8
{
	Locomotion, Windup, Contact, Working, Falling, Returning
};

UCLASS()
class AYardCharacter : public ADED_MOROZCharacter
{
	GENERATED_BODY()

public:
	AYardCharacter();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UYardBuildComponent> Build;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UYardCombatComponent> Combat;
	UPROPERTY(EditDefaultsOnly)
	int32 MaxHealth = 100;
	UPROPERTY(EditDefaultsOnly)
	float Speed = 420;
	int32 Health = 0;
	bool bSanta = false;
	bool bHostile = false;
	int32 Settlement = INDEX_NONE;
	FText CitizenName;
	bool bWave = false;
	bool bMelee = false;
	bool bWorker = false;
	bool bSoldier = false;
	bool bHolding = false;
	int32 Wood = 0;
	int32 Metal = 0;
	bool bNoPath = false;
	bool bWaitingMetal = false;
	bool HasLoad() const { return Wood || Metal; }
	TWeakObjectPtr<AYardStructure> Source;
	TWeakObjectPtr<AYardStructure> Delivery;
	static constexpr float GatherRadius = 222.f;
	static bool CanReachSource(FVector From, AYardStructure& Target);
	bool Gather(AYardStructure* Target);
	void WorkRoute();
	double ChopAt = 0;

	UPROPERTY(BlueprintReadOnly, Category="Presentation")
	EYardPose Pose = EYardPose::Locomotion;
	UPROPERTY(BlueprintReadOnly, Category="Presentation")
	float HitReaction = 0.f;
	UPROPERTY(EditDefaultsOnly, Category="Presentation", meta=(ClampMin="0.1", Units="s"))
	float WorkCycle = .84f;
	UPROPERTY(EditDefaultsOnly, Category="Presentation", meta=(ClampMin="0.1", Units="s"))
	float RecoilSeconds = .28f;

	static constexpr double DiskRadius = 57.;
	static constexpr double DiskOffset = -92.;
	void Prepare(bool bIsSanta);
	void AlignDisk(const FYardTerrain& Terrain);
	FTransform DiskPlane() const;
	void Hurt(int32 Damage, const AActor* SourceActor = nullptr);
	void StopOrder();
	void StopRoute();
	bool Approach(FVector Target, float Range, FVector& OutPosition, AActor* Ignore = nullptr) const;
	bool CanRoute(FVector Position) const;
	bool RouteTo(FVector Position);
	bool IsRouting() const;
	bool NavigationPending() const;
	void Repath();
	bool Move(FVector Position, EYardMove Kind = EYardMove::Point);
	void ShowWindup(float ContactDelay);
	void ShowContact();
	void CancelWindup();
	void ShowFall();
	void ShowReturn();
	void ShowWork(float Duration);
	void StopWork();
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<UAnimSequence> Swing;
	UPROPERTY()
	TObjectPtr<UAnimSequence> Labor;
	UPROPERTY()
	TObjectPtr<UAnimSequence> Fall;
	UPROPERTY()
	TObjectPtr<UAnimSequence> Land;
	UPROPERTY()
	TObjectPtr<UAnimMontage> ActionMontage;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> HandProp;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Disk;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> WorkProp;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> RoleTint;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> FlashTint;

	// Предпочтительное место у источника до входа в зону добычи.
	TOptional<FVector> WorkSpot;
	double DeliveryCheck = 0;
	double DeliveryDistance = 0;
	bool BlocksDelivery(FVector Point, const AYardStructure& Target) const;
	bool GatherApproach(AYardStructure& Target, FVector& Goal) const;
	UNavigationPath* FindRoute(FVector Position) const;
	void PrepareAnimations();
	void PlayAction(EYardPose NewPose, UAnimSequence* Clip, float Rate, float Start = 0.f, int32 Loops = 1);
	void ResumeLocomotion();
	void AnimateReaction(float DeltaSeconds);
	void HideFallen();
	FTimerHandle FallTimer;
	float ReturnPulse = 0.f;
	bool bFlashing = false;
	bool bEntering = false;
	bool bTravelling = false;
	FVector Destination;
};
