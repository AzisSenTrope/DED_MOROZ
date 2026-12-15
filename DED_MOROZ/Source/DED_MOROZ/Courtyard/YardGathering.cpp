#include "YardMode.h"
#include "YardStructure.h"
#include "YardCharacter.h"
#include "Components/CapsuleComponent.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "YardGathering"

void AYardMode::Populate()
{
	auto Place = [&](EYardKind Kind, int32 X, int32 Y)
	{
		auto* Part = GetWorld()->SpawnActor<AYardStructure>(StructureType,Construction.Terrain.Ground(FVector(X,Y,0)),FRotator::ZeroRotator);
		Part->Setup(Kind,true);
		Sources.Add(Part);
	};
	for (auto P : Construction.Terrain.Timber) Place(EYardKind::Tree,P.X*Construction.CellSize,P.Y*Construction.CellSize);
	for (auto P : Construction.Terrain.Metal) Place(EYardKind::Scrap,P.X*Construction.CellSize,P.Y*Construction.CellSize);
}

AYardStructure* AYardMode::Headquarters() const
{
	for (auto& Item : Facilities)
		if (Item.IsValid() && Item->Kind == EYardKind::Headquarters) return Item.Get();
	return nullptr;
}

AYardStructure* AYardMode::NextTree(const AYardStructure& Empty, TFunctionRef<bool(AYardStructure&)> Reachable) const
{
	const FVector Center = Empty.GetActorLocation();
	const double Radius = TreeSearchCells*Construction.CellSize;
	TArray<AYardStructure*,TInlineAllocator<8>> Trees;
	for (const auto& Item : Sources)
	{
		auto* Tree = Item.Get();
		if (Tree && Tree->Kind==EYardKind::Tree && Tree->Resource.Left>0 &&
			FVector::DistSquared2D(Center,Tree->GetActorLocation())<=Radius*Radius)
			Trees.Add(Tree);
	}
	Trees.Sort([Center](const AYardStructure& A,const AYardStructure& B)
	{
		const FVector L = A.GetActorLocation(), R = B.GetActorLocation();
		const double DL = FVector::DistSquared2D(Center,L), DR = FVector::DistSquared2D(Center,R);
		if (DL!=DR) return DL<DR;
		return L.X==R.X ? L.Y<R.Y : L.X<R.X;
	});
	for (auto* Tree : Trees)
		if (Reachable(*Tree)) return Tree;
	return nullptr;
}

void AYardMode::TickEconomy(double Now)
{
	for (auto& Item : Sources)
	{
		if (!Item.IsValid() || !Item->Resource.Respawn || Item->Resource.Respawn > Now) continue;
		Item->Resource.Restore(Now);
		Item->UpdateLabel();
	}
	for (auto& Item : Facilities)
	{
		if (!Item.IsValid() || Item->Kind != EYardKind::Generator) continue;
		if (int32 Payments = YardIncome(Item->IncomeFrom,Now,IncomeSeconds))
		{
			Stock.Gold += Payments * GoldPerPeriod;
			Changed();
		}
	}
	if (!Fighters.IsEmpty() && !NavigationPending())
	{
		for (auto& Item : Fighters)
			if (Item.IsValid() && Item->bWorker && (Item->Source.IsValid() || Item->Delivery.IsValid() || Item->Delivery.IsStale()))
				Item->WorkRoute();
	}
}

void AYardStructure::Reinforce()
{
	auto* Mode = GetWorld()->GetAuthGameMode<AYardMode>();
	if (bComplete && (Kind == EYardKind::Wall || Kind == EYardKind::Gate) && MaxHealth == Mode->Construction.MaxHealth &&
		Mode->Research.Contains(EYardJob::Reinforce))
	{
		MaxHealth += Mode->ExtraHealth;
		Health += Mode->ExtraHealth;
		UpdateLabel();
	}
}

float AYardStructure::FrostFactor() const
{
	auto* Mode = GetWorld()->GetAuthGameMode<AYardMode>();
	return Mode->Research.Contains(EYardJob::Frost) ?
		1.f-FMath::Min(Mode->FrostLimit,(1.f-FrostSpeedFactor)*Mode->FrostMultiplier) : FrostSpeedFactor;
}

