#include "YardMode.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

static TAutoConsoleVariable<int32> CVarFoundation(TEXT("Yard.Foundation"), 0,
	TEXT("1 — первый двор при следующем запуске PIE, 0 — база и герой"));

#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#if WITH_EDITOR
#include "Editor.h"
#endif
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Sound/SoundBase.h"
#include "YardBuildComponent.h"
#include "YardCharacter.h"
#include "YardCombatComponent.h"
#include "YardController.h"
#include "YardStructure.h"
#include "YardSnowball.h"
#include "YardBuildVisual.h"
#include "Components/StaticMeshComponent.h"

#define LOCTEXT_NAMESPACE "YardMode"

namespace YardPlacement
{
	const FVector SpawnOffset(0, 0, 100);
	constexpr int32 Directions = 12;
	constexpr double ProtectedClearance = 50;
}

AYardMode::AYardMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AYardController::StaticClass();
	CharacterType = AYardCharacter::StaticClass();
	StructureType = AYardStructure::StaticClass();
}

void AYardMode::StartPlay()
{
	Super::StartPlay();
	Run.Settings = Progression;
	Hero.Settings = HeroSettings;
	Hero.Settings.Thresholds.Sort();
	// Параметр процесса включает первый двор безусловно. Сброс PIE сохраняет выбор мира.
	const bool FirstPIE = UGameplayStatics::HasOption(OptionsString,TEXT("YardRun")) ?
		UGameplayStatics::GetIntOption(OptionsString,TEXT("YardRun"),2) == 1 :
		CVarFoundation.GetValueOnGameThread() == 1;
	bFoundation = FParse::Param(FCommandLine::Get(),TEXT("YardFoundation")) ||
		(GetWorld()->WorldType == EWorldType::PIE && FirstPIE);
	Stock = bFoundation ? FYardFunds{Construction.StartingMaterials,0,0} : StartingFunds;
	UWorld* World = GetWorld();
	Survivor = World->SpawnActor<AYardCharacter>(CharacterType, SurvivorSpawn + YardPlacement::SpawnOffset, FRotator::ZeroRotator);
	Santa = World->SpawnActor<AYardCharacter>(CharacterType, Spawn + YardPlacement::SpawnOffset, FRotator::ZeroRotator);
	Survivor->Prepare(false);
	Santa->Prepare(true);
	if (!bFoundation) Wardrobe.Dress(*Santa,Hero);
	// Первую активацию Niagara выполняем при загрузке. Компонент скрыт и удаляется до первого кадра.
	const double LoadStart = FPlatformTime::Seconds();
	for (UNiagaraSystem* Effect : { Survivor->Combat->Throw.ImpactEffect.Get(), Santa->Combat->Strike.ImpactEffect.Get() })
	{
		if (!Effect)
		{
			continue;
		}
		// Без автоудаления и автозапуска. Проверка видимости до создания здесь не нужна.
		if (auto* Warmup = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, SurvivorSpawn,
			FRotator::ZeroRotator, FVector::OneVector, false, false, ENCPoolMethod::None, false))
		{
			Warmup->SetHiddenInGame(true);
			Warmup->Activate();
			Warmup->DeactivateImmediate();
			Warmup->DestroyComponent();
		}
	}
	UE_LOG(LogTemp, Verbose, TEXT("YardLoadEffects %.4f ms"), 1000. * (FPlatformTime::Seconds() - LoadStart));
	Speaker = World->SpawnActor<AYardStructure>(StructureType, SpeakerLocation, FRotator::ZeroRotator);
	Speaker->Setup(EYardKind::Speaker,true);
	if (Song)
	{
		Music = UGameplayStatics::SpawnSound2D(this, Song, .4f);
	}
	if (bFoundation) ResetBarrier();
	else
	{
		ExpandCourtyard();
		Populate();
		StartCity();
		OpenSettlements();
		FWorldDelegates::OnWorldPostActorTick.AddUObject(this,&ThisClass::OnStep);
		YardVisual::Block(*Survivor,nullptr,TotemPoint+FVector(0,0,2),FVector(130,130,4),YardVisual::Wine);
	}
	// После перезагрузки через OpenLevel PIE может сохранить только часть тайлов навигации.
	if (auto* Nav = UNavigationSystemV1::GetCurrent(World))
	{
		Nav->AddDirtyArea(FBox(YardNavMin,YardNavMax), ENavigationDirtyFlag::All, TEXT("YardStart"));
		Nav->AddDirtyArea(FBox(ArenaNavMin,ArenaNavMax), ENavigationDirtyFlag::All, TEXT("ArenaStart"));
	}
	if (auto* PC = Cast<AYardController>(World->GetFirstPlayerController()))
	{
		PC->Connect(this);
	}
	// У нового окна PIE размер появляется после его создания в Slate.
	if (World->WorldType == EWorldType::PIE)
	{
		World->GetTimerManager().SetTimerForNextTick(this, &ThisClass::LogStart);
	}
	else
	{
		LogStart();
	}
}

