#include "YardCharacter.h"
#include "ProfilingDebugging/CsvProfiler.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "YardBuildComponent.h"
#include "YardCombatComponent.h"
#include "YardMode.h"
#include "YardStructure.h"

#define LOCTEXT_NAMESPACE "YardCharacter"

AYardCharacter::AYardCharacter()
{
	Build = CreateDefaultSubobject<UYardBuildComponent>(TEXT("Build"));
	Combat = CreateDefaultSubobject<UYardCombatComponent>(TEXT("Combat"));
	GetCameraBoom()->TargetArmLength = 1600;
	GetCameraBoom()->SetRelativeRotation(FRotator(-65, 0, 0));
	GetCapsuleComponent()->InitCapsuleSize(35, 96);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-96), FRotator(0,-90,0));
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();
	GetCharacterMovement()->bConstrainToPlane = false;
	GetCharacterMovement()->bSnapToPlaneAtStart = false;
	GetCharacterMovement()->bUseRVOAvoidance = true;
	GetCharacterMovement()->AvoidanceConsiderationRadius = 160;
}

void AYardCharacter::Prepare(bool bIsSanta)
{
	bSanta = bIsSanta;
	Health = MaxHealth;
	GetCharacterMovement()->MaxWalkSpeed = Speed;
	USkeletalMesh* Model = LoadObject<USkeletalMesh>(nullptr,bSanta ?
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple") :
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	GetMesh()->SetSkeletalMesh(Model);
	GetMesh()->SetAnimInstanceClass(LoadClass<UAnimInstance>(nullptr,
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")));
	PrepareAnimations();
	UMaterialInterface* Tint = LoadObject<UMaterialInterface>(nullptr,bSanta ?
		TEXT("/Game/Courtyard/MI_Wine.MI_Wine") : Settlement!=INDEX_NONE ? TEXT("/Game/Courtyard/MI_Gold.MI_Gold") : TEXT("/Game/Courtyard/MI_Mint.MI_Mint"));
	RoleTint = Tint;
	FlashTint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Courtyard/MI_Snow.MI_Snow"));
	auto* Hat = NewObject<UStaticMeshComponent>(this);
	Hat->SetupAttachment(GetMesh(), TEXT("head"));
	Hat->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
	Hat->SetRelativeLocation(FVector(14,0,0));
	Hat->SetRelativeScale3D(FVector(.31,.31,.31));
	Hat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Hat->SetCanEverAffectNavigation(false);
	Hat->SetMaterial(0, Tint);
	Hat->RegisterComponent();
	if (bSanta && !GetWorld()->GetAuthGameMode<AYardMode>()->bFoundation) Hat->SetVisibility(false);
	// Плоский цветной диск читается даже при частичном перекрытии домов.
	Disk = NewObject<UStaticMeshComponent>(this);
	Disk->SetupAttachment(GetRootComponent());
	Disk->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	Disk->SetRelativeLocation(FVector(0,0,DiskOffset));
	Disk->SetRelativeScale3D(FVector(DiskRadius/50.,DiskRadius/50.,.015));
	Disk->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Disk->SetCanEverAffectNavigation(false);
	Disk->SetMaterial(0, Tint);
	if (!GetWorld()->GetAuthGameMode<AYardMode>()->bFoundation)
		Disk->SetAbsolute(false,true,false);
	Disk->RegisterComponent();
}

FTransform AYardCharacter::DiskPlane() const
{
	return FTransform(Disk->GetComponentQuat(),Disk->GetComponentLocation());
}

void AYardCharacter::AlignDisk(const FYardTerrain& Terrain)
{
	if (!Disk || !Health) return;
	const auto Plane = Terrain.DiskPlane(GetActorLocation()+FVector(0,0,DiskOffset),
		Disk->GetRelativeScale3D().X*50.);
	if (!DiskPlane().Equals(Plane,.01))
		Disk->SetWorldLocationAndRotation(Plane.GetLocation(),Plane.GetRotation());
}

void AYardCharacter::Hurt(int32 Damage, const AActor* SourceActor)
{
	AYardMode* Mode = GetWorld()->GetAuthGameMode<AYardMode>();
	if (!Mode || Mode->bFinished || Health <= 0 || Damage <= 0)
	{
		return;
	}
	Health = FMath::Max(0, Health - Damage);
	if (!Health)
	{
		Wood = Metal = 0;
		Mode->Eliminated(this,SourceActor);
	}
	else
	{
		HitReaction = 1.f;
	}
	Mode->Changed();
}

bool AYardCharacter::NavigationPending() const
{
	return GetWorld()->GetAuthGameMode<AYardMode>()->NavigationPending();
}

UNavigationPath* AYardCharacter::FindRoute(FVector Position) const
{
	UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
	FNavLocation End;
	if (!Nav || !Nav->ProjectPointToNavigation(Position, End, FVector(45,45,150)) ||
		FVector::Dist2D(End.Location, Position) > 48)
	{
		return nullptr;
	}
	CSV_CUSTOM_STAT_GLOBAL(YardPathQueries,1,ECsvCustomStatOp::Accumulate);
	auto* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(),
		GetNavAgentLocation(), End.Location, GetController());
	return Path && Path->IsValid() && !Path->IsPartial() ? Path : nullptr;
}

bool AYardCharacter::CanRoute(FVector Position) const
{
	return FindRoute(Position) != nullptr;
}

static bool FindApproach(UWorld* World, const AYardCharacter* Unit, FVector Here, FVector Target, float Range,
	FVector& OutPosition, AActor* Ignore, TFunctionRef<bool(FVector)> Reachable)
{
	const auto* Nav = UNavigationSystemV1::GetCurrent(World);
	if (!Nav)
	{
		return false;
	}
	const FVector Toward = (Here - Target).GetSafeNormal2D();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(YardApproach), false, Unit);
	if (Ignore)
	{
		Query.AddIgnoredActor(Ignore);
	}
	const auto& Ground = World->GetAuthGameMode<AYardMode>()->Construction.Terrain;
	Target.Z = Ground.Height(Target)+98;
	// Сначала ближайшая сторона, затем обе дуги. Достаточна первая доступная позиция контакта.
	for (int32 Step = 0; Step < 16; ++Step)
	{
		const double Angle = (Step % 2 ? 1 : -1) * ((Step+1)/2) * 22.5;
		const FVector Point = Ground.Ground(Target + Toward.RotateAngleAxis(Angle, FVector::UpVector) * (Range - 20));
		FNavLocation Candidate;
		if (!Nav->ProjectPointToNavigation(Point,Candidate,FVector(48,48,150)) ||
			FVector::Dist2D(Candidate.Location,Target) > Range - 8)
		{
			continue;
		}
		FVector Feet = Candidate.Location;
		Feet.Z = Ground.Height(Feet)+98;
		if ((!Unit || Unit->bSanta || Unit->bWorker || Unit->bHostile) && World->LineTraceTestByChannel(Feet, Target, ECC_Camera, Query))
		{
			continue;
		}
		OutPosition = Candidate.Location;
		if (Reachable(OutPosition))
		{
			return true;
		}
	}
	return false;
}

bool AYardCharacter::CanReachSource(FVector From, AYardStructure& Target)
{
	UWorld* World = Target.GetWorld();
	const FVector Here = From + FVector(0,0,100);
	const FVector Center = Target.GetActorLocation();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(YardExitContact),false,&Target);
	if (FVector::Dist2D(From,Center)<=GatherRadius && !World->LineTraceTestByChannel(
		Here,Center+FVector(0,0,100),ECC_Camera,Query)) return true;

	FVector Goal;
	return FindApproach(World,nullptr,Here,Center,GatherRadius,Goal,&Target,[&](FVector Point)
	{
		CSV_CUSTOM_STAT_GLOBAL(YardPathQueries,1,ECsvCustomStatOp::Accumulate);
		auto* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World,From,Point);
		return Path && Path->IsValid() && !Path->IsPartial();
	});
}

