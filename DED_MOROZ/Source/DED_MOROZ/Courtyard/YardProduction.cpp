#include "YardStructure.h"
#include "YardMode.h"
#include "YardCharacter.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "ProfilingDebugging/CsvProfiler.h"

#define LOCTEXT_NAMESPACE "YardProduction"

int32 AYardMode::Population() const
{
	int32 Count = Fighters.Num();
	for (const auto& Unit : Facilities)
	{
		if (Unit.IsValid() && Unit->IsRecruiter()) Count += Unit->Queue.Jobs.Num();
	}
	return Count;
}

namespace YardExit
{
	const FVector Sides[] = {{-1,0,0},{0,-1,0},{1,0,0},{0,1,0}};

	struct FSearch
	{
		const AYardMode& Mode;
		FCollisionShape Shape;
		FVector Height;
		FCollisionQueryParams Geometry;

		explicit FSearch(const AYardMode& InMode) : Mode(InMode)
		{
			const auto* Body = Mode.Survivor->GetCapsuleComponent();
			Shape = Body->GetCollisionShape();
			Height = FVector(0,0,Shape.GetCapsuleHalfHeight()+2);
			for (TActorIterator<AYardCharacter> It(Mode.GetWorld()); It; ++It)
				Geometry.AddIgnoredActor(*It);
		}

		bool Clear(FVector Point) const
		{
			return Mode.Construction.Terrain.Height(Point)==Point.Z && !Mode.Construction.Terrain.IsRamp(Point) &&
				Mode.Construction.Contains(Point) && !Mode.IsProtected(Point) && !Mode.Sites.Contains(Point) &&
				!Mode.GetWorld()->OverlapBlockingTestByChannel(Point+Height,FQuat::Identity,ECC_Pawn,Shape,Geometry);
		}

		bool Connected(FVector A, FVector B) const
		{
			return !Mode.GetWorld()->SweepTestByChannel(A+Height,B+Height,FQuat::Identity,ECC_Pawn,Shape,Geometry);
		}

		bool HasRoom(FVector Point) const
		{
			if (!Clear(Point)) return false;
			for (FVector Side : Sides)
			{
				const FVector Next = Point + Side*Mode.Construction.CellSize;
				if (Clear(Next) && Connected(Point,Next)) return true;
			}
			return false;
		}

		TArray<FVector> Perimeter(const AYardStructure& Source) const
		{
			const FVector Center = Source.GetActorLocation();
			const int Front = (4 + FMath::RoundToInt(Source.GetActorRotation().Yaw/90.))%4;
			auto SideAt = [Front](int I){ return Sides[(Front+I)%4]; };
			TArray<FVector> Points;
			const double Step = Mode.Construction.CellSize;
			for (int I=0; I<4; ++I)
			{
				const FVector Point = Center+SideAt(I)*Step;
				if (HasRoom(Point)) Points.Add(Point);
			}
			for (int I=0; I<4; ++I)
			{
				const FVector A = Center+SideAt(I)*Step;
				const FVector B = Center+SideAt(I+1)*Step;
				const FVector Corner = A+B-Center;
				if (Points.Contains(A) && Points.Contains(B) && Clear(Corner) &&
					Connected(A,Corner) && Connected(B,Corner)) Points.Add(Corner);
			}
			return Points;
		}
	};
}

FText AYardStructure::ExitStatus() const
{
	if (bSealed) return LOCTEXT("Sealed","Заблокирован вход");
	return bBlocked ? LOCTEXT("Busy","Выход занят") : FText::GetEmpty();
}

void AYardStructure::RefreshExit()
{
	const auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	const bool Sealed = YardExit::FSearch(Mode).Perimeter(*this).IsEmpty();
	if (bSealed == Sealed) return;
	bSealed = Sealed;
	UpdateLabel();
	GetWorld()->GetAuthGameMode<AYardMode>()->Changed();
}

bool AYardMode::CanRally(FVector Point) const
{
	const auto* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
	FNavLocation OnFloor;
	if (!Nav || !Nav->ProjectPointToNavigation(Point,OnFloor,FVector(10,10,140)) ||
		FVector::Dist2D(Point,OnFloor.Location)>1.) return false;
	const FVector Cell = Construction.Cells(EYardKind::Headquarters,Point,Point)[0];
	if (!Construction.Contains(Cell) || Sites.Contains(Cell)) return false;
	YardExit::FSearch Search(*this);
	return !GetWorld()->OverlapBlockingTestByChannel(Point+Search.Height+FVector(0,0,Construction.Terrain.IsRamp(Point) ? 3 : 0),FQuat::Identity,ECC_Pawn,Search.Shape,Search.Geometry);
}