bool AYardMode::CanBuild(const AYardCharacter* Unit) const
{
	return IsValid(Unit) && Unit->Health > 0 && !bFinished &&
		(Unit == Survivor || (!bFoundation && Unit->bWorker));
}

FYardFunds AYardMode::Cost(EYardKind Kind) const
{
	if (!bFoundation)
	{
		switch (Kind)
		{
		case EYardKind::Headquarters: return HeadquartersCost;
		case EYardKind::Generator:
		case EYardKind::Barracks:
		case EYardKind::Workshop: return FacilityCost;
		case EYardKind::Escape: return ExitCost;
		case EYardKind::IceTower: return {Construction.TowerPrice,0,1};
		default: break;
		}
	}
	return {Construction.Price(Kind),0,0};
}

FYardFunds AYardMode::Reserved() const
{
	FYardFunds Sum = Survivor->Build->Held();
	for (const auto& Item : Fighters)
	{
		if (Item.IsValid()) Sum = Sum + Item->Build->Held();
	}
	for (const auto& Facility : Facilities)
	{
		if (!Facility.IsValid()) continue;
		for (const auto& Job : Facility->Queue.Jobs) Sum = Sum + Job.Booking.Rest();
	}
	return Sum;
}

void AYardMode::LogStart()
{
	const UWorld* World = GetWorld();
	FVector2D Size = FVector2D::ZeroVector;
	if (const auto* Viewport = World->GetGameViewport())
	{
		Viewport->GetViewportSize(Size);
	}
	UE_LOG(LogTemp, Display, TEXT("YardStart WorldType=%s Level=%s Mode=%s IsTestPIE=%d Viewport=%.0fx%.0f"),
		LexToString(World->WorldType), *World->GetMapName(), *GetClass()->GetName(), IsTestPIE(), Size.X, Size.Y);
}

void AYardMode::NavigationChanged()
{
	// Регистрация грязного участка отложена до очередного обновления NavigationSystem.
	NavWaitUntil = GetWorld()->GetTimeSeconds() + .15;
	bUpdateRoutes = true;
	bCheckExits = true;
}

bool AYardMode::NavigationPending() const
{
	return GetWorld()->GetTimeSeconds() < NavWaitUntil ||
		UNavigationSystemV1::IsNavigationBeingBuiltOrLocked(GetWorld());
}

bool AYardMode::IsProtected(FVector Point) const
{
	if (!bFoundation && FVector::Dist2D(Point,TotemPoint)<Construction.CellSize*.75) return true;
	for (const FVector& Pad : {Spawn, SpareSpawn, Entrance, Exit, SpareExit})
	{
		if (FMath::Max(FMath::Abs(Point.X-Pad.X), FMath::Abs(Point.Y-Pad.Y)) < Construction.CellSize * .5 + YardPlacement::ProtectedClearance)
		{
			return true;
		}
	}
	return false;
}

void AYardMode::Refuse(FText Reason)
{
	Notice = Reason;
	NoticeUntil = GetWorld()->GetTimeSeconds() + 2.5;
	Changed();
}

