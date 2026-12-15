#include "YardCombatComponent.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "YardCharacter.h"
#include "YardMode.h"
#include "YardSnowball.h"
#include "YardStructure.h"

UYardCombatComponent::UYardCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	Throw.Range = 900.f;
	Throw.Windup = 0.3f;
	Throw.Recovery = 0.7f;
	Throw.CharacterDamage = 10;

	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> StrikeFx(TEXT("/Game/TopDown/Cursor/FX_Cursor_Failure.FX_Cursor_Failure"));
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> SnowFx(TEXT("/Game/TopDown/Cursor/FX_Cursor_Success.FX_Cursor_Success"));
	Strike.ImpactEffect = StrikeFx.Object;
	Throw.ImpactEffect = SnowFx.Object;
}

void UYardCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	Fighter = CastChecked<AYardCharacter>(GetOwner());
	Mode = GetWorld()->GetAuthGameMode<AYardMode>();
}

void UYardCombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Deferred.Reset();
	GetWorld()->GetTimerManager().ClearTimer(SlowTimer);
	GetWorld()->GetTimerManager().ClearTimer(Sprint);
	Super::EndPlay(EndPlayReason);
}

const FYardAttack& UYardCombatComponent::Settings() const
{
	return Fighter->bSanta ? Strike : Throw;
}

int32 UYardCombatComponent::DamageAgainst(AActor* Target) const
{
	if (!Mode || Mode->bFinished || Fighter->Health <= 0 || !IsValid(Target))
	{
		return 0;
	}
	EYardKind Kind = EYardKind::None;
	if (const AYardCharacter* Enemy = Cast<AYardCharacter>(Target))
	{
		if (Enemy->Health > 0 && (Fighter->bSanta ? Mode->bArena == Enemy->bWave :
			Enemy == Mode->Santa && Mode->bArena == Fighter->bWave))
		{
			Kind = Enemy->bSanta ? EYardKind::Santa : EYardKind::Survivor;
		}
	}
	else if (const AYardStructure* Structure = Cast<AYardStructure>(Target))
	{
		if (Structure->Health > 0 && Mode->bArena == (Structure->Kind == EYardKind::Barrier))
		{
			Kind = Structure->Kind;
			if (Kind == EYardKind::Totem && (Fighter == Mode->Survivor || Fighter->bSoldier) &&
				Mode->Totem.Get()==Structure && GetWorld()->GetTimeSeconds()<Mode->Run.RespawnAt) return Throw.CharacterDamage;
		}
	}
	const int32 Base = Settings().Damage(Fighter->bSanta, Kind, Mode->HasSiege());
	if (Base>0 && Fighter->bSanta && Kind==EYardKind::Survivor)
		return Base + Mode->Hero.StrikeBonus();
	return Fighter->bSanta && IsYardBuilding(Kind) ? Base + Mode->Hero.Power() + (Mode->Hero.Active(EYardSkill::Siege) ? Mode->Hero.Settings.SiegeDamage : 0) : Base;
}

bool UYardCombatComponent::InReach(AActor* Target) const
{
	const FVector From = Fighter->GetActorLocation();
	FVector To = Target->GetActorLocation();
	if (FVector::DistSquared2D(From, To) > FMath::Square(Settings().Range))
	{
		return false;
	}
	// Снежок может встретить преграду в полёте. Удар требует свободной линии до цели.
	if (!Fighter->bSanta && !Fighter->bHostile)
	{
		return true;
	}
	if (Mode->bFoundation) To.Z = From.Z;
	else if (Target->IsA<AYardStructure>()) To.Z += 98;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(YardStrike), false, Fighter.Get());
	Query.AddIgnoredActor(Target);
	return !GetWorld()->LineTraceTestByChannel(From, To, ECC_Camera, Query);
}

void UYardCombatComponent::Defend(AActor* Target)
{
	if (!DamageAgainst(Target) || !InReach(Target)) return;
	bStationary = true;
	TargetActor = Target;
	SetComponentTickEnabled(true);
}

bool UYardCombatComponent::Attack(AActor* Target)
{
	return StartAttack(Target,false);
}

