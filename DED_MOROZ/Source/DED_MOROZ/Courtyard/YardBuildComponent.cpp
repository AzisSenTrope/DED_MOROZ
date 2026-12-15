#include "YardBuildComponent.h"

#include "YardBuildPlacement.h"
#include "YardBuildVisual.h"
#include "YardCharacter.h"
#include "YardMode.h"
#include "YardStructure.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "YardBuild"

int32 FYardBuildSettings::Price(EYardKind Kind) const
{
	switch (Kind)
	{
	case EYardKind::Wall: return WallPrice;
	case EYardKind::Gate: return GatePrice;
	case EYardKind::Tower:
	case EYardKind::IceTower: return TowerPrice;
	case EYardKind::Repair: return RepairPrice;
	default: return 0;
	}
}

TArray<FVector> FYardBuildSettings::Cells(EYardKind Type, FVector Start, FVector End) const
{
	auto Snap = [this](FVector Point)
	{
		return FIntPoint(FMath::RoundToInt(Point.X / CellSize), FMath::RoundToInt(Point.Y / CellSize));
	};
	const FIntPoint First = Snap(Start);
	const FIntPoint Last = Snap(End);
	FIntPoint Delta = IsYardFortification(Type) ? Last - First : FIntPoint::ZeroValue;
	if (FMath::Abs(Delta.X) > FMath::Abs(Delta.Y))
	{
		Delta.Y = 0;
	}
	else
	{
		Delta.X = 0;
	}

	TArray<FVector> Result;
	// Хватит первой клетки за пределами зоны, чтобы отклонить весь ряд.
	const double Span = Delta.X ? BuildMax.X - BuildMin.X : BuildMax.Y - BuildMin.Y;
	const int32 MaxSteps = FMath::Max(0, FMath::FloorToInt(Span / CellSize)) + 1;
	const int32 Steps = FMath::Min(MaxSteps, FMath::Abs(Delta.X + Delta.Y));
	const FIntPoint Step(FMath::Sign(Delta.X), FMath::Sign(Delta.Y));
	for (int32 i = 0; i <= Steps; ++i)
	{
		const FIntPoint Cell = First + Step * i;
		Result.Add(Terrain.Ground(FVector(Cell.X * CellSize, Cell.Y * CellSize, 0)));
	}
	return Result;
}

bool FYardBuildSettings::Contains(FVector Center) const
{
	return Center.X >= BuildMin.X && Center.X <= BuildMax.X && Center.Y >= BuildMin.Y && Center.Y <= BuildMax.Y;
}

namespace YardBuild
{
	constexpr float ArrivalPeriod = 0.1f;
	constexpr float VisualPeriod = 0.05f;
	constexpr double ClearanceMargin = 5;
	constexpr double WorkPositionOffset = 10;
	constexpr double ProbeHeight = 90;
	constexpr double ProbeHalfHeight = 80;

	FText Name(EYardKind Kind)
	{
		switch (Kind)
		{
		case EYardKind::Wall: return LOCTEXT("Wall", "Стена");
		case EYardKind::Gate: return LOCTEXT("Gate", "Ворота");
		case EYardKind::Tower: return LOCTEXT("Tower", "Башня");
		case EYardKind::IceTower: return LOCTEXT("IceTower", "Ледяная башня");
		case EYardKind::Headquarters: return LOCTEXT("Headquarters", "Штаб");
		case EYardKind::Generator: return LOCTEXT("Generator", "Генератор");
		case EYardKind::Barracks: return LOCTEXT("Barracks", "Казарма");
		case EYardKind::Workshop: return LOCTEXT("Workshop", "Мастерская");
		case EYardKind::Escape: return LOCTEXT("Escape", "Выход");
		case EYardKind::Repair: return LOCTEXT("Repair", "Ремонт");
		default: return FText::GetEmpty();
		}
	}

	bool Occupied(UWorld& World, FVector Point, AActor* Ignore, AActor* Replaced)
	{
		const double Extent = World.GetAuthGameMode<AYardMode>()->Construction.HalfExtent();
		FCollisionQueryParams Query(SCENE_QUERY_STAT(YardOccupied), false, Ignore);
		if (Replaced)
		{
			Query.AddIgnoredActor(Replaced);
		}
		return World.OverlapBlockingTestByChannel(Point + FVector(0, 0, ProbeHeight), FQuat::Identity, ECC_Visibility,
			FCollisionShape::MakeBox(FVector(Extent, Extent, ProbeHalfHeight)), Query);
	}