void AYardMode::Broken(AYardStructure* Target)
{
	if (Target == Activated.Get())
	{
		Activated.Reset();
		ActivationEnd = 0;
	}
	if (Target == Totem.Get())
	{
		bTotemLost = true;
		Totem.Reset();
	}
	if (Target == Speaker)
	{
		if (Music)
		{
			Music->Stop();
		}
		Speaker = nullptr;
		if (bFoundation) Run.SpeakerBroken();
		else Reward(EYardReward::Speaker,Target->GetActorLocation());
	}
	if (Target->Kind == EYardKind::Festival)
	{
		Reward(EYardReward::Festival,Target->GetActorLocation());
	}
	if (Target == Barrier)
	{
		Barrier = nullptr;
	}
	if (Collapse)
	{
		UGameplayStatics::PlaySound2D(this, Collapse);
	}
	Changed();
}

void AYardMode::Eliminated(AYardCharacter* Target, const AActor* SourceActor)
{
	const bool Personal = !bFoundation && SourceActor == Santa && Target != Santa;
	if (Personal)
	{
		Hero.Grant(Hero.Settings.KillXP,0);
		Santa->Combat->RequestContinuation();
	}
	Target->StopOrder();
	Target->Combat->ResetCombat();
	Target->ShowFall();
	Target->SetActorEnableCollision(false);
	Target->GetCharacterMovement()->DisableMovement();
	auto* PC = Cast<AYardController>(GetWorld()->GetFirstPlayerController());
	if (Target->bHostile)
	{
		if (Target->bWave && Wave.Remove(Target))
		{
			if (Personal) ++Hero.Pending;
			if (Wave.IsEmpty())
			{
				if (WaveNumber == 1 && GetWorld()->GetTimeSeconds() < Run.FinishAt) StartWave(2);
				else EndAttempt(WaveNumber == 2);
			}
		}
		else if (Personal && Target->Settlement!=INDEX_NONE)
		{
			auto& Place = Settlements[Target->Settlement];
			if (++Place.Kills==Place.Population && Hero.Claim(Place.Reward))
				Refuse(FText::Format(LOCTEXT("Settled","{0}   ·   Задание выполнено   +{1} зол."),Place.Name,Hero.Settings.SettlementGold));
		}
		else if (Personal && Target == Guard.Get())
		{
			Reward(EYardReward::Guard,Target->GetActorLocation());
		}
		Target->SetLifeSpan(3.f);
		return;
	}
	if (Target == Santa)
	{
		if (bArena && !bFoundation) EndAttempt(false);
		bArena = false;
		Run.LoseSanta(GetWorld()->GetTimeSeconds());
		if (!bFoundation)
		{
			auto* Part = GetWorld()->SpawnActor<AYardStructure>(StructureType,TotemPoint,FRotator::ZeroRotator);
			Part->Setup(EYardKind::Totem,true);
			Totem = Part;
		}
		ForgetSanta();
		if (PC && PC->Active == Santa)
		{
			PC->Select(Survivor);
		}
		return;
	}
	if (Target != Survivor)
	{
		Fighters.Remove(Target);
		if (PC)
		{
			PC->ForgetUnit(Target);
		}
		return;
	}
	FinishRun(EYardResult::Santa);
}

void AYardMode::EndPlay(const EEndPlayReason::Type Reason)
{
	FWorldDelegates::OnWorldPostActorTick.RemoveAll(this);
	Super::EndPlay(Reason);
}

void AYardMode::ActivateExit()
{
	auto* PC = Cast<AYardController>(GetWorld()->GetFirstPlayerController());
	auto* Part = PC ? PC->SingleBuilding() : nullptr;
	if (bFoundation || bFinished || !Part || PC->Active != Survivor || Part->Kind!=EYardKind::Escape || !Part->bComplete) return;
	if (ActivationEnd)
	{
		Refuse(LOCTEXT("Already","Выход уже активируется"));
		return;
	}
	Activated = Part;
	ActivationEnd = GetWorld()->GetTimeSeconds()+ActivationSeconds;
	Changed();
}