bool UYardCombatComponent::StartAttack(AActor* Target, bool bAuto)
{
	if (!DamageAgainst(Target))
	{
		return false;
	}
	const bool bWaitForNav = Fighter->bSanta && Fighter->NavigationPending();
	const bool bApproach = !bWaitForNav && !InReach(Target);
	FVector Destination = FVector::ZeroVector;
	if (bApproach && !Fighter->Approach(Target->GetActorLocation(), Settings().Range, Destination, Target))
	{
		if (!bAuto) Mode->Refuse(NSLOCTEXT("YardCombat", "Unreachable", "Нет пути к цели"));
		return false;
	}
	if (bWaitForNav || (Fighter->bSanta && Clock.IsWindingUp()))
	{
		Defer({EOrder::Attack, Mode->bArena, FVector::ZeroVector, Target});
		return true;
	}

	Fighter->StopOrder();
	TargetActor = Target;
	if (Fighter->bSanta) Mode->Changed();
	LastGoal = Target->GetActorLocation();
	NextRepathAt = 0;
	if (bApproach && !Fighter->RouteTo(Destination))
	{
		Cancel();
		return false;
	}
	SetComponentTickEnabled(true);
	return true;
}

void UYardCombatComponent::RequestContinuation()
{
	if (Deferred || Mode->Pickup.IsValid() || DamageAgainst(TargetActor.Get())) return;
	Continuation = FContinuation{OrderVersion,Mode->bArena,Mode->Run.FinishAt};
	TargetActor.Reset();
	SetComponentTickEnabled(false);
}

// Один выбор после всех контактов, появления волны и определения исхода.
void UYardCombatComponent::ContinueAttack()
{
	if (!Continuation) return;
	if (Continuation->Version!=OrderVersion || Continuation->bArena!=Mode->bArena ||
		Continuation->Deadline!=Mode->Run.FinishAt || Mode->bFinished || !Fighter->Health ||
		Deferred || Mode->Pickup.IsValid() || IsAttacking())
	{
		Continuation.Reset();
		return;
	}
	if (Mode->AwaitingRepath() || Fighter->NavigationPending()) return;
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardContinueAttack);
	CSV_CUSTOM_STAT_GLOBAL(YardSearches,1,ECsvCustomStatOp::Accumulate);
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
	++Searches;
#endif
	Continuation.Reset();
	const FVector Here = Fighter->GetActorLocation();
	const double Radius = ChainCells * Mode->Construction.CellSize;
	TArray<AYardCharacter*, TInlineAllocator<24>> Targets;
	for (TActorIterator<AYardCharacter> It(GetWorld()); It; ++It)
		if (*It!=Fighter && FVector::DistSquared2D(Here,It->GetActorLocation())<=Radius*Radius && DamageAgainst(*It))
			Targets.Add(*It);
	Targets.StableSort([Here](const AYardCharacter& A, const AYardCharacter& B)
	{
		const auto L = A.GetActorLocation(), R = B.GetActorLocation();
		const double Left = FVector::DistSquared2D(Here,L), Right = FVector::DistSquared2D(Here,R);
		return Left!=Right ? Left<Right : L.X!=R.X ? L.X<R.X : L.Y<R.Y;
	});
	for (auto* Target : Targets)
		if (StartAttack(Target,true)) return;
	Mode->Changed();
}

void UYardCombatComponent::DeferPickup(AActor* Target)
{
	Defer({EOrder::Pickup,Mode->bArena,FVector::ZeroVector,Target});
}

void UYardCombatComponent::DeferMove(FVector Position, EYardMove Movement)
{
	Defer({EOrder::Move, Mode->bArena, Position, nullptr, Movement});
}

void UYardCombatComponent::Defer(const FOrder& Order)
{
	const bool bFirst = !HasDeferredOrder();
	Continuation.Reset();
	++OrderVersion;
	Deferred = Order;
	SetComponentTickEnabled(true);
	if (bFirst)
	{
		Mode->Changed();
	}
}

void UYardCombatComponent::ExecuteDeferred()
{
	// После пролома маршрут можно проверять только на свежей сетке. Рывку путь не нужен.
	if (Deferred->Kind != EOrder::Dash && (Mode->AwaitingRepath() || Fighter->NavigationPending()))
	{
		return;
	}
	const FOrder Order = *Deferred;
	Deferred.Reset();
	SetComponentTickEnabled(TargetActor.IsValid());
	if (Mode->bArena == Order.bArena && !Mode->bFinished && Fighter->Health > 0)
	{
		switch (Order.Kind)
		{
		case EOrder::Move:
			Fighter->Move(Order.Point, Order.Movement);
			break;
		case EOrder::Pickup:
			Mode->Collect(Cast<AYardStructure>(Order.Target.Get()),true);
			break;
		case EOrder::Attack:
			Attack(Order.Target.Get());
			break;
		case EOrder::Skill:
			Use(Order.Skill,Order.Point,Order.Target.Get());
			break;
		case EOrder::Dash:
			Dash(Order.Point);
			break;
		}
	}
	Mode->Changed();
}