	bool OnSite(const AYardCharacter& Builder, const TArray<FVector>& Cells, const FYardBuildSettings& Settings)
	{
		return !OutsideCells(Builder.GetActorLocation(), Cells, Settings.HalfExtent(),
			Builder.GetCapsuleComponent()->GetScaledCapsuleRadius());
	}

	bool WithinReach(AYardCharacter& Builder, FVector Point, FVector From, AYardStructure* Target,
		TConstArrayView<FVector> Area)
	{
		const auto& Settings = Builder.GetWorld()->GetAuthGameMode<AYardMode>()->Construction;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(YardReach), false, &Builder);
		if (Target)
		{
			Query.AddIgnoredActor(Target);
		}
		const double Radius = Builder.GetCapsuleComponent()->GetScaledCapsuleRadius();
		if (!Area.IsEmpty())
		{
			if (!OutsideCells(From, Area, Settings.HalfExtent(), Radius))
			{
				return false;
			}
		}
		else if ((!Target || !Target->bComplete) &&
			FMath::Max(FMath::Abs(Point.X - From.X), FMath::Abs(Point.Y - From.Y)) < Settings.CellSize * .5 + Radius + ClearanceMargin)
		{
			return false;
		}
		From.Z = Settings.Terrain.Height(From) + ProbeHeight;
		Point.Z += ProbeHeight;
		return FVector::DistSquared2D(Point, From) <= FMath::Square(Settings.WorkDistance)
			&& !Builder.GetWorld()->LineTraceTestByChannel(From, Point, ECC_Camera, Query);
	}
}

TConstArrayView<FVector> UYardBuildComponent::Clearance() const
{
	return bClearWholeRow ? MakeArrayView(Row) : TConstArrayView<FVector>();
}

bool UYardBuildComponent::FindWorkPosition(FVector Point, AYardStructure* Target, TConstArrayView<FVector> Area, FVector& Result) const
{
	AYardCharacter& Builder = *CastChecked<AYardCharacter>(GetOwner());
	const FVector From = Builder.GetActorLocation();
	if (YardBuild::WithinReach(Builder, Point, From, Target, Area))
	{
		Result = From;
		Result.Z = GetWorld()->GetAuthGameMode<AYardMode>()->Construction.Terrain.Height(From);
		return true;
	}

	// Оставляем место под будущую коллизию даже при подходе к пустой клетке.
	const auto& Settings = GetWorld()->GetAuthGameMode<AYardMode>()->Construction;
	const double Distance = FMath::Min(Settings.WorkDistance, Settings.CellSize + YardBuild::WorkPositionOffset);
	const UCapsuleComponent* Capsule = Builder.GetCapsuleComponent();
	const auto Available = [&](FVector Candidate)
	{
		if (!Area.IsEmpty())
		{
			// Навигация может сдвинуть конец пути. Проверяем место, куда действительно придёт капсула.
			const auto* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
			FNavLocation End;
			if (!Nav || !Nav->ProjectPointToNavigation(Candidate, End, FVector(45, 45, 150))
				|| FVector::Dist2D(Candidate, End.Location) > 48)
			{
				return false;
			}
			Candidate = End.Location;
			const FVector Center(Candidate.X, Candidate.Y, Settings.Terrain.Height(Candidate)+Capsule->GetScaledCapsuleHalfHeight()+2);
			FCollisionQueryParams Query(SCENE_QUERY_STAT(YardWorkPosition), false, &Builder);
			if (GetWorld()->OverlapBlockingTestByChannel(Center, FQuat::Identity, ECC_Pawn, Capsule->GetCollisionShape(), Query))
			{
				return false;
			}
		}
		return YardBuild::WithinReach(Builder, Point, Candidate, Target, Area) && Builder.CanRoute(Candidate);
	};
	return YardBuild::FindStand(From, Point, Distance, Area, Settings.HalfExtent(),
		Capsule->GetScaledCapsuleRadius(), Available, Result);
}