bool AYardCharacter::Approach(FVector Target, float Range, FVector& OutPosition, AActor* Ignore) const
{
	return FindApproach(GetWorld(),this,GetActorLocation(),Target,Range,OutPosition,Ignore,
		[this](FVector Point){ return CanRoute(Point); });
}

static float WorkClearance(const AYardCharacter& Unit)
{
	return 2*Unit.GetCapsuleComponent()->GetScaledCapsuleRadius()+8;
}

bool AYardCharacter::BlocksDelivery(FVector Point, const AYardStructure& Target) const
{
	const auto* HQ = GetWorld()->GetAuthGameMode<AYardMode>()->Headquarters();
	const FVector Center = Target.GetActorLocation();
	Point.Z = Center.Z;
	return HQ && FMath::PointDistToSegment(Point,Center,HQ->GetActorLocation())<
		WorkClearance(*this)+(Target.Kind==EYardKind::Scrap ? GetCapsuleComponent()->GetScaledCapsuleRadius() : 0);
}

bool AYardCharacter::GatherApproach(AYardStructure& Target, FVector& Goal) const
{
	const auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
	const FVector Center = Target.GetActorLocation();
	const bool Pickup = Target.IsSource();
	const double Gap = WorkClearance(*this);
	TArray<FVector,TInlineAllocator<8>> Taken;
	for (const auto& Item : Mode.Fighters)
	{
		const auto* Other = Item.Get();
		if (!Other || Other==this) continue;
		if (Other->WorkSpot && (Other->HasLoad() ? Other->Delivery : Other->Source).Get()==&Target)
			Taken.Add(*Other->WorkSpot);
		else if (Metal || FVector::Dist2D(Center,Other->GetActorLocation())<GatherRadius+Gap)
			Taken.Add(Other->GetActorLocation());
	}
	if (!Pickup && Mode.Survivor && FVector::Dist2D(Center,Mode.Survivor->GetActorLocation())<GatherRadius+Gap)
		Taken.Add(Mode.Survivor->GetActorLocation());
	const FVector Here = GetActorLocation();
	// Recast не учитывает капсулу строителя. При тесном выходе обойти его по дуге.
	if (Pickup && Mode.Survivor && !Mode.Survivor->IsRouting())
	{
		FVector Builder = Mode.Survivor->GetActorLocation();
		Builder.Z = Here.Z;
		const FVector Delta = Here - Builder;
		if (Delta.Size() < 1.6*Gap && FVector::DotProduct(Center-Here,Delta)<0 &&
			FMath::PointDistToSegment(Builder,Here,FVector(Center.X,Center.Y,Here.Z)) < Gap &&
			Approach(Center,GatherRadius,Goal,&Target))
		{
			const FVector TowardHQ = Mode.Headquarters()->GetActorLocation()-Builder;
			const double Turn = FVector::CrossProduct(Delta,TowardHQ).Z > 0 ? -60. : 60.;
			for (double Angle : {Turn,-Turn})
			{
				const FVector Side = Mode.Construction.Terrain.Ground(Builder +
					Delta.GetSafeNormal().RotateAngleAxis(Angle,FVector::UpVector)*2*Gap);
				if (!CanRoute(Side)) continue;
				Goal = Side;
				return true;
			}
		}
	}
	if (Taken.IsEmpty()) return Approach(Center,GatherRadius,Goal,&Target);

	// Развести соседей и оставить прямой проход для несущего груз.
	auto FreeApproach = [&](FVector Point)
	{
		if (Pickup && BlocksDelivery(Point,Target)) return false;
		const FVector End(Point.X,Point.Y,Here.Z);
		for (FVector Spot : Taken)
		{
			if (FVector::Dist2D(Point,Spot)<Gap) return false;
			Spot.Z = Here.Z;
			if (!Pickup && FMath::PointDistToSegment(Spot,Here,End)<FMath::Min(Gap,FVector::Dist2D(Here,Spot))) return false;
		}
		return CanRoute(Point);
	};
	// В очереди за металлом соседние капсулы могут закрыть выход уже
	// на первом шаге. Recast видит за ними свободный прямой путь к штабу.
	if (!Pickup && Metal && Source.IsValid() && FVector::Dist2D(Here,Source->GetActorLocation())<GatherRadius+Gap &&
		FVector::Dist2D(Here,Center)>GatherRadius+Gap)
	{
		const auto Toward = (Center-Here).GetSafeNormal2D();
		const auto Body = FCollisionShape::MakeSphere(GetCapsuleComponent()->GetScaledCapsuleRadius()*.95);
		FCollisionQueryParams Query(SCENE_QUERY_STAT(YardLeaveQueue),false,this);
		auto Open = [&](FVector Step)
		{
			return !GetWorld()->SweepTestByChannel(Here,Here+Step,FQuat::Identity,ECC_Pawn,Body,Query);
		};
		if (!Open(Toward*Gap))
		{
			for (int Angle : {15,-15,30,-30,45,-45,60,-60,75,-75})
			{
				const FVector Step = Toward.RotateAngleAxis(Angle,FVector::UpVector)*Gap*1.5;
				const FVector Side = Mode.Construction.Terrain.Ground(Here+Step);
				if (!Open(Step) || !CanRoute(Side)) continue;
				FVector Check;
				if (!Approach(Center,GatherRadius,Check,&Target)) return false;
				Goal = Side;
				return true;
			}
		}
	}
	if (!Pickup && Wood && FVector::Dist2D(Here,Center)<GatherRadius+4*Gap)
	{
		// Последнюю доставку могут перекрыть уже остановившиеся рабочие. У Recast
		// их нет. Ищем просвет по внешней дуге, включая выход из угла у скалы.
		const FVector Radial = (Here-Center).GetSafeNormal2D();
		FCollisionQueryParams Query(SCENE_QUERY_STAT(YardQueueDetour),false,this);
		const auto Body = FCollisionShape::MakeSphere(GetCapsuleComponent()->GetScaledCapsuleRadius()*.95);
		auto Clear = [&](FVector A, FVector B)
		{
			A.Z = Mode.Construction.Terrain.Height(A)+98;
			B.Z = Mode.Construction.Terrain.Height(B)+98;
			return !GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Body,Query);
		};
		TArray<FVector,TInlineAllocator<16>> Ports;
		if (FindApproach(GetWorld(),this,Here,Center,GatherRadius,Goal,&Target,[&](FVector Point)
		{
			for (FVector Spot : Taken)
				if (FVector::Dist2D(Point,Spot)<Gap) return false;
			Ports.Add(Point);
			return Clear(Here,Point) && CanRoute(Point);
		})) return true;
		// От рабочего идём по дуге до свободного сектора. Ближняя
		// видимая часть дуги и будет следующим промежуточным пунктом.
		double Best = DBL_MAX;
		for (int Sign : {1,-1})
		{
			FVector Prev = Here;
			FVector First = Here;
			double Length = 0;
			for (int I=0; I<19; ++I)
			{
				const auto Out = Radial.RotateAngleAxis(Sign*I*15.,FVector::UpVector);
				const auto Side = Mode.Construction.Terrain.Ground(Center+Out*(GatherRadius+2.6*Gap));
				if (!Clear(Prev,Side)) break;
				Length += FVector::Dist2D(Prev,Side);
				Prev = Side;
				if (Length>=Best || Ports.IsEmpty()) break;
				if (Clear(Here,Side)) First = Side;
				if (FVector::Dist2D(Here,First)<Gap*.6) continue;
				for (FVector Port : Ports)
				{
					const double Cost = Length+FVector::Dist2D(Side,Port);
					if (Cost<Best && Clear(Side,Port) && CanRoute(First))
					{
						Best = Cost;
						Goal = First;
					}
				}
			}
		}
		if (Best<DBL_MAX)
		{
			// Промежуточная точка сама по себе не подтверждает путь до штаба.
			FVector Check;
			return Approach(Center,GatherRadius,Check,&Target);
		}
	}
	if (FindApproach(GetWorld(),this,Here,Center,GatherRadius,Goal,&Target,FreeApproach)) return true;

	// Занятость соседями не означает, что сама цель недоступна.
	if (!Approach(Center,GatherRadius,Goal,&Target)) return false;
	if (Target.Kind==EYardKind::Scrap && !Target.Resource.Left)
	{
		// Внутренние места заняты. Для ожидания подойдёт и внешний ряд.
		FVector Side;
		if (FindApproach(GetWorld(),this,Here,Center,GatherRadius+Gap,Side,&Target,FreeApproach)) Goal = Side;
	}
	else if (!Pickup && Metal && FVector::Dist2D(Here,Center)<GatherRadius+2*Gap)
	{
		// Для очереди за металлом сохраняем короткий обход с последующей сменой носильщика.
		// Подойти с открытой стороны по внешней дуге, затем повторить обычное сближение.
		FVector Side;
		if (FindApproach(GetWorld(),this,Here,Center,GatherRadius+3*Gap,Side,&Target,[&](FVector Point)
		{
			return FVector::Dist2D(Here,Point)>Gap && FreeApproach(Point);
		})) Goal = Side;
	}
	else if (Metal)
	{
		// Выйти между ожидающими в сторону штаба, если они закрывают прямой путь.
		const FVector Toward = (Center-Here).GetSafeNormal2D();
		for (int Angle : {30,-30,60,-60})
		{
			const FVector Side = Here + Toward.RotateAngleAxis(Angle,FVector::UpVector)*Gap*1.5;
			if (FreeApproach(Side))
			{
				Goal = Side;
				break;
			}
		}
	}
	return true;
}