void AYardStructure::SetRally(TOptional<FVector> Point, AYardStructure* Target)
{
	if (!IsRecruiter() || !bComplete || Health<=0) return;
	for (auto& Mesh : Flag) Mesh->DestroyComponent();
	Flag.Reset();
	RallySource = Target;
	RallyKind = Target ? Target->Kind : EYardKind::None;
	if (Target) Point = Target->GetActorLocation();
	Rally = Point;
	if (!Point) return;
	auto Piece = [&](FVector Offset,FVector Size,const TCHAR* Color)
	{
		auto* Mesh = YardVisual::Block(*this,nullptr,*Point+Offset,Size,Color);
		Flag.Add(Mesh);
		return Mesh;
	};
	// Флажок смещён к краю источника, чтобы не перекрывать его запас.
	const double Side = Target ? 78. : 0.;
	const auto Gold = TEXT("/Game/Courtyard/MI_Gold.MI_Gold");
	const auto Ink = TEXT("/Game/Courtyard/MI_Roof.MI_Roof");
	const auto Color = !Target ? Gold : RallyKind==EYardKind::Tree ? YardVisual::Mint : TEXT("/Game/Courtyard/MI_Ice.MI_Ice");
	Piece({0,Side,94},{10,10,188},Ink);
	Piece({0,Side+43,155},{62,90,52},Ink);
	Piece({0,Side+43,155},{66,80,56},Color);
	if (Target)
	{
		Piece({0,Side+43,155},{24,24,64},Ink)->SetRelativeRotation(FRotator(0,RallyKind==EYardKind::Tree ? 45 : 0,0));
	}
	Piece({0,Side,194},{18,18,18},Gold);
}

bool AYardMode::TryHire(AYardStructure& Source, bool bWorker)
{
	if (NavigationPending()) return false;
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardChooseExit);
	YardExit::FSearch Search(*this);
	TArray<FVector> Points = Search.Perimeter(Source);
	const bool Sealed = Points.IsEmpty();
	if (Source.bSealed != Sealed)
	{
		Source.bSealed = Sealed;
		Source.UpdateLabel();
		Changed();
	}
	Points.RemoveAll([&](FVector Point)
	{
		return GetWorld()->OverlapBlockingTestByChannel(Point+Search.Height+FVector(0,0,Construction.Terrain.IsRamp(Point) ? 3 : 0),FQuat::Identity,ECC_Pawn,Search.Shape);
	});
	if (Points.IsEmpty()) return false;
	const bool ResourceFlag = Source.RallyKind!=EYardKind::None;
	auto* Resource = Source.RallySource.Get();
	const bool Depleted = Resource && Resource->Kind==EYardKind::Tree && !Resource->Resource.Left;

	auto ChooseExit = [&](FVector Goal,AYardStructure* Item) -> TOptional<FVector>
	{
		// Равные расстояния разрешаются по порядку фасада, даже при проверке нескольких деревьев.
		auto Sorted = Points;
		Sorted.StableSort([Goal](FVector A,FVector B)
		{
			return FVector::DistSquared2D(A,Goal)<FVector::DistSquared2D(B,Goal);
		});
		for (FVector Point : Sorted)
		{
			if (Item)
			{
				if (AYardCharacter::CanReachSource(Point,*Item)) return Point;
				continue;
			}
			CSV_CUSTOM_STAT_GLOBAL(YardPathQueries,1,ECsvCustomStatOp::Accumulate);
			auto* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(),Point,Goal);
			if (Path && Path->IsValid() && !Path->IsPartial()) return Point;
		}
		return {};
	};
	TOptional<FVector> PathExit;
	if (Depleted)
	{
		Resource = NextTree(*Resource,[&](AYardStructure& Tree)
		{
			PathExit = ChooseExit(Tree.GetActorLocation(),&Tree);
			return PathExit.IsSet();
		});
	}
	else if (Resource) PathExit = ChooseExit(Resource->GetActorLocation(),Resource);
	else if (!ResourceFlag && Source.Rally && CanRally(*Source.Rally)) PathExit = ChooseExit(*Source.Rally,nullptr);
	const FVector ReleasePoint = PathExit.Get(Points[0]);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
	auto* Unit = GetWorld()->SpawnActor<AYardCharacter>(CharacterType,ReleasePoint+FVector(0,0,100),FRotator::ZeroRotator,Params);
	if (!Unit) return false;
	Unit->Prepare(false);
	Unit->bWorker = bWorker;
	Unit->bSoldier = !bWorker;
	Fighters.Add(Unit);
	if (Depleted && Resource) Source.SetRally(Resource->GetActorLocation(),Resource);
	if (Depleted && !Resource)
		Refuse(LOCTEXT("Exhausted","Дерево истощено · поблизости нет доступных деревьев"));
	else if (Source.Rally && (!PathExit || !(Resource ? Unit->Gather(Resource) : Unit->Move(*Source.Rally))))
		Refuse(LOCTEXT("NoPath","Нет пути к точке сбора"));
	return true;
}