void UYardCombatComponent::Cancel()
{
	Continuation.Reset();
	++OrderVersion;
	Casting = EYardSkill::Empty;
	bStationary = false;
	if (Clock.IsWindingUp())
	{
		Fighter->CancelWindup();
	}
	Clock.Cancel();
	bWaitingForRepeat = false;
	TargetActor.Reset();
	SetComponentTickEnabled(false);
	if (Deferred)
	{
		Deferred.Reset();
		Mode->Changed();
	}
}

void UYardCombatComponent::ResetCombat()
{
	Cancel();
	Clock = {};
	if (Mode->bFoundation) DashReadyAt = 0;
	GetWorld()->GetTimerManager().ClearTimer(Sprint);
	bFast = false;
	GetWorld()->GetTimerManager().ClearTimer(SlowTimer);
	EndSlow();
}

void UYardCombatComponent::ApproachTarget(AActor* Target, double Now)
{
	constexpr float RepathDistanceCm = 35.f;
	constexpr double RepathIntervalSeconds = 0.1;
	const FVector Goal = Target->GetActorLocation();
	if (Fighter->NavigationPending() || Now < NextRepathAt ||
		(Fighter->IsRouting() && FVector::DistSquared2D(LastGoal, Goal) < FMath::Square(RepathDistanceCm)))
	{
		return;
	}

	NextRepathAt = Now + RepathIntervalSeconds;
	LastGoal = Goal;
	FVector Destination;
	if (!Fighter->Approach(Goal, Settings().Range, Destination, Target) || !Fighter->RouteTo(Destination))
	{
		Fighter->StopRoute();
		Cancel();
	}
}

void UYardCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardCombatTick);
	Super::TickComponent(DeltaTime, TickType, TickFunction);
	const double Now = GetWorld()->GetTimeSeconds();
	AActor* Target = TargetActor.Get();
	if (bStationary && (!DamageAgainst(Target) || !InReach(Target)))
	{
		Cancel();
		return;
	}
	if (Clock.IsWindingUp())
	{
		// Исчезновение цели Клауса означает промах в положенный срок.
		if (!Fighter->bSanta && !DamageAgainst(Target))
		{
			Cancel();
			return;
		}
		if (!Clock.Contact(Now))
		{
			return;
		}
		if (Casting != EYardSkill::Empty)
		{
			ContactSkill(Target);
			return;
		}
		const int32 Damage = DamageAgainst(Target);
		Fighter->ShowContact();
		bWaitingForRepeat = Damage && !HasDeferredOrder();
		if (!bWaitingForRepeat)
		{
			TargetActor.Reset();
			SetComponentTickEnabled(HasDeferredOrder());
		}
		if (Damage)
		{
			ResolveContact(Target, Damage);
		}
		// Урон мог завершить прогон и очистить приказ.
		if (Deferred)
		{
			ExecuteDeferred();
		}
		return;
	}
	if (Deferred)
	{
		ExecuteDeferred();
		return;
	}
	if (!DamageAgainst(Target))
	{
		Fighter->StopRoute();
		Cancel();
		return;
	}

	if (bWaitingForRepeat)
	{
		if (!Clock.IsReady(Now))
		{
			return;
		}
		bWaitingForRepeat = false;
	}
	if (!InReach(Target))
	{
		ApproachTarget(Target, Now);
		return;
	}
	if (Fighter->IsRouting())
	{
		Fighter->StopRoute();
	}
	if (Clock.Start(Now, Settings()))
	{
		Fighter->SetActorRotation((Target->GetActorLocation() - Fighter->GetActorLocation()).GetSafeNormal2D().Rotation());
		Fighter->ShowWindup(Settings().ContactDelay());
	}
}