FText UYardBuildComponent::Validate(EYardKind Kind, const TArray<FVector>& Cells, AYardStructure* Target, FVector& WorkPosition) const
{
	const AYardMode& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	TConstArrayView<FVector> Area;
	if (Kind == EYardKind::Repair)
	{
		if (!IsValid(Target) || !Target->bComplete || Target->Health <= 0 ||
			!IsYardBuilding(Target->Kind))
		{
			return LOCTEXT("NeedBuilding", "Выберите готовое укрепление");
		}
		if (auto* Site = Mode.Sites.Find(Cells[0]); Site && *Site != this)
		{
			return LOCTEXT("RepairBusy", "Здесь уже работают");
		}
		if (Target->Health == Target->MaxHealth)
		{
			return LOCTEXT("Full", "Ремонт не нужен");
		}
	}
	else
	{
		if (!IsYardBuilding(Kind) || (Mode.bFoundation && !IsYardFortification(Kind)))
		{
			return LOCTEXT("NeedPlan", "Выберите постройку");
		}
		if (Kind == EYardKind::Headquarters || Kind == EYardKind::Generator)
		{
			if (auto* Site = Mode.UniqueSites.Find(Kind); Site && *Site != this)
			{
				return LOCTEXT("Reserved", "Уже строится");
			}
			for (TActorIterator<AYardStructure> It(GetWorld()); It; ++It)
			{
				if (It->Kind == Kind && It->bComplete && It->Health > 0) return LOCTEXT("Unique", "Уже построено");
			}
		}
		AYardStructure* Old = Workpiece.Get();
		auto& Builder = *CastChecked<AYardCharacter>(GetOwner());
		if (YardBuild::OnSite(Builder, Cells, Mode.Construction))
		{
			Area = Cells;
		}
		for (const FVector& Point : Cells)
		{
			if (Mode.Construction.Terrain.IsRamp(Point) || Point.Z!=Cells[0].Z)
			{
				return LOCTEXT("Slope", "Нужна ровная площадка");
			}
			if (!Mode.Construction.Contains(Point))
			{
				return LOCTEXT("Bounds", "Вне зоны стройки");
			}
			if (auto* Site = Mode.Sites.Find(Point); Site && *Site != this)
			{
				return LOCTEXT("Site", "Клетка зарезервирована");
			}
			if (Mode.IsProtected(Point))
			{
				return LOCTEXT("Protected", "Место защищено");
			}
			const auto Cell = Mode.Construction.CellSize;
			if (Mode.Construction.Terrain.Barriers.Contains(FIntPoint(FMath::RoundToInt(Point.X/Cell), FMath::RoundToInt(Point.Y/Cell))) ||
				YardBuild::Occupied(*GetWorld(), Point, &Builder, Old && !Old->bComplete ? Old : nullptr))
			{
				return LOCTEXT("Occupied", "Клетка занята");
			}
		}
	}

	const auto Balance = Mode.Stock + Held() - Mode.Cost(Kind)*Cells.Num();
	if (!Balance.Enough())
	{
		return Mode.bFoundation ? LOCTEXT("Funds", "Не хватает материалов") : Balance.Deficit();
	}
	for (int32 i = Cells.Num() - 1; i >= 0; --i)
	{
		if (!FindWorkPosition(Cells[i], Target, Area, WorkPosition))
		{
			return LOCTEXT("Blocked", "Нет подхода");
		}
	}
	return FText::GetEmpty();
}

