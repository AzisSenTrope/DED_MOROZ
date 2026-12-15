#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "YardBuildReserve.h"
#include "YardRun.h"
#include "YardEconomy.h"
#include "YardHero.h"
#include "YardWardrobe.h"
#include "YardMode.generated.h"

class AYardStructure;
class AYardCharacter;
class USoundBase;
class UYardBuildComponent;

struct FYardSettlement
{
	EYardReward Reward;
	FVector Center;
	FText Name;
	int32 Kills = 0;
	static constexpr int32 Population = 3;
};

UCLASS()
class AYardMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AYardMode();
	virtual void StartPlay() override;
	void LogStart();
	void ExpandCourtyard();
	void ShowGrid(bool Visible);
	void OpenSettlements();
	void TrackSettlement();
	static constexpr int32 SettlementCount = 3;
	FYardSettlement Settlements[SettlementCount];
	int32 NearbySettlement = INDEX_NONE;
	TArray<TWeakObjectPtr<AYardCharacter>> Citizens;
	TArray<FBox2D> CityBlocks;
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(EditDefaultsOnly, Category="Yard")
	FYardProgression Progression;
	UPROPERTY(EditDefaultsOnly, Category="Yard")
	FYardHeroSettings HeroSettings;
	UPROPERTY(EditDefaultsOnly, Category="Yard")
	FYardBuildSettings Construction;

	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS", meta=(ClampMin="0", Units="cm/s"))
	float ScrollSpeed = 900;
	/** Ширина зоны прокрутки у края игрового окна в пикселях. */
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS", meta=(ClampMin="0"))
	float EdgePixels = 32;
	/** Полоса плавного отключения сглаживания мини-карты в экранных пикселях в секунду. */
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS", meta=(ClampMin="0", ClampMax="600"))
	FVector2D MapSpeedRange = FVector2D(150,290);
	/** Максимальное запаздывание вида относительно равномерного ввода. */
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS", meta=(ClampMin="0", ClampMax="0.033", Units="s"))
	double MapLagSeconds = .016;
	/** Минимальное смещение курсора в пикселях для выделения рамкой. */
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS", meta=(ClampMin="1"))
	float DragThreshold = 8;
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS", meta=(ClampMin="0", Units="s"))
	double DoubleClickSeconds = .35;
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS", meta=(ClampMin="0"))
	double DoubleClickPixels = 8.;
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS", meta=(ClampMin="0.01", Units="s"))
	double FollowInterval = 0.1;
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS", meta=(ClampMin="1", Units="cm"))
	double FollowDistance = 25.;
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS", meta=(ClampMin="0.05", Units="s"))
	float MarkerSeconds = 0.85f;
	/** Минимальные координаты центра камеры на плоскости двора, см. */
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS")
	FVector2D CameraMin = FVector2D(-1100, -1500);
	/** Максимальные координаты центра камеры на плоскости двора, см. */
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS")
	FVector2D CameraMax = FVector2D(1100, 1500);
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS")
	FVector2D ArenaCameraMin = FVector2D(-500, 3100);
	UPROPERTY(EditDefaultsOnly, Category="Yard|RTS")
	FVector2D ArenaCameraMax = FVector2D(500, 4900);

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<AYardCharacter> CharacterType;
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<AYardStructure> StructureType;
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<USoundBase> Song;
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<USoundBase> Collapse;
	UPROPERTY(EditDefaultsOnly, Category="HUD")
	FVector2D ScreenMargin = FVector2D(32,26);
	UPROPERTY(EditDefaultsOnly, Category="HUD")
	FVector2D PanelPadding = FVector2D(20,12);
	UPROPERTY(EditDefaultsOnly, Category="HUD")
	FVector2D ButtonSpacing = FVector2D(4,6);
	UPROPERTY(EditDefaultsOnly, Category="HUD", meta=(ClampMin="10"))
	int32 BodyFontSize = 16;
	UPROPERTY(EditDefaultsOnly, Category="HUD")
	FLinearColor PanelColor = FLinearColor(.009f,.028f,.052f,.95f);
	UPROPERTY()
	TObjectPtr<AYardCharacter> Santa;
	UPROPERTY()
	TObjectPtr<AYardCharacter> Survivor;
	UPROPERTY()
	TObjectPtr<AYardStructure> Barrier;
	UPROPERTY()
	TObjectPtr<AYardStructure> Speaker;
	UPROPERTY()
	TObjectPtr<UAudioComponent> Music;

	bool bFoundation = false;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy")
	FYardFunds StartingFunds{40,12,0};
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy")
	FYardFunds HeadquartersCost{8,0,0};
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy")
	FYardFunds FacilityCost{6,0,0};
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy")
	FYardFunds ExitCost{8,6,2};
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="0.05", Units="s"))
	float FacilitySeconds = 4;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="0.05", Units="s"))
	float ExitSeconds = 6;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy")
	FYardFunds WorkerCost{2,2,0};
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy")
	FYardFunds SoldierCost{2,4,0};
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="0.05", Units="s"))
	float WorkerSeconds = 3;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="0.05", Units="s"))
	float SoldierSeconds = 5;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="1", ClampMax="8"))
	int32 PopulationLimit = 8;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy")
	FYardFunds ResearchCost{2,4,1};
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="0.05", Units="s"))
	float ResearchSeconds = 6;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="1"))
	int32 ExtraHealth = 4;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy")
	float FrostMultiplier = 1.25f;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="1"))
	int32 TreeWood = 20;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="0"))
	int32 TreeSearchCells = 8;
	AYardStructure* NextTree(const AYardStructure& Empty, TFunctionRef<bool(AYardStructure&)> Reachable) const;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="1"))
	int32 LoadSize = 4;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="0.05", Units="s"))
	float ChopSeconds = 2;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="0.05", Units="s"))
	float ScrapSeconds = 12;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="0.05", Units="s"))
	float IncomeSeconds = 5;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy")
	int32 GoldPerPeriod = 2;
	TSet<EYardJob> Research;
	TArray<TWeakObjectPtr<AYardStructure>> Sources;
	AYardStructure* Headquarters() const;
	void TickEconomy(double Now);
	void Populate();
	int32 Population() const;
	bool bCheckExits = false;
	bool CanRally(FVector Point) const;
	bool TryHire(AYardStructure& Source, bool bWorker);
	TArray<TWeakObjectPtr<AYardStructure>> Facilities;
	FYardFunds Stock;
	FYardFunds Cost(EYardKind Kind) const;
	FYardFunds Reserved() const;
	TMap<FVector, UYardBuildComponent*> Sites;
	TMap<EYardKind, UYardBuildComponent*> UniqueSites;
	bool CanBuild(const AYardCharacter* Unit) const;
	bool bFinished = false;
	EYardResult Result = EYardResult::Playing;
	TWeakObjectPtr<AYardStructure> Totem;
	TWeakObjectPtr<AYardStructure> Activated;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations")
	FVector TotemPoint{400,-1200,0};
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin=".1",Units="s"))
	float ActivationSeconds = 10;
	double ActivationEnd = 0;
	void ActivateExit();
	void FinishRun(EYardResult Outcome);
	void OnStep(UWorld* World, ELevelTick Type, float Delta);
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	bool bTotemLost = false;
	bool bArena = false;
	FYardRun Run;
	FYardHero Hero;
	int32 BaseHealth = 0;
	TWeakObjectPtr<AYardStructure> Shop;
	bool CanShop() const;
	void Buy(EYardItem Item);
	FYardWardrobe Wardrobe;
	void MoveItem(int32 From,int32 To,int32 Id,int32 Version);
	void SortBag();
	void Heal(int32 Index=INDEX_NONE);
	bool CanUseHero() const;
	bool Collect(AYardStructure* Item, bool bDeferred=false);
	void CheckPickup();
	TWeakObjectPtr<AYardStructure> Pickup;
	TWeakObjectPtr<AYardCharacter> Guard;
	TArray<TWeakObjectPtr<AYardCharacter>> Wave;
	int32 WaveNumber = 0;
	bool bDropOnReturn = false;
	void Drop(EYardItem Item, FVector Point);
	void Reward(EYardReward Event, FVector Point);
	void StartCity();
	AYardCharacter* SpawnEnemy(FVector Point, bool bRanged);
	void StartWave(int32 Number);
	void EndAttempt(bool bClear);
	void Hunt(double Now);
	double NextHunt = 0;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Arena")
	int32 EnemyHealth = 24;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Arena")
	int32 EnemyDamage = 3;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Arena", meta=(ClampMin="1", Units="cm/s"))
	float EnemySpeed = 280;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Arena", meta=(ClampMin="1", Units="cm"))
	float ArcherRange = 680;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Arena", meta=(ClampMin="1", Units="cm"))
	float MeleeRange = 160;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Economy", meta=(ClampMin="0", ClampMax="0.99"))
	float FrostLimit = .8f;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Arena")
	float GuardRange = 560.f;
	FText Notice;
	FSimpleMulticastDelegate OnChanged;

	bool HasSiege() const { return Run.bSiege; }
	bool IsAtEntrance(const FVector& Point) const { return FVector::Dist2D(Point, Entrance) < EntranceRadius; }
	bool IsProtected(FVector Point) const;
	void NavigationChanged();
	bool NavigationPending() const;
	bool AwaitingRepath() const { return bUpdateRoutes; }
	void Changed() { OnChanged.Broadcast(); }
	void Refuse(FText Reason);
	void Broken(AYardStructure* Target);
	void Eliminated(AYardCharacter* Target, const AActor* SourceActor);
	void EnterArena();
	void ChooseSiege();
	bool IsTestPIE() const;
	TArray<TWeakObjectPtr<AYardCharacter>> Fighters;
	bool CanAddFighter() const;
	AYardCharacter* AddFighter();
	bool IsWaitingForPlace() const { return ReturnHealth > 0; }
	bool CanRevive() const;
	void Revive();

	// Точки задаются на уровне пола. Высота появления персонажа добавляется при переносе.
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations")
	FVector Entrance = FVector(600, 1000, 0);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations", meta=(ClampMin="10", Units="cm"))
	double EntranceRadius = 100;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations")
	FVector Spawn = FVector(-400, -400, 0);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations")
	FVector SpareSpawn = FVector(-400, -800, 0);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations")
	FVector Exit = FVector(600, 600, 0);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations")
	FVector SpareExit = FVector(600, 200, 0);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations")
	FVector Finish = FVector(0, 4600, 0);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations", meta=(ClampMin="10", Units="cm"))
	double FinishRadius = 85;
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations")
	FVector ArenaStart = FVector(0, 3400, 0);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations")
	FVector BarrierLocation = FVector(0, 4000, 0);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations")
	FVector SurvivorSpawn = FVector(0, -600, 0);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations")
	FVector SpeakerLocation = FVector(-200, -1000, 0);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Navigation")
	FVector YardNavMin = FVector(-1100, -1500, -120);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Navigation")
	FVector YardNavMax = FVector(1100, 1500, 300);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Navigation")
	FVector ArenaNavMin = FVector(-500, 3100, -120);
	UPROPERTY(EditDefaultsOnly, Category="Yard|Navigation")
	FVector ArenaNavMax = FVector(500, 4900, 300);

private:
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> GroundMaterial;
	void PaintGround(AActor& District);
	void DressWinter(AActor& District);
	void ForgetSanta();
	void Respawn(bool bEarly);
	void ResetBarrier();
	void StartReturn(bool bRespawn);
	void TryReturn();
	bool Available(FVector Point, const AYardCharacter& Unit, bool bPad = false) const;
	bool FindNearby(FVector Center, const AYardCharacter& Unit, bool bCheckRoute, FVector& OutPosition) const;
	int32 ReturnHealth = 0;
	bool bReturningFromDeath = false;
	FTimerHandle ReturnTimer;

	UPROPERTY(EditDefaultsOnly, Category="Yard|Locations", meta=(ClampMin="0.05", Units="s"))
	float RetrySeconds = .25f;
	double NavWaitUntil = 0;
	bool bUpdateRoutes = false;
	double RewardUntil = 0;
	double NoticeUntil = 0;
};