void AYardStructure::Produce(EYardJob Type)
{
	auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	if (Mode.bFoundation || Mode.bFinished || !bComplete || Health <= 0) return;
	if (Kind == EYardKind::Workshop)
	{
		if (Type != EYardJob::Reinforce && Type != EYardJob::Frost) return;
		bool Taken = Mode.Research.Contains(Type);
		for (auto& Facility : Mode.Facilities)
		{
			if (Facility.IsValid())
				for (const auto& Job : Facility->Queue.Jobs) Taken |= Job.Type == Type;
		}
		if (Taken)
		{
			Mode.Refuse(LOCTEXT("Taken","Уже заказано или изучено"));
			return;
		}
		if (!Queue.Add(Mode.Stock,Type,Mode.ResearchCost,Mode.ResearchSeconds,GetWorld()->GetTimeSeconds()))
		{
			Mode.Refuse((Mode.Stock-Mode.ResearchCost).Deficit());
			return;
		}
		if (Queue.Jobs.Num() == 1) Schedule();
		Mode.Changed();
		return;
	}
	const bool Worker = Type == EYardJob::Worker;
	if (!IsRecruiter() || (Worker ? Kind != EYardKind::Headquarters : Kind != EYardKind::Barracks || Type != EYardJob::Soldier)) return;
	if (Mode.Population() >= Mode.PopulationLimit)
	{
		Mode.Refuse(LOCTEXT("Limit","Достигнут лимит отряда"));
		return;
	}
	const FYardFunds Price = Worker ? Mode.WorkerCost : Mode.SoldierCost;
	const double Duration = Worker ? Mode.WorkerSeconds : Mode.SoldierSeconds;
	if (!Queue.Add(Mode.Stock,Type,Price,Duration,GetWorld()->GetTimeSeconds()))
	{
		Mode.Refuse((Mode.Stock-Price).Deficit());
		return;
	}
	if (Queue.Jobs.Num() == 1) Schedule();
	Mode.Changed();
}

void AYardStructure::CancelJob(int32 Index)
{
	auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	if (Mode.bFinished || Health <= 0 || !Queue.Jobs.IsValidIndex(Index)) return;
	Queue.Cancel(Mode.Stock,Index,GetWorld()->GetTimeSeconds());
	if (!Index) Schedule();
	Mode.Changed();
}

void AYardStructure::Schedule()
{
	bBlocked = false;
	GetWorldTimerManager().ClearTimer(QueueTimer);
	if (!Queue.Jobs.IsEmpty())
	{
		const float Remaining = FMath::Max(.001, Queue.Due - GetWorld()->GetTimeSeconds());
		GetWorldTimerManager().SetTimer(QueueTimer,this,&ThisClass::Deliver,Remaining);
	}
}

void AYardStructure::Deliver()
{
	auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	if (Mode.bFinished || Health <= 0 || Queue.Jobs.IsEmpty()) return;
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Queue.Ready(Now))
	{
		Schedule();
		return;
	}
	if (Kind == EYardKind::Workshop)
	{
		Mode.Research.Add(Queue.Jobs[0].Type);
		for (TActorIterator<AYardStructure> It(GetWorld()); It; ++It) It->Reinforce();
	}
	else if (!Mode.TryHire(*this,Queue.Jobs[0].Type == EYardJob::Worker))
	{
		if (!bBlocked && !Mode.NavigationPending())
		{
			bBlocked = true;
			Mode.Changed();
		}
		GetWorldTimerManager().SetTimer(QueueTimer,this,&ThisClass::Deliver,.25f);
		return;
	}
	Queue.Remove(0,Now);
	Schedule();
	Mode.Changed();
}

#undef LOCTEXT_NAMESPACE