void UYardBuildComponent::Preview(EYardKind Kind, FVector Start, FVector End, uint8 Rotation)
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardPreview);
	const auto& Settings = GetWorld()->GetAuthGameMode<AYardMode>()->Construction;
	TArray<FVector> Cells = Settings.Cells(Kind, Start, End);
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bSame = Kind == PreviewType && Cells == PreviewCells;
	const bool Turned = Rotation != PreviewRotation;
	if (bSame && Now < CheckAgainAt)
	{
		// Квадратная занятость и подход не зависят от поворота.
		if (Turned)
		{
			PreviewRotation = Rotation;
			DrawPlan();
		}
		return;
	}
	CheckAgainAt = Now + 0.15;
	FVector Unused;
	const FText Error = Validate(Kind, Cells, nullptr, Unused);
	if (bSame && !Turned && Error.EqualTo(PreviewError))
	{
		return;
	}
	auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	if (Mode.bFoundation) ClearPreview();
	PreviewRotation = Rotation;
	PreviewCells = MoveTemp(Cells);
	PreviewType = Kind;
	PreviewError = Error;
	PreviewPrice = int64(Settings.Price(Kind)) * PreviewCells.Num();

	if (!Mode.bFoundation)
	{
		DrawPlan();
		return;
	}
	const FLinearColor Color = Error.IsEmpty() ? FLinearColor(0.12f, 1.f, 0.67f) : FLinearColor(1.f, 0.2f, 0.08f);
	const auto Surface = Error.IsEmpty() ? YardVisual::Mint : YardVisual::Wine;
	const double Size = Settings.CellSize;
	for (int32 i = 0; i < PreviewCells.Num(); ++i)
	{
		const FVector Point = PreviewCells[i];
		for (int Side : {-1, 1})
		{
			Markers.Add(YardVisual::Block(*GetOwner(), nullptr, Point + FVector(Size * .45 * Side, 0, 5), {9, Size * .94, 8}, Surface));
			Markers.Add(YardVisual::Block(*GetOwner(), nullptr, Point + FVector(0, Size * .45 * Side, 5), {Size * .94, 9, 8}, Surface));
		}
		Markers.Add(YardVisual::Label(*GetOwner(), nullptr, Point + FVector(0, 0, 10), FText::AsNumber(i + 1), Color));
	}
	FText Price = FText::Format(LOCTEXT("Cost", "{0} · {1} мат."), YardBuild::Name(Kind),
		PreviewPrice);
	if (!Error.IsEmpty())
	{
		Price = FText::Format(LOCTEXT("Error", "{0}\n{1}"), Price, Error);
	}
	Markers.Add(YardVisual::Label(*GetOwner(), nullptr, PreviewCells.Last() + FVector(0, 0, 182), Price, Color));
}

void UYardBuildComponent::DrawPlan()
{
	const auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	const double Size = Mode.Construction.CellSize;
	const double Scale = Mode.Construction.HalfExtent()/98.;
	const bool Valid = PreviewError.IsEmpty();
	PlacementText = FText::Format(LOCTEXT("Estimate","{0} × {1}   {2}   {3}"),
		YardBuild::Name(PreviewType), PreviewCells.Num(), (Mode.Cost(PreviewType)*PreviewCells.Num()).Label(),PreviewError);

	// По одному компоненту на материал независимо от длины ряда. Клетки — в координатах двора.
	auto Update = [&](TObjectPtr<UInstancedStaticMeshComponent>& Part,const TArray<FTransform>& Instances,const TCHAR* Material, bool Dark=false)
	{
		if (!Part)
		{
			CSV_CUSTOM_STAT_GLOBAL(YardNewPreviewMeshes,1,ECsvCustomStatOp::Accumulate);
			Part = NewObject<UInstancedStaticMeshComponent>(GetOwner());
			Part->SetCanEverAffectNavigation(false);
			Part->SetGenerateOverlapEvents(false);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetCastShadow(false);
			Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
			Part->RegisterComponent();
		}
		if (Dark)
		{
			auto* Tint = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
			if (!Tint) Tint = Part->CreateDynamicMaterialInstance(0,LoadObject<UMaterialInterface>(nullptr,Material));
			Tint->SetVectorParameterValue(TEXT("Tint"),Valid ? FLinearColor(.002f,.059f,.035f) : FLinearColor(.13f,.002f,.006f));
		}
		else Part->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,Material));
		if (Part->GetInstanceCount()==Instances.Num())
			Part->BatchUpdateInstancesTransforms(0,Instances,false,true,true);
		else
		{
			Part->ClearInstances();
			Part->AddInstances(Instances,false,false,false);
		}
		Part->SetVisibility(true);
	};
	TArray<FTransform> Parts,Lines,Marks,Beams;
	const auto Model = YardVisual::Building(PreviewType,true);
	const FRotator Turn(0,90*(PreviewRotation+YardVisual::LocalTurns(PreviewType)),0);
	for (FVector Cell : PreviewCells)
	{
		if (!Valid && Mode.Construction.Terrain.Barriers.Contains((FVector2D(Cell)/Size).IntPoint()))
			Cell.Z+=275;
		const FTransform Frame(Turn,Cell,FVector(Scale,Scale,1));
		for (const auto& Block : Model)
		{
			using D = YardVisual::EDetail;
			const bool Dark = Block.Detail==D::Trim || Block.Detail==D::Band;
			auto& List = Block.Detail==D::Chevron ? Marks : Dark ? Beams : Parts;
			List.Add(FTransform(Block.Angle,Block.At,Block.Size/100.) * Frame);
		}
		for (int Side : {-1,1})
		{
			Lines.Emplace(FQuat::Identity,Cell+FVector(Size*.45*Side,0,5),FVector(9,Size*.94,8)/100.);
			Lines.Emplace(FQuat::Identity,Cell+FVector(0,Size*.45*Side,5),FVector(Size*.94,9,8)/100.);
		}
	}
	Update(Ghost,Parts,Valid ? TEXT("/Game/Courtyard/MI_PlacementValid.MI_PlacementValid") :
		TEXT("/Game/Courtyard/MI_PlacementBlocked.MI_PlacementBlocked"));
	Update(Trim,Beams,TEXT("/Game/Courtyard/MI_PlacementValid.MI_PlacementValid"),true);
	Update(Outline,Lines,Valid ? YardVisual::Mint : YardVisual::Wine);
	Update(Arrows,Marks,TEXT("/Game/Courtyard/MI_Roof.MI_Roof"));
}