void UYardCombatComponent::ResolveContact(AActor* Target, int32 Damage)
{
	const FVector From = Fighter->GetActorLocation();
	FVector To = Target->GetActorLocation();
	if (Mode->bFoundation) To.Z = From.Z;
	else if (Target->IsA<AYardStructure>()) To.Z += 98;
	if (!Fighter->bSanta && !Fighter->bMelee)
	{
		CSV_SCOPED_TIMING_STAT_GLOBAL(YardThrow);
		FActorSpawnParameters Spawn;
		Spawn.Owner = Fighter.Get();
		if (AYardSnowball* Ball = GetWorld()->SpawnActor<AYardSnowball>(From, (To - From).Rotation(), Spawn))
		{
			Ball->Launch(Throw, SnowballSpeed);
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
			++Throws;
#endif
		}
		return;
	}
	if (!InReach(Target))
	{
		return;
	}
	if (Strike.ImpactEffect)
	{
		CSV_SCOPED_TIMING_STAT_GLOBAL(YardStrikeEffect);
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Strike.ImpactEffect, To);
	}
	if (AYardStructure* Structure = Cast<AYardStructure>(Target))
	{
		Structure->Hurt(Damage);
	}
	else if (AYardCharacter* Enemy = Cast<AYardCharacter>(Target))
	{
		Enemy->Hurt(Damage,Fighter.Get());
	}
}

float UYardCombatComponent::DashRemaining() const
{
	return static_cast<float>(FMath::Max(0., DashReadyAt - GetWorld()->GetTimeSeconds()));
}

bool UYardCombatComponent::Dash(FVector Point)
{
	if (!Mode || Mode->bFinished || !Fighter->bSanta || Fighter->Health <= 0 || DashRemaining() > 0.f)
	{
		return false;
	}
	const FVector Direction = (Point - Fighter->GetActorLocation()).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		return false;
	}
	if (Clock.IsWindingUp())
	{
		Defer({EOrder::Dash, Mode->bArena, Point, nullptr});
		return true;
	}
	Fighter->StopOrder();
	Fighter->GetCharacterMovement()->StopMovementImmediately();
	Fighter->SetActorRotation(Direction.Rotation());
	const auto& Surface = Mode->Construction.Terrain;
	const FVector Start = Fighter->GetActorLocation();
	const int32 Steps = Surface.Terraces.IsEmpty() ? 1 : FMath::CeilToInt(DashDistance/40.f);
	for (int32 I=1; I<=Steps; ++I)
	{
		FVector Next = Start+Direction*(DashDistance*I/Steps);
		const double Lift = Surface.Height(Next)-Surface.Height(Start);
		if (Surface.IsRamp(Next) || Lift!=0) Next.Z = Surface.Height(Next)+101;
		if (FMath::Abs(Next.Z-Fighter->GetActorLocation().Z)>40) break;
		FHitResult Hit;
		Fighter->SetActorLocation(Next,true,&Hit);
		if (Hit.bBlockingHit) break;
	}
	DashReadyAt = GetWorld()->GetTimeSeconds() + DashCooldown * Mode->Hero.DashFactor();
	if (Mode->Hero.Active(EYardSkill::Haste))
	{
		bFast = true;
		UpdateSpeed();
		GetWorld()->GetTimerManager().SetTimer(Sprint,this,&ThisClass::EndSprint,Mode->Hero.Settings.SprintSeconds);
	}
	Mode->Changed();
	return true;
}

void UYardCombatComponent::Slow(float Factor, float Seconds)
{
	if (!Mode || Mode->bFinished || !Fighter->bSanta || Fighter->Health <= 0 || Seconds <= 0.f)
	{
		return;
	}
	SlowFactor = FMath::Clamp(Factor,0.f,1.f);
	if (Mode->Hero.Active(EYardSkill::Ward)) Seconds *= 1.f-Mode->Hero.Settings.WardPercent*.01f;
	UpdateSpeed();
	GetWorld()->GetTimerManager().SetTimer(SlowTimer,this,&ThisClass::EndSlow,Seconds);
}

float UYardCombatComponent::WalkSpeed(const FYardHero& Loadout) const
{
	return Loadout.WalkSpeed(Fighter->Speed,bFast,SlowFactor);
}

void UYardCombatComponent::UpdateSpeed()
{
	Fighter->GetCharacterMovement()->MaxWalkSpeed = Fighter->bSanta && Mode && !Mode->bFoundation ?
		WalkSpeed(Mode->Hero) : Fighter->Speed * SlowFactor;
}

void UYardCombatComponent::EndSprint()
{
	bFast = false;
	UpdateSpeed();
}

void UYardCombatComponent::EndSlow()
{
	SlowFactor = 1.f;
	UpdateSpeed();
}

#define LOCTEXT_NAMESPACE "YardSkills"