void AYardMode::OnStep(UWorld* World, ELevelTick Type, float Delta)
{
	if (World != GetWorld() || bFinished || !Survivor) return;
	// После перемещения капсул поставить круги в плоскость дороги до отрисовки.
	Survivor->AlignDisk(Construction.Terrain);
	Santa->AlignDisk(Construction.Terrain);
	if (Guard.IsValid()) Guard->AlignDisk(Construction.Terrain);
	for (const auto& Unit : Fighters)
		if (Unit.IsValid()) Unit->AlignDisk(Construction.Terrain);
	const double Now = World->GetTimeSeconds();
	const auto Outcome = FYardRun::Resolve(!Survivor->Health,Activated.IsValid() && Now>=ActivationEnd,
		bTotemLost,Now,Run.RespawnAt);
	bTotemLost = false;
	if (Outcome!=EYardResult::Playing) FinishRun(Outcome);
	else Santa->Combat->ContinueAttack();
	if (Hero.RewardFrame == GFrameCounter) RewardUntil = Now+2.5;
	else if (RewardUntil && Now>=RewardUntil)
	{
		RewardUntil = 0;
		Hero.CombatXP = Hero.BonusXP = 0;
		Changed();
	}
}

void AYardMode::FinishRun(EYardResult Outcome)
{
	if (bFinished) return;
	bFinished = true;
	Result = Outcome;
	auto* PC = Cast<AYardController>(GetWorld()->GetFirstPlayerController());
	if (!bFoundation)
	{
		ActivationEnd = Run.RespawnAt = Run.FinishAt = 0;
		bArena = false;
		for (TActorIterator<AYardCharacter> It(GetWorld()); It; ++It)
		{
			It->StopOrder();
			It->Combat->ResetCombat();
			It->GetCharacterMovement()->DisableMovement();
		}
		for (TActorIterator<AYardSnowball> It(GetWorld()); It; ++It) It->Destroy();
	}
	GetWorldTimerManager().ClearTimer(ReturnTimer);
	ReturnHealth = 0;
	for (const auto& Item : Fighters)
	{
		if (auto* Fighter = Item.Get())
		{
			Fighter->StopOrder();
			Fighter->Combat->ResetCombat();
		}
	}
	Santa->StopOrder();
	Santa->Combat->ResetCombat();
	if (PC)
	{
		PC->CancelGesture();
	}
	for (TActorIterator<AYardStructure> It(GetWorld()); It; ++It)
	{
		It->Shutdown();
	}
	if (Music)
	{
		Music->Stop();
	}
	Changed();
}

void AYardMode::ResetBarrier()
{
	if (IsValid(Barrier))
	{
		Barrier->Destroy();
	}
	Barrier = GetWorld()->SpawnActor<AYardStructure>(StructureType,BarrierLocation,FRotator::ZeroRotator);
	Barrier->Setup(EYardKind::Barrier,true);
}

void AYardMode::EnterArena()
{
	if (!bFinished && !bArena && Santa->Health > 0 && IsAtEntrance(Santa->GetActorLocation()))
	{
		Santa->StopOrder();
		ForgetSanta();
		if (bFoundation) ResetBarrier();
		bArena = true;
		Run.Enter(GetWorld()->GetTimeSeconds());
		if (!bFoundation) StartWave(1);
		Santa->SetActorLocation(ArenaStart + YardPlacement::SpawnOffset,false,nullptr,ETeleportType::TeleportPhysics);
		if (auto* PC = Cast<AYardController>(GetWorld()->GetFirstPlayerController()))
		{
			PC->CenterSanta();
		}
		Changed();
	}
}