namespace
{
	bool InContact(const AYardCharacter& Unit, const AYardStructure& Target, float Range=AYardCharacter::GatherRadius)
	{
		const auto From = Unit.GetActorLocation();
		auto To = Target.GetActorLocation();
		if (FVector::Dist2D(From,To)>Range) return false;
		To.Z += 98;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(YardGather),false,&Unit);
		Query.AddIgnoredActor(&Target);
		return !Unit.GetWorld()->LineTraceTestByChannel(From,To,ECC_Camera,Query);
	}

	// В пределах одной клетки от зоны сбора можно ждать за соседом на той же точке.
	// Забрать порцию после восстановления можно только при прямом контакте.
	bool NearQueue(const AYardCharacter& Unit, const AYardStructure& Target, const AYardMode& Mode)
	{
		const float Diameter = 2*Unit.GetCapsuleComponent()->GetScaledCapsuleRadius();
		const FVector Here = Unit.GetActorLocation();
		if (FVector::Dist2D(Here,Target.GetActorLocation())>AYardCharacter::GatherRadius+Mode.Construction.CellSize) return false;
		if (InContact(Unit,Target,AYardCharacter::GatherRadius+Diameter) && !Unit.IsRouting()) return true;
		for (const auto& Item : Mode.Fighters)
		{
			const auto* Other = Item.Get();
			if (!Other || !Other->bWaitingMetal || Other->Source.Get()!=&Target ||
				FVector::Dist2D(Here,Other->GetActorLocation())>1.5*Diameter) continue;
			FCollisionQueryParams Query(SCENE_QUERY_STAT(YardQueue),false,&Unit);
			Query.AddIgnoredActor(Other);
			if (!Unit.GetWorld()->LineTraceTestByChannel(Here,Other->GetActorLocation(),ECC_Camera,Query)) return true;
		}
		return false;
	}
}

bool AYardCharacter::Gather(AYardStructure* Target)
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardGatherOrder);
	auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	if (!bWorker || !Mode.CanBuild(this) || !IsValid(Target) || !Target->bComplete || Target->Health<=0) return false;
	auto* HQ = Mode.Headquarters();
	if (!HQ)
	{
		Mode.Refuse(LOCTEXT("HQ","Требуется готовый штаб"));
		return false;
	}
	if (!Target->IsSource() && (Target!=HQ || !HasLoad())) return false;

	// Проверяем обе цели до замены, в том числе когда в руках ещё старый груз.
	FVector Goal;
	bool Near = false;
	auto Reachable = [&](AYardStructure& Item)
	{
		Near = InContact(*this,Item);
		return Near || GatherApproach(Item,Goal);
	};
	if (Target->Kind==EYardKind::Tree && !Target->Resource.Left)
	{
		Target = Mode.NextTree(*Target,Reachable);
		if (!Target)
		{
			Mode.Refuse(LOCTEXT("Empty","Дерево истощено · поблизости нет доступных деревьев"));
			return false;
		}
	}
	else if (!Reachable(*Target))
	{
		Mode.Refuse(LOCTEXT("Blocked","Нет пути"));
		return false;
	}
	if (HasLoad() && Target!=HQ && !Reachable(*HQ))
	{
		Mode.Refuse(LOCTEXT("Blocked","Нет пути"));
		return false;
	}
	StopOrder();
	if (Target->IsSource()) Source = Target;
	if (HasLoad()) Delivery = HQ;
	if (!Near) WorkSpot = Goal;
	if (!Near && !RouteTo(Goal))
	{
		StopOrder();
		Mode.Refuse(LOCTEXT("Blocked","Нет пути"));
		return false;
	}
	Mode.Changed();
	return true;
}