void UYardBuildComponent::ClearPreview()
{
	if (Ghost && PreviewType!=EYardKind::None)
	{
		Ghost->SetVisibility(false);
		Trim->SetVisibility(false);
		Outline->SetVisibility(false);
		Arrows->SetVisibility(false);
		PlacementText = FText::GetEmpty();
	}
	for (USceneComponent* Part : Markers)
	{
		Part->DestroyComponent();
	}
	Markers.Reset();
	PreviewCells.Reset();
	PreviewType = EYardKind::None;
	PreviewError = FText::GetEmpty();
	PreviewPrice = 0;
}

bool UYardBuildComponent::Order(EYardKind Kind, FVector Start, FVector End, AYardStructure* Target, uint8 Rotation)
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardOrder);
	auto& Builder = *CastChecked<AYardCharacter>(GetOwner());
	auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	if (!Mode.CanBuild(&Builder))
	{
		return false;
	}
	const bool bInteraction = Kind == EYardKind::Repair;
	if (!bInteraction)
	{
		Target = nullptr;
	}
	TArray<FVector> Cells = bInteraction && IsValid(Target)
		? TArray<FVector>{Target->GetActorLocation()} : Mode.Construction.Cells(Kind, Start, End);
	FVector WorkPosition;
	const FText Error = Validate(Kind, Cells, Target, WorkPosition);
	if (!Error.IsEmpty())
	{
		Mode.Refuse(Error);
		return false;
	}
	Builder.StopOrder();

	verify(Reserve.Book(Mode.Stock, Mode.Cost(Kind), Cells.Num()));
	for (FVector Cell : Cells) Mode.Sites.Add(Cell, this);
	Mode.bCheckExits = true;
	if (Kind == EYardKind::Headquarters || Kind == EYardKind::Generator) Mode.UniqueSites.Add(Kind,this);
	CSV_EVENT_GLOBAL(TEXT("YardOrder %d"), Cells.Num());
	Action = Kind;
	OrderRotation = Rotation;
	Workpiece = Target;
	bClearWholeRow = !bInteraction && YardBuild::OnSite(Builder, Cells, Mode.Construction);
	Row = MoveTemp(Cells);
	Index = 0;
	Approach(WorkPosition);
	Mode.Changed();
	return true;
}