bool AYardMode::Available(FVector Point, const AYardCharacter& Unit, bool bPad) const
{
	const auto* Capsule = Unit.GetCapsuleComponent();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float Height = Capsule->GetScaledCapsuleHalfHeight();
	if (Point.X < YardNavMin.X + Radius || Point.X > YardNavMax.X - Radius ||
		Point.Y < YardNavMin.Y + Radius || Point.Y > YardNavMax.Y - Radius)
	{
		return false;
	}
	auto* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
	FNavLocation Projected;
	// Требуем навигацию в самой точке, без сдвига сквозь стену.
	if (!bPad && (!Nav || !Nav->ProjectPointToNavigation(Point, Projected, FVector(10,10,150)) ||
		FVector::Dist2D(Point, Projected.Location) > 1.))
	{
		return false;
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(YardPlacement), false, &Unit);
	return !GetWorld()->OverlapBlockingTestByChannel(Point + FVector(0,0,Height+(Construction.Terrain.IsRamp(Point) ? 5 : 2)), FQuat::Identity,
		ECC_Pawn, FCollisionShape::MakeCapsule(Radius, Height), Query);
}

bool AYardMode::FindNearby(FVector Center, const AYardCharacter& Unit, bool bCheckRoute, FVector& OutPosition) const
{
	Center.Z = Construction.Terrain.Height(Center);
	const double Step = 2 * Unit.GetCapsuleComponent()->GetScaledCapsuleRadius() + 10;
	// Сначала ближайшее кольцо. Для бойцов оставляем зазор до строителя.
	for (int32 Ring = bCheckRoute ? 2 : 1; Ring <= 3; ++Ring)
	{
		for (int32 I = 0; I < YardPlacement::Directions; ++I)
		{
			const double Angle = UE_TWO_PI * I / YardPlacement::Directions;
			const FVector Point = Construction.Terrain.Ground(Center + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0) * (Ring * Step));
			if (Available(Point, Unit) && (!bCheckRoute || Unit.CanRoute(Point)))
			{
				OutPosition = Point;
				return true;
			}
		}
	}
	return false;
}

bool AYardMode::CanAddFighter() const
{
	return Survivor && Survivor->Health > 0 && FYardRun::CanAddFighter(IsTestPIE(), bFinished, Fighters.Num());
}

AYardCharacter* AYardMode::AddFighter()
{
	if (!CanAddFighter())
	{
		return nullptr;
	}
	FVector Point;
	if (FindNearby(Survivor->GetActorLocation(), *Survivor, true, Point))
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
		if (auto* Unit = GetWorld()->SpawnActor<AYardCharacter>(CharacterType, Point + YardPlacement::SpawnOffset,
			FRotator::ZeroRotator, Params))
		{
			Unit->Prepare(false);
			Fighters.Add(Unit);
			Changed();
			return Unit;
		}
	}
	Refuse(LOCTEXT("NoSpace", "Нет свободного места рядом со строителем"));
	return nullptr;
}

void AYardMode::StartReturn(bool bRespawn)
{
	Santa->StopOrder();
	ForgetSanta();
	bReturningFromDeath = bRespawn;
	ReturnHealth = bRespawn ? Santa->MaxHealth : Santa->Health;
	TryReturn();
}

void AYardMode::TryReturn()
{
	if (bFinished || !IsWaitingForPlace())
	{
		return;
	}
	FVector Point = bReturningFromDeath ? Spawn : Exit;
	const FVector Spare = bReturningFromDeath ? SpareSpawn : SpareExit;
	if (!Available(Point, *Santa, true))
	{
		Point = Spare;
		if (!Available(Point, *Santa, true) && !FindNearby(Spare, *Santa, false, Point))
		{
			// До безопасного появления Клаус недоступен тем же командам и атакам, что при выбытии.
			Santa->Health = 0;
			Santa->SetActorEnableCollision(false);
			Santa->GetCharacterMovement()->DisableMovement();
			if (!bReturningFromDeath)
			{
				Santa->SetActorHiddenInGame(true);
			}
			auto* PC = Cast<AYardController>(GetWorld()->GetFirstPlayerController());
			if (PC && PC->Active == Santa)
			{
				PC->Select(Survivor);
			}
			GetWorldTimerManager().SetTimer(ReturnTimer, this, &AYardMode::TryReturn, RetrySeconds);
			Changed();
			return;
		}
	}
	Santa->SetActorLocation(Point + YardPlacement::SpawnOffset, false, nullptr, ETeleportType::TeleportPhysics);
	if (auto* PC = Cast<AYardController>(GetWorld()->GetFirstPlayerController()))
	{
		PC->CenterSanta();
	}
	if (bDropOnReturn)
	{
		Drop(EYardItem::Hammer,Point);
		bDropOnReturn = false;
	}
	Santa->Health = ReturnHealth;
	ReturnHealth = 0;
	Santa->SetActorHiddenInGame(false);
	Santa->SetActorEnableCollision(true);
	Santa->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (bReturningFromDeath)
	{
		Santa->ShowReturn();
	}
	Changed();
}