void AYardCharacter::WorkRoute()
{
	auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	auto* Target = HasLoad() ? Delivery.Get() : Source.Get();
	if (!Target || Target->Health <= 0 || !Mode.Headquarters())
	{
		StopOrder();
		Mode.Refuse(HasLoad() ? LOCTEXT("LostHQ","Штаб потерян · груз сохранён") : LOCTEXT("NeedHQ","Штаб потерян"));
		return;
	}
	if (Target->Kind==EYardKind::Tree && !Target->Resource.Left)
	{
		// Включает проигрыш гонки у последней порции и начало очередной ходки после сдачи.
		if (!Gather(Target)) StopOrder();
		return;
	}
	if (bWaitingMetal)
	{
		if (!Target->Resource.Left) return;
		// После пополнения первым выходит тот, кто уже у металла и ближе к штабу.
		// Остальные не начинают движение в тот же кадр и не загораживают ему путь.
		const FVector Home = Mode.Headquarters()->GetActorLocation();
		const double Distance = InContact(*this,*Target) ?
			FVector::DistSquared2D(Home,GetActorLocation()) : TNumericLimits<double>::Max();
		for (const auto& Item : Mode.Fighters)
		{
			const auto* Other = Item.Get();
			if (Other && Other!=this && Other->bWaitingMetal && Other->Source==Source &&
				FVector::DistSquared2D(Home,Other->GetActorLocation())<Distance && InContact(*Other,*Target))
				return;
		}
		bWaitingMetal = false;
	}
	const bool Waiting = Target->Kind==EYardKind::Scrap && !Target->Resource.Left;
	const bool InPassage = Waiting && BlocksDelivery(GetActorLocation(),*Target);
	if (InPassage && WorkSpot && IsRouting() && FVector::Dist2D(GetActorLocation(),*WorkSpot)>8 &&
		FVector::Dist2D(GetActorLocation(),Target->GetActorLocation())>GatherRadius-2*GetCapsuleComponent()->GetScaledCapsuleRadius()) return;
	if (!InContact(*this,*Target) && !(Waiting && !InPassage && NearQueue(*this,*Target,Mode)))
	{
		if (IsRouting())
		{
			// RVO может продолжать двигать носильщика вдоль очереди,
			// так и не завершив запрос пути. Отслеживаем сближение с целью.
			const double Time = GetWorld()->GetTimeSeconds();
			if (!Wood || !WorkSpot || Time<DeliveryCheck ||
				FVector::Dist2D(GetActorLocation(),Target->GetActorLocation())>GatherRadius+2*Mode.Construction.CellSize) return;
			const double Left = FVector::Dist2D(*WorkSpot,GetActorLocation());
			const bool Closer = !DeliveryCheck || Left<DeliveryDistance-20;
			DeliveryDistance = Left;
			DeliveryCheck = Time+1.;
			if (Closer) return;
		}
		DeliveryCheck = 0;
		FVector Point;
		if (!GatherApproach(*Target,Point) || !RouteTo(Point))
		{
			StopOrder();
			bNoPath = true;
			Mode.Refuse(LOCTEXT("Blocked","Нет пути"));
		}
		else WorkSpot = Point;
		return;
	}
	WorkSpot.Reset();
	if (IsRouting()) StopRoute();
	const double Now = GetWorld()->GetTimeSeconds();
	if (HasLoad())
	{
		Mode.Stock = Mode.Stock + FYardFunds{Wood,0,Metal};
		Wood = Metal = 0;
		Delivery.Reset();
		Mode.Changed();
		return;
	}
	if (Waiting)
	{
		bWaitingMetal = true;
		Mode.Changed();
		return;
	}
	if (Target->Kind == EYardKind::Tree)
	{
		if (!ChopAt)
		{
			ChopAt = Now + Mode.ChopSeconds;
			ShowWork(Mode.ChopSeconds);
			Mode.Changed();
			return;
		}
		if (Now < ChopAt) return;
		StopWork();
		ChopAt = 0;
		Wood = Target->Resource.Take(Mode.LoadSize,Now,0);
	}
	else Metal = Target->Resource.Take(1,Now,Mode.ScrapSeconds);
	Delivery = Mode.Headquarters();
	Target->UpdateLabel();
	Mode.Changed();
}

#undef LOCTEXT_NAMESPACE