float UYardBuildComponent::Duration(EYardKind Kind) const
{
	const auto* Mode = GetWorld()->GetAuthGameMode<AYardMode>();
	if (Kind == EYardKind::Repair) return RepairSeconds;
	if (IsYardFortification(Kind)) return SectionSeconds;
	return Kind == EYardKind::Escape ? Mode->ExitSeconds : Mode->FacilitySeconds;
}

void UYardBuildComponent::Approach(FVector WorkPosition)
{
	auto& Builder = *CastChecked<AYardCharacter>(GetOwner());
	if (!YardBuild::WithinReach(Builder, Row[Index], Builder.GetActorLocation(), Workpiece.Get(), Clearance())
		&& !Builder.RouteTo(WorkPosition))
	{
		Abort(LOCTEXT("Unreachable", "Участок недоступен"));
		return;
	}
	GetWorld()->GetTimerManager().SetTimer(ApproachTimer, this, &UYardBuildComponent::CheckArrival,
		YardBuild::ArrivalPeriod, true);
}

void UYardBuildComponent::CheckArrival()
{
	auto& Builder = *CastChecked<AYardCharacter>(GetOwner());
	if (Builder.NavigationPending())
	{
		return;
	}
	const FVector Point = Row[Index];
	AYardStructure* Part = Workpiece.Get();
	if (bClearWholeRow && Index == 0)
	{
		for (const FVector& Cell : Row)
		{
			if (YardBuild::Occupied(*GetWorld(), Cell, &Builder))
			{
				Abort(LOCTEXT("Occupied", "Клетка занята"));
				return;
			}
		}
	}
	if (!YardBuild::WithinReach(Builder, Point, Builder.GetActorLocation(), Part, Clearance()))
	{
		if (!Builder.IsRouting())
		{
			Abort(LOCTEXT("Unreachable", "Участок недоступен"));
		}
		return;
	}
	GetWorld()->GetTimerManager().ClearTimer(ApproachTimer);
	Builder.StopRoute();
	auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	const bool bRepair = Action == EYardKind::Repair;
	if (!bRepair)
	{
		if (YardBuild::Occupied(*GetWorld(), Point))
		{
			Abort(LOCTEXT("Occupied", "Клетка занята"));
			return;
		}
		Part = GetWorld()->SpawnActor<AYardStructure>(Mode.StructureType, Point, FRotator(0,90*OrderRotation,0));
		if (Part)
		{
			Part->Setup(Action, false);
			Workpiece = Part;
		}
	}
	if (!Part)
	{
		Abort(LOCTEXT("Lost", "Цель потеряна"));
		return;
	}
	Builder.SetActorRotation((Point - Builder.GetActorLocation()).GetSafeNormal2D().Rotation());
	const float Duration = this->Duration(Action);
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.SetTimer(WorkTimer, this, &UYardBuildComponent::Finish, Duration);
	Timers.SetTimer(WorkVisualTimer, this, &UYardBuildComponent::RefreshWorkVisual, YardBuild::VisualPeriod, true);
	Builder.ShowWork(Duration);
	Part->BeginWork(Progress());
	Mode.Changed();
}

FYardProgress UYardBuildComponent::Progress() const
{
	FYardProgress Work;
	const FTimerManager& Timers = GetWorld()->GetTimerManager();
	const float Duration = Timers.GetTimerRate(WorkTimer);
	if (Workpiece.IsValid() && Duration > 0.f)
	{
		Work.Part = Workpiece.Get();
		Work.bRepair = Action == EYardKind::Repair;
		Work.Sample(Duration, FMath::Max(0.f, Timers.GetTimerRemaining(WorkTimer)));
	}
	return Work;
}

void UYardBuildComponent::RefreshWorkVisual()
{
	const FYardProgress Work = Progress();
	if (Work.Part)
	{
		Work.Part->UpdateWork(Work);
	}
}

void UYardBuildComponent::StopWorkVisual(bool bSuccess)
{
	// Дескриптор таймера уникален для этапа. Старая операция не обновляет следующий объект.
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	if (!WorkVisualTimer.IsValid())
	{
		return;
	}
	Timers.ClearTimer(WorkVisualTimer);
	CastChecked<AYardCharacter>(GetOwner())->StopWork();
	if (Workpiece.IsValid())
	{
		Workpiece->EndWork(bSuccess);
	}
}