bool UYardCombatComponent::Use(EYardSkill Skill,FVector Point,AActor* TargetActorIn)
{
	using S = EYardSkill;
	auto& Hero = Mode->Hero;
	const double Now = GetWorld()->GetTimeSeconds();
	if (Mode->bFinished || Mode->bFoundation || !Fighter->bSanta || Fighter->Health<=0) return false;
	if (Skill == S::Empty || !Hero.Active(Skill))
	{
		Mode->Refuse(LOCTEXT("Empty","Ячейка пуста"));
		return false;
	}
	if (Hero.Ready[uint8(Skill)] > Now || (Skill == S::Dash && DashRemaining()>0))
	{
		Mode->Refuse(LOCTEXT("Wait","Умение восстанавливается"));
		return false;
	}
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
	if (Skill >= S::Test1)
	{
		Hero.Ready[uint8(Skill)] = Now+2;
		Mode->Refuse(FText::Format(LOCTEXT("Test","Проверка {0}"),uint8(Skill)-uint8(S::Test1)+1));
		return true;
	}
#endif
	if (Skill == S::Heavy)
	{
		auto* Part = Cast<AYardStructure>(TargetActorIn);
		if (!Part || !IsYardBuilding(Part->Kind) || !DamageAgainst(Part) || !InReach(Part))
		{
			Mode->Refuse(LOCTEXT("Target","Нужно доступное здание в пределах удара"));
			return false;
		}
	}
	if (Skill == S::Dash && (Point-Fighter->GetActorLocation()).GetSafeNormal2D().IsNearlyZero())
	{
		Mode->Refuse(LOCTEXT("Direction","Укажите направление"));
		return false;
	}
	if (Clock.IsWindingUp())
	{
		Defer({EOrder::Skill,Mode->bArena,Point,TargetActorIn,EYardMove::Point,Skill});
		return true;
	}
	if (Skill == S::Dash) return Dash(Point);
	if (Skill != S::Heavy && Skill != S::Nova) return false;
	const bool Heavy = Skill == S::Heavy;
	Fighter->StopOrder();
	FYardAttack Action = Strike;
	Action.Windup = Heavy ? HeavyWindup : NovaWindup;
	Action.ContactFraction = 1.f;
	Clock = {};
	verify(Clock.Start(Now,Action));
	Casting = Skill;
	TargetActor = Heavy ? TargetActorIn : nullptr;
	if (Heavy) Fighter->SetActorRotation((TargetActorIn->GetActorLocation()-Fighter->GetActorLocation()).GetSafeNormal2D().Rotation());
	Fighter->ShowWindup(Action.Windup);
	Hero.Ready[uint8(Skill)] = Now+(Heavy ? HeavyCooldown : NovaCooldown);
	SetComponentTickEnabled(true);
	Mode->Changed();
	return true;
}

void UYardCombatComponent::ContactSkill(AActor* TargetIn)
{
	const auto Kind = Casting;
	Casting = EYardSkill::Empty;
	Fighter->ShowContact();
	TargetActor.Reset();
	SetComponentTickEnabled(Deferred.IsSet());
	if (Kind == EYardSkill::Heavy)
	{
		const int32 Damage = DamageAgainst(TargetIn);
		if (Damage && InReach(TargetIn)) ResolveContact(TargetIn,Damage+Mode->Hero.Settings.HeavyDamage);
	}
	else
	{
		// Снимок целей до первого урона исключает попадание по следующей волне.
		TArray<TWeakObjectPtr<AYardCharacter>> Victims;
		const FVector Origin = Fighter->GetActorLocation();
		for (TActorIterator<AYardCharacter> It(GetWorld()); It; ++It)
		{
			if (*It==Fighter || !DamageAgainst(*It) || FVector::Dist2D(Origin,It->GetActorLocation())>NovaRadius) continue;
			FCollisionQueryParams Query(SCENE_QUERY_STAT(YardArea),false,Fighter.Get());
			Query.AddIgnoredActor(*It);
			if (!GetWorld()->LineTraceTestByChannel(Origin,It->GetActorLocation(),ECC_Camera,Query)) Victims.Add(*It);
		}
		for (auto& Victim : Victims)
			if (Victim.IsValid() && DamageAgainst(Victim.Get())) Victim->Hurt(Strike.CharacterDamage,Fighter.Get());
	}
	if (Deferred) ExecuteDeferred();
	Mode->Changed();
}

#undef LOCTEXT_NAMESPACE
