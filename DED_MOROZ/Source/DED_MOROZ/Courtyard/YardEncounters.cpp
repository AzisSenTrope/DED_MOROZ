#include "YardMode.h"
#include "YardCharacter.h"
#include "YardCombatComponent.h"
#include "YardStructure.h"
#include "YardBuildVisual.h"
#include "Engine/World.h"
#include "Components/WidgetComponent.h"

#define LOCTEXT_NAMESPACE "YardEncounters"

void AYardMode::Drop(EYardItem Item, FVector Point)
{
	// Несколько наград у одной площадки остаются раздельными целями клика.
	Point.Z = Construction.Terrain.Height(Point);
	for (int32 I=0; I<12; ++I)
	{
		const auto Candidate = Construction.Terrain.Ground(Point + FVector(0,104,0).RotateAngleAxis(I*30,FVector::UpVector));
		if (Available(Candidate,*Santa) && !GetWorld()->OverlapBlockingTestByChannel(Candidate + FVector(0,0,34),
			FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(32)))
		{
			Point = Candidate;
			break;
		}
	}
	auto* Part = GetWorld()->SpawnActor<AYardStructure>(StructureType,Point,FRotator::ZeroRotator);
	Part->Loot = Item;
	Part->Setup(EYardKind::Loot,true);
}

void AYardMode::Reward(EYardReward Event, FVector Point)
{
	if (!Hero.Claim(Event)) return;
	const bool Patrol = Event == EYardReward::Guard;
	Drop(Patrol ? EYardItem::Coat : EYardItem::Heal,Point);
	Refuse(Patrol ? FText::Format(LOCTEXT("Guard","Страж   +{0} зол. · куртка"),Hero.Settings.GuardGold) :
		FText::Format(LOCTEXT("Quest","Задание   +{0} зол. · +{1} опыта · лечение"),Hero.Settings.QuestGold,Hero.Settings.QuestXP));
	UE_LOG(LogTemp, Display, TEXT("YardReward city=%d gold=%d xp=%d"),int32(Event),Hero.Gold,Hero.Experience);
}

void AYardMode::StartCity()
{
	BaseHealth = Santa->MaxHealth;
	Shop = GetWorld()->SpawnActor<AYardStructure>(StructureType,FVector(-800,800,0),FRotator::ZeroRotator);
	Shop->Setup(EYardKind::Store,true);
	auto* Festival = GetWorld()->SpawnActor<AYardStructure>(StructureType,FVector(200,1200,0),FRotator::ZeroRotator);
	Festival->Setup(EYardKind::Festival,true);
	Guard = SpawnEnemy({0,1000,0},false);
}

AYardCharacter* AYardMode::SpawnEnemy(FVector Point, bool bRanged)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	auto* Enemy = GetWorld()->SpawnActor<AYardCharacter>(CharacterType,Point+FVector(0,0,100),FRotator::ZeroRotator,Params);
	Enemy->MaxHealth = EnemyHealth;
	Enemy->bHostile = true;
	Enemy->bWave = bArena;
	Enemy->bMelee = !bRanged;
	Enemy->Combat->Throw.Range = bRanged ? ArcherRange : MeleeRange;
	Enemy->Combat->Throw.CharacterDamage = EnemyDamage;
	Enemy->Speed = EnemySpeed;
	Enemy->Prepare(false);
	YardVisual::Label(*Enemy,Enemy->GetRootComponent(),FVector(0,0,136),
		bRanged ? LOCTEXT("Archer","Стрелок") : LOCTEXT("GuardName","Страж"),FLinearColor(1,.6f,.2f));
	return Enemy;
}

void AYardMode::StartWave(int32 Number)
{
	WaveNumber = Number;
	// Появление на открытой половине, вне домов по обе стороны старого рубежа.
	const double Y = Santa->GetActorLocation().Y > 4000 ? 4320 : 3710;
	Wave.Add(SpawnEnemy({-310,Y,0},false));
	Wave.Add(SpawnEnemy({310,Y,0},Number == 2));
	NextHunt = 0;
	Changed();
}

void AYardMode::Hunt(double Now)
{
	NextHunt = Now + .25;
	if (!Santa->Health || NavigationPending()) return;
	auto Chase = [this](AYardCharacter* Enemy)
	{
		if (Enemy && Enemy->Health && !Enemy->Combat->IsAttacking()) Enemy->Combat->Attack(Santa);
	};
	if (bArena)
	{
		for (auto& Member : Wave) Chase(Member.Get());
	}
	else if (Guard.IsValid() && FVector::Dist2D(Santa->GetActorLocation(),Guard->GetActorLocation()) <= GuardRange)
	{
		Chase(Guard.Get());
	}
}

void AYardMode::EndAttempt(bool bClear)
{
	if (!bArena) return;
	for (auto& Member : Wave)
	{
		if (auto* Enemy = Member.Get())
		{
			Enemy->StopOrder();
			Enemy->Destroy();
		}
	}
	Wave.Reset();
	WaveNumber = 0;
	bArena = false;
	bDropOnReturn = Hero.Settle(bClear, GetWorld()->GetTimeSeconds(),Run.FinishAt);
	Run.FinishAt = 0;
	UE_LOG(LogTemp, Display, TEXT("YardReward arena=%d gold=%d xp=%d"),bDropOnReturn,Hero.Gold,Hero.Experience);
	if (Santa->Health > 0)
	{
		const bool Won = bDropOnReturn;
		StartReturn(false);
		Refuse(Won ? LOCTEXT("Won","Арена пройдена · награда во дворе") : LOCTEXT("Fail","Время вышло"));
	}
}

#undef LOCTEXT_NAMESPACE