void UYardBuildComponent::Finish()
{
	auto& Builder = *CastChecked<AYardCharacter>(GetOwner());
	AYardStructure* Part = Workpiece.Get();
	if (!Part || !YardBuild::WithinReach(Builder, Row[Index], Builder.GetActorLocation(), Part, Clearance()))
	{
		Abort(LOCTEXT("Unreachable", "Участок недоступен"));
		return;
	}
	if (Action != EYardKind::Repair && YardBuild::Occupied(*GetWorld(), Row[Index], Part))
	{
		Abort(LOCTEXT("Occupied", "Клетка занята"));
		return;
	}
	StopWorkVisual(true);
	if (Action == EYardKind::Repair)
	{
		Part->Repair();
	}
	else
	{
		Part->Complete();
	}
	Reserve.Finish();
	GetWorld()->GetAuthGameMode<AYardMode>()->Sites.Remove(Row[Index]);
	Workpiece.Reset();
	if (++Index == Row.Num())
	{
		Cancel();
	}
	else
	{
		GetWorld()->GetTimerManager().SetTimer(ApproachTimer, this, &UYardBuildComponent::NextSection,
			YardBuild::ArrivalPeriod, true);
	}
	GetWorld()->GetAuthGameMode<AYardMode>()->Changed();
}

void UYardBuildComponent::NextSection()
{
	auto& Builder = *CastChecked<AYardCharacter>(GetOwner());
	if (Builder.NavigationPending())
	{
		return;
	}
	FVector WorkPosition;
	if (YardBuild::Occupied(*GetWorld(), Row[Index], &Builder) || !FindWorkPosition(Row[Index], nullptr, Clearance(), WorkPosition))
	{
		Abort(LOCTEXT("Unreachable", "Участок недоступен"));
		return;
	}
	Approach(WorkPosition);
}

void UYardBuildComponent::TargetLost(AYardStructure* Target)
{
	if (Workpiece.Get() == Target)
	{
		StopWorkVisual(false);
		Workpiece.Reset();
		if (Action != EYardKind::Repair) Reserve.Finish();
		Abort(LOCTEXT("Lost", "Цель потеряна"));
	}
}

void UYardBuildComponent::Abort(FText Reason)
{
	CastChecked<AYardCharacter>(GetOwner())->StopOrder();
	GetWorld()->GetAuthGameMode<AYardMode>()->Refuse(Reason);
}

void UYardBuildComponent::Cancel()
{
	if (Action == EYardKind::None)
	{
		return;
	}
	StopWorkVisual(false);
	GetWorld()->GetTimerManager().ClearTimer(WorkTimer);
	GetWorld()->GetTimerManager().ClearTimer(ApproachTimer);
	if (Workpiece.IsValid() && !Workpiece->bComplete)
	{
		Workpiece->Destroy();
	}
	Workpiece.Reset();
	auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	for (int32 I=Index; I<Row.Num(); ++I) Mode.Sites.Remove(Row[I]);
	Mode.UniqueSites.Remove(Action);
	Mode.bCheckExits = true;
	Action = EYardKind::None;
	bClearWholeRow = false;
	Row.Reset();
	Reserve.Return(Mode.Stock);
	Mode.Changed();
}

FText UYardBuildComponent::Status() const
{
	if (Action == EYardKind::None)
	{
		return FText::GetEmpty();
	}
	const FYardProgress Work = Progress();
	const FText Stage = !Work.Part ? LOCTEXT("Approaching", "подход")
		: FText::Format(LOCTEXT("Remaining", "{0} с"), Work.Seconds);
	return FText::Format(LOCTEXT("Status", "{0} {1}/{2} · {3}"), YardBuild::Name(Action), Index + 1, Row.Num(), Stage);
}

void UYardBuildComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Reason == EEndPlayReason::Destroyed && GetWorld()->GetAuthGameMode<AYardMode>()) Cancel();
	ClearPreview();
	StopWorkVisual(false);
	GetWorld()->GetTimerManager().ClearTimer(WorkTimer);
	GetWorld()->GetTimerManager().ClearTimer(ApproachTimer);
	Super::EndPlay(Reason);
}

#undef LOCTEXT_NAMESPACE