bool AYardCharacter::IsRouting() const
{
	auto* AI = Cast<AAIController>(GetController());
	return AI && AI->GetMoveStatus() != EPathFollowingStatus::Idle;
}

static constexpr float ArrivalTolerance = 6.f;

bool AYardCharacter::RouteTo(FVector Position)
{
	CSV_CUSTOM_STAT_GLOBAL(YardRoutes, 1, ECsvCustomStatOp::Accumulate);
	auto* AI = Cast<AAIController>(GetController());
	return AI && AI->MoveToLocation(Position, ArrivalTolerance, false, true, true, false, nullptr, false)
		!= EPathFollowingRequestResult::Failed;
}

void AYardCharacter::StopRoute()
{
	if (auto* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
	bTravelling = bEntering = false;
}

void AYardCharacter::StopOrder()
{
	if (bSanta)
	{
		if (auto* Mode = GetWorld()->GetAuthGameMode<AYardMode>()) Mode->Pickup.Reset();
	}
	bWaitingMetal = bHolding = bNoPath = false;
	Source.Reset();
	WorkSpot.Reset();
	DeliveryCheck = 0;
	Delivery.Reset();
	if (ChopAt) StopWork();
	ChopAt = 0;
	StopRoute();
	Build->Cancel();
	Combat->Cancel();
	if (Pose == EYardPose::Contact || Pose == EYardPose::Returning)
	{
		ResumeLocomotion();
	}
}

bool AYardCharacter::Move(FVector Position, EYardMove Kind)
{
	const bool bWaitForNav = bSanta && NavigationPending();
	UNavigationPath* Path = bWaitForNav ? nullptr : FindRoute(Position);
	if (!bWaitForNav && !Path)
	{
		GetWorld()->GetAuthGameMode<AYardMode>()->Refuse(LOCTEXT("Blocked","Путь перекрыт"));
		return false;
	}
	const bool bFollow = bSanta && Kind == EYardMove::Follow;
	if (bWaitForNav || (bSanta && Combat->IsWindingUp()) || (bFollow && Combat->HasDeferredOrder()))
	{
		Combat->DeferMove(Position, Kind);
		return true;
	}
	if (bFollow && bTravelling && !bEntering && !Combat->IsAttacking())
	{
		// Передаём уже проверенный путь. RequestMove меняет его без остановки и повторного поиска.
		auto* AI = Cast<AAIController>(GetController());
		Path->EnableRecalculationOnInvalidation(ENavigationOptionFlag::Enable);
		FAIMoveRequest Request(Path->PathPoints.Last());
		Request.SetAcceptanceRadius(ArrivalTolerance).SetReachTestIncludesAgentRadius(false).SetAllowPartialPath(false);
		CSV_CUSTOM_STAT_GLOBAL(YardRoutes, 1, ECsvCustomStatOp::Accumulate);
		if (!AI || !AI->RequestMove(Request, Path->GetPath()).IsValid())
		{
			return false;
		}
		Destination = Position;
		return true;
	}
	StopOrder();
	Destination = Position;
	bEntering = Kind == EYardMove::Enter;
	bTravelling = RouteTo(Position);
	return bTravelling;
}

void AYardCharacter::Repath()
{
	if (bTravelling)
	{
		if (!CanRoute(Destination) || !RouteTo(Destination))
		{
			StopRoute();
			GetWorld()->GetAuthGameMode<AYardMode>()->Refuse(LOCTEXT("Blocked","Путь перекрыт"));
		}
	}
}

void AYardCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AnimateReaction(DeltaSeconds);
	if (bSoldier && Health > 0 && !bTravelling && !IsRouting() && !Combat->IsAttacking())
	{
		auto& Mode = *GetWorld()->GetAuthGameMode<AYardMode>();
		if (!Mode.bFinished && !Mode.bArena && Mode.Santa->Health > 0 &&
			FVector::DistSquared2D(GetActorLocation(),Mode.Santa->GetActorLocation()) <= FMath::Square(Combat->Throw.Range))
		{
			Combat->Defend(Mode.Santa);
		}
	}
	if (bTravelling && !NavigationPending() && !IsRouting())
	{
		bTravelling = false;
		// Положение после остановки проверяет сам режим по тому же правилу, что и клик.
		if (bEntering)
		{
			GetWorld()->GetAuthGameMode<AYardMode>()->EnterArena();
		}
		bEntering = false;
	}
}

#undef LOCTEXT_NAMESPACE