void AYardMode::ForgetSanta()
{
	if (!bFoundation)
	{
		for (TActorIterator<AYardSnowball> It(GetWorld()); It; ++It) It->Destroy();
	}
	// Отменяем даже при мгновенном возврате того же актора до следующего тика боя.
	if (auto* PC = Cast<AYardController>(GetWorld()->GetFirstPlayerController()))
	{
		PC->ForgetUnit(Santa);
	}
	for (TActorIterator<AYardCharacter> It(GetWorld()); It; ++It)
	{
		if (It->Combat->IsTargeting(Santa))
		{
			It->StopOrder();
		}
	}
}

bool AYardMode::IsTestPIE() const
{
#if WITH_EDITOR
	return bFoundation && GetWorld()->WorldType == EWorldType::PIE && GEditor && !GEditor->IsSimulatingInEditor() &&
		UGameplayStatics::GetCurrentLevelName(this, true) == TEXT("TestCourtyard");
#else
	return false;
#endif
}

bool AYardMode::CanRevive() const
{
	return Santa && Run.CanRevive(IsTestPIE(), bFinished, Santa->Health > 0);
}

void AYardMode::Revive()
{
	if (CanRevive())
	{
		Respawn(true);
	}
}

void AYardMode::Respawn(bool bEarly)
{
	if (!Run.TakeRespawn(GetWorld()->GetTimeSeconds(), bEarly))
	{
		return;
	}
	StartReturn(true);
}

void AYardMode::ChooseSiege()
{
	if (bFoundation && !bFinished && Santa->Health > 0 && Run.Choose())
	{
		Changed();
	}
}

void AYardMode::Tick(float DeltaSeconds)
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardModeTick);
	Super::Tick(DeltaSeconds);
	if (bFinished || !Santa)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (!bFoundation) TickEconomy(Now);
	if (!bFoundation && bCheckExits && !NavigationPending())
	{
		bCheckExits = false;
		for (auto& Facility : Facilities)
			if (Facility.IsValid() && Facility->IsRecruiter()) Facility->RefreshExit();
	}
	if (bUpdateRoutes && !NavigationPending())
	{
		bUpdateRoutes = false;
		Santa->Repath();
		Survivor->Repath();
		for (const auto& Item : Fighters)
		{
			if (auto* Fighter = Item.Get())
			{
				Fighter->Repath();
			}
		}
	}
	if (!bFoundation)
	{
		if (Pickup.IsValid() || Pickup.IsStale()) CheckPickup();
		if (bArena && Now >= Run.FinishAt) EndAttempt(false);
		if (Now >= NextHunt) Hunt(Now);
		TrackSettlement();
	}
	if (bFoundation && bArena)
	{
		const bool bReached = !IsValid(Barrier) && FVector::Dist2D(Santa->GetActorLocation(),Finish) < FinishRadius;
		if (bReached || Now >= Run.FinishAt)
		{
			bArena = false;
			const bool bSuccess = Run.Finish(Now,bReached);
			StartReturn(false);
			Refuse(bSuccess ? LOCTEXT("Win","Рубеж пройден") : LOCTEXT("Fail","Время вышло"));
		}
	}
	if (Run.CanRespawn(Now))
	{
		if (Totem.IsValid()) Totem->Destroy();
		Totem.Reset();
		Respawn(false);
	}
	if (!Notice.IsEmpty() && Now >= NoticeUntil)
	{
		Notice = FText::GetEmpty();
		Changed();
	}
}

#undef LOCTEXT_NAMESPACE

