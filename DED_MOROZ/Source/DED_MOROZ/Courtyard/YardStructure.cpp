#include "Engine/StaticMesh.h"
#include "YardStructure.h"

#include "YardBuildComponent.h"
#include "YardBuildVisual.h"
#include "YardCharacter.h"
#include "YardCombatComponent.h"
#include "YardMode.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "NavigationSystem.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "YardStructure"

namespace YardPalette
{
	constexpr auto Wood = TEXT("/Game/Courtyard/MI_Wood.MI_Wood");
	constexpr auto Base = TEXT("/Game/Courtyard/MI_Roof.MI_Roof");
	constexpr auto Gold = TEXT("/Game/Courtyard/MI_Gold.MI_Gold");
	constexpr auto Ice = YardVisual::Mint;
	constexpr auto Snow = TEXT("/Game/Courtyard/MI_Snow.MI_Snow");
}

AYardStructure::AYardStructure()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = CreateDefaultSubobject<UBoxComponent>(TEXT("Body"));
	Body->SetupAttachment(GetRootComponent());
	Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Body->SetGenerateOverlapEvents(false);
	Body->SetCanEverAffectNavigation(false);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Model = CreateDefaultSubobject<USceneComponent>(TEXT("Model"));
	Model->SetupAttachment(GetRootComponent());
}

void AYardStructure::Setup(EYardKind Type, bool bReady)
{
	Kind = Type;
	const bool bSpeaker = Kind == EYardKind::Speaker;
	const auto& Settings = GetWorld()->GetAuthGameMode<AYardMode>()->Construction;
	MaxHealth = Health = bSpeaker ? Settings.SpeakerHealth : Settings.MaxHealth;
	if (Kind == EYardKind::Totem) MaxHealth = Health = GetWorld()->GetAuthGameMode<AYardMode>()->Survivor->Combat->Throw.CharacterDamage*2;
	if (IsSource()) Resource.Left = Kind == EYardKind::Tree ? GetWorld()->GetAuthGameMode<AYardMode>()->TreeWood : 1;
	// Рубеж соответствует проёму арены. Только объекты стройки масштабируются по сетке двора.
	const double Radius = Kind == EYardKind::Loot ? 30 : (bSpeaker || IsSource()) ? 50 : Kind == EYardKind::Barrier ? 98 : Settings.HalfExtent();
	const double Z = Kind == EYardKind::Loot ? 24 : 90;
	Body->SetBoxExtent(FVector(Radius, Radius, Z));
	Body->SetRelativeLocation(FVector(0, 0, Z));
	MakeModel();
	if (!bSpeaker && Kind != EYardKind::Barrier)
	{
		const double Scale = Radius / 98.;
		Model->SetRelativeScale3D(FVector(Scale, Scale, 1));
	}
	if (bReady)
	{
		Complete();
	}
	else
	{
		Model->SetRelativeScale3D(Model->GetRelativeScale3D() * FVector(1, 1, FoundationHeight));
		ApplyCollision();
		UpdateLabel();
	}
}

void AYardStructure::MakeModel()
{
	using namespace YardPalette;
	auto Piece = [&](FVector At, FVector Size, const TCHAR* Color)
	{
		return YardVisual::Block(*this, Model, At, Size, Color);
	};

	if (Kind == EYardKind::Totem)
	{
		Piece({0,0,26},{128,128,52},Gold);
		Piece({0,0,120},{56,56,136},YardVisual::Wine);
		Piece({0,0,170},{134,52,48},YardVisual::Wine);
	}
	else if (Kind == EYardKind::Store)
	{
		Piece({0,0,45},{154,156,90},Wood);
		Piece({0,0,120},{32,32,68},Gold);
		Piece({0,0,172},{190,190,36},Ice);
	}
	else if (Kind == EYardKind::Loot)
	{
		Piece({0,0,20},{52,52,40},Gold);
		Piece({0,0,24},{14,54,48},Base);
	}
	else if (Kind == EYardKind::Festival)
	{
		Piece({0,0,24},{184,184,48},Base);
		Piece({0,0,96},{124,124,96},Gold);
		Piece({0,0,185},{74,74,74},Snow)->SetRelativeRotation(FRotator(45,0,45));
	}
	else if (Kind == EYardKind::Tree)
	{
		Piece({0,0,45},{28,28,90},Wood);
		auto* Cone = LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Courtyard/SM_FirLayer.SM_FirLayer"));
		for (int I=0; I<3; ++I)
		{
			const double W=173-34*I, H=113-13*I, Z=92+44*I;
			Piece({0,0,Z},{W,W,H},Ice)->SetStaticMesh(Cone);
			Piece({0,0,Z+19},{W*.8,W*.8,H*.82},Snow)->SetStaticMesh(Cone);
		}
	}
	else if (Kind == EYardKind::Scrap)
	{
		Piece({0,0,12},{100,100,24},Base);
		Piece({0,0,34},{80,24,20},Gold);
		Piece({0,0,52},{24,80,20},Ice);
	}
	else if (Kind == EYardKind::Speaker)
	{
		Piece({0, 0, 15}, {94, 94, 30}, Base);
		Piece({0, 0, 80}, {16, 16, 120}, Gold);
		Piece({0, 0, 145}, {78, 62, 54}, Wood);
		Piece({-30, 0, 145}, {28, 90, 75}, Gold);
		Piece({-45, 0, 145}, {6, 74, 58}, Base);
		Piece({-48, 0, 145}, {9, 28, 26}, Gold);
	}
	else
	{
		Model->SetRelativeRotation(FRotator(0,90*YardVisual::LocalTurns(Kind),0));
		const bool Direction = !GetWorld()->GetAuthGameMode<AYardMode>()->bFoundation && IsYardBuilding(Kind);
		for (const auto& Part : YardVisual::Building(Kind,Direction))
		{
			auto* Block = Piece(Part.At,Part.Size,Part.Color);
			Block->SetRelativeRotation(Part.Angle);
			if (Part.Detail==YardVisual::EDetail::Leaf) Leaf = Block;
			if (Part.Detail==YardVisual::EDetail::Band)
				Block->AttachToComponent(Leaf, FAttachmentTransformRules::KeepWorldTransform);
		}
	}
}

// Один набор деталей для готового здания, строительства и прозрачной модели.
YardVisual::FModel YardVisual::Building(EYardKind Kind, bool bDirection)
{
	using namespace YardPalette;
	FModel Result;
	auto Piece = [&](FVector At,FVector Size,const TCHAR* Color) -> FPiece&
	{
		auto& Block = Result.Add_GetRef(FPiece{At,Size,Color});
		if (Color==Base) Block.Detail = EDetail::Trim;
		return Block;
	};
	if (IsYardBuilding(Kind) && !IsYardFortification(Kind))
	{
		Piece({0,0,14}, {196,196,28}, Base);
		Piece({0,0,78}, {160,164,108}, Wood);
		Piece({-82,0,62}, {12,60,92}, Base);
		Piece({0,0,144}, {186,192,24}, Snow);
		Piece({0,0,161}, {156,162,12}, Kind == EYardKind::Escape ? Ice : Gold);
	}
	else if (Kind == EYardKind::Gate)
	{
		for (int Side : {-1, 1})
		{
			Piece({0, Side * 85., 92}, {52, 26, 184}, Base);
			Piece({0, Side * 85., 170}, {56, 30, 14}, Gold);
		}
		Piece({0, 0, 192}, {56, 196, 16}, Snow);
		Piece({0, 0, 87}, {32, 144, 174}, Wood).Detail = EDetail::Leaf;
		Piece({0, 0, 96}, {38, 144, 15}, Gold).Detail = EDetail::Band;
	}
	else if (Kind == EYardKind::Tower || Kind == EYardKind::IceTower)
	{
		const auto Light = Kind == EYardKind::IceTower ? Ice : Gold;
		Piece({0, 0, 16}, {188, 188, 32}, Base);
		Piece({0, 0, 78}, {122, 122, 104}, Wood);
		Piece({0, 0, 140}, {152, 152, 22}, Base);
		Piece({0, 0, 157}, {164, 164, 12}, Light);
		Piece({0, 0, 212}, {60, 60, 60}, Light).Angle = FRotator(35, 0, 45);
	}
	else
	{
		Piece({0, 0, 14}, {196, 196, 28}, Base);
		for (int i = 0; i < 3; ++i)
		{
			Piece({0, 0, 47. + i * 38}, {190, 190, 36}, Wood);
		}
		Piece({0, 0, 148}, {196, 196, 12}, Kind == EYardKind::Barrier ? Gold : Base);
		Piece({0, 0, 158}, {194, 194, 8}, Kind == EYardKind::Barrier ? Gold : Snow);
		if (Kind == EYardKind::Barrier)
		{
			for (int Side : {-1,1})
			{
				Piece({0, Side * 54., 164}, {190, 18, 5}, Base);
			}
		}
	}
	if (bDirection)
	{
		const bool Tower = Kind==EYardKind::Tower || Kind==EYardKind::IceTower;
		const bool Gate = Kind==EYardKind::Gate;
		const double Z = Tower ? 174 : Gate ? 205 : Kind==EYardKind::Wall ? 167 : 172;
		for (int Side : {-1,1})
		{
			auto& Arm = Piece({Gate ? -2. : -54.,Side*19.,Z},{Gate ? 48. : 59.,16,10},Base);
			Arm.Angle = FRotator(0,Side*45,0);
			Arm.Detail = EDetail::Chevron;
		}
	}
	return Result;
}

void AYardStructure::ApplyCollision()
{
	const bool bSolid = Kind != EYardKind::Loot && Kind != EYardKind::Totem && bComplete && !bOpen && Health > 0;
	const bool bWasSolid = Body->CanEverAffectNavigation();
	if (!bSolid)
	{
		Body->SetCanEverAffectNavigation(false);
	}
	// Створ остаётся целью клика, когда через него можно пройти и прострелить.
	Body->SetCollisionResponseToAllChannels(bSolid ? ECR_Block : ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	if (Kind == EYardKind::Totem) Body->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
	Body->SetCollisionEnabled(Health <= 0 ? ECollisionEnabled::NoCollision :
		bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::QueryOnly);
	if (bSolid != bWasSolid)
	{
		CSV_EVENT_GLOBAL(TEXT("YardNavigation %d"), int32(bSolid));
		Body->SetCanEverAffectNavigation(bSolid);
		FNavigationSystem::UpdateComponentData(*Body);
		GetWorld()->GetAuthGameMode<AYardMode>()->NavigationChanged();
	}
}

void AYardStructure::UpdateLabel()
{
	if (Label)
	{
		Label->DestroyComponent();
		Label = nullptr;
	}
	if (Health <= 0)
	{
		return;
	}
	const FText Durability = FText::AsNumber(Health);
	FText Caption = Durability;
	if (ActiveWork.Part)
	{
		Caption = FText::Format(ActiveWork.bRepair ? LOCTEXT("Repair", "Ремонт · {0}/{1}") :
			LOCTEXT("ActiveWork", "Стройка · {0}/{1}"), Durability, MaxHealth);
	}
	else if (!bComplete)
	{
		Caption = FText::Format(LOCTEXT("Work", "Стройка · {0}"), Durability);
	}
	else if (Kind == EYardKind::Totem)
	{
		Caption = FText::Format(LOCTEXT("Totem","Тотем · {0}"),Durability);
	}
	else if (Kind == EYardKind::Store)
	{
		Caption = LOCTEXT("Store","Лавка");
	}
	else if (Kind == EYardKind::Loot)
	{
		Caption = Loot == EYardItem::Heal ? LOCTEXT("Heal","Лечение") :
			Loot == EYardItem::Coat ? LOCTEXT("Coat","Куртка") : LOCTEXT("Hammer","Молот");
	}
	else if (Kind == EYardKind::Festival)
	{
		Caption = FText::Format(LOCTEXT("Festival","Башня · {0}"),Durability);
	}
	else if (IsSource())
	{
		Caption = FText::Format(Kind == EYardKind::Tree ? LOCTEXT("Tree","Дерево · {0}") :
			LOCTEXT("Metal","Металл · {0}"), Resource.Left);
	}
	else if (Kind == EYardKind::Speaker)
	{
		Caption = FText::Format(LOCTEXT("Music", "Музыка · {0}"), Durability);
	}
	else if (Kind == EYardKind::Barrier)
	{
		Caption = FText::Format(LOCTEXT("Barrier", "Рубеж · {0}"), Durability);
	}
	else if (Kind == EYardKind::Gate)
	{
		Caption = FText::Format(bOpen ? LOCTEXT("Open", "Открыто · {0}") : LOCTEXT("Closed", "Закрыто · {0}"), Durability);
	}
	else if (IsYardBuilding(Kind) && !IsYardFortification(Kind))
	{
		Caption = FText::Format(LOCTEXT("Facility", "{0} · {1}"), YardBuild::Name(Kind), Durability);
	}
	else if (Health == MaxHealth)
	{
		return;
	}
	if (IsRecruiter() && bSealed)
		Caption = FText::Format(LOCTEXT("Sealed","{0}\n{1}"),Caption,ExitStatus());
	const FLinearColor Accent = ActiveWork.bRepair ? FLinearColor(1.f,.72f,.24f) : FLinearColor(.26f,1.f,.78f);
	const bool PlayerBuilding = bComplete && IsYardBuilding(Kind) && !GetWorld()->GetAuthGameMode<AYardMode>()->bFoundation;
	const double Height = ActiveWork.Part ? 285 : PlayerBuilding ? (Kind==EYardKind::Gate ? 62 : 355) : Kind == EYardKind::Loot ? 68 :
		IsYardBuilding(Kind) && !IsYardFortification(Kind) && bComplete ? 288 : bComplete ? 225 : 84;
	Label = YardVisual::Label(*this, GetRootComponent(), FVector(0, 0, Height), Caption,
		bSealed ? FLinearColor(1,.52f,.19f) : ActiveWork.Part ? Accent : FLinearColor::White, ActiveWork.Part ? &Gauge : nullptr);
	if (ActiveWork.Part)
	{
		// Камера смотрит вдоль +X. За зданием кольцо строителя попадает на строку отсчёта.
		const auto* Builder = GetWorld()->GetAuthGameMode<AYardMode>()->Survivor.Get();
		if (Builder && Builder->GetActorLocation().X > GetActorLocation().X)
		{
			Label->SetPivot(FVector2D(.5, 2.5));
		}
		Gauge.Update(ActiveWork.Fraction, ActiveWork.Seconds);
	}
}

void AYardStructure::Assembly(EYardAssembly Phase, float Fraction)
{
	FVector Scale = Model->GetRelativeScale3D();
	Scale.Z = Phase == EYardAssembly::Completed ? 1.f :
		FMath::Lerp(FoundationHeight, FMath::Max(FoundationHeight, UnfinishedHeight), Fraction);
	Model->SetRelativeScale3D(Scale);
	UE_LOG(LogTemp, Verbose, TEXT("YardAssembly %s %s %.3f"), *GetName(),
		*UEnum::GetValueAsString(Phase), Fraction);
	AssemblySignal.Broadcast(Phase, Fraction);
	OnAssembly(Phase, Fraction);
}

void AYardStructure::BeginWork(const FYardProgress& Work)
{
	ActiveWork = Work;
	UpdateLabel();
	if (!Work.bRepair)
	{
		Assembly(EYardAssembly::Started, 0.f);
		UpdateWork(Work);
	}
}

void AYardStructure::UpdateWork(const FYardProgress& Work)
{
	if (ActiveWork.Part != this || Health <= 0)
	{
		return;
	}
	ActiveWork = Work;
	Gauge.Update(Work.Fraction, Work.Seconds);
	if (!Work.bRepair)
	{
		Assembly(EYardAssembly::Raising, Work.Fraction);
	}
}

void AYardStructure::EndWork(bool bSuccess)
{
	if (!ActiveWork.Part)
	{
		return;
	}
	const FYardProgress Last = ActiveWork;
	ActiveWork = {};
	Gauge = {};
	if (!Last.bRepair)
	{
		Assembly(bSuccess ? EYardAssembly::Completed : EYardAssembly::Interrupted, bSuccess ? 1.f : Last.Fraction);
	}
	else if (!bSuccess && Health > 0 && !GetWorld()->bIsTearingDown)
	{
		UpdateLabel();
	}
}

void AYardStructure::Complete()
{
	if (bComplete || Health <= 0)
	{
		return;
	}
	bComplete = true;
	Reinforce();
	IncomeFrom = GetWorld()->GetTimeSeconds();
	if (IsRecruiter() || Kind == EYardKind::Workshop || Kind == EYardKind::Generator)
	{
		GetWorld()->GetAuthGameMode<AYardMode>()->Facilities.Add(this);
	}
	FVector Scale = Model->GetRelativeScale3D();
	Scale.Z = 1;
	Model->SetRelativeScale3D(Scale);
	ApplyCollision();
	UpdateLabel();
	if (Kind == EYardKind::Tower || Kind == EYardKind::IceTower)
	{
		GetWorldTimerManager().SetTimer(TowerTimer, this, &AYardStructure::Shoot, ShotInterval, true);
	}
}

bool AYardStructure::RequestToggle()
{
	auto* Mode = GetWorld()->GetAuthGameMode<AYardMode>();
	if (!Mode || Mode->bFinished || Kind != EYardKind::Gate || !bComplete || Health <= 0)
	{
		return false;
	}
	if (bOpen && YardBuild::Occupied(*GetWorld(), GetActorLocation(), this))
	{
		Mode->Refuse(LOCTEXT("GateOccupied", "Створ занят"));
		return false;
	}
	bOpen = !bOpen;
	Leaf->SetVisibility(!bOpen, true);
	ApplyCollision();
	UpdateLabel();
	Mode->Notice = FText::GetEmpty();
	Mode->Changed();
	return true;
}

void AYardStructure::Repair()
{
	Health = FMath::Min(MaxHealth, Health + GetWorld()->GetAuthGameMode<AYardMode>()->Construction.RepairAmount);
	UpdateLabel();
}

void AYardStructure::Hurt(int32 Damage)
{
	AYardMode* Mode = GetWorld()->GetAuthGameMode<AYardMode>();
	if (!Mode || Mode->bFinished || Damage <= 0 || Health <= 0)
	{
		return;
	}
	Health = FMath::Max(0, Health - Damage);
	UpdateLabel();
	if (!Health)
	{
		Shutdown();
		Mode->Facilities.Remove(this);
		Queue.Destroy(Mode->Stock);
		ApplyCollision();
		if (auto* Site = Mode->Sites.FindRef(GetActorLocation())) Site->TargetLost(this);
		Shatter();
		Mode->Broken(this);
		Destroy();
	}
	else
	{
		Mode->Changed();
	}
}

void AYardStructure::Shoot()
{
	AYardMode* Mode = GetWorld()->GetAuthGameMode<AYardMode>();
	if (!Mode || Mode->bFinished || Mode->bArena || Health <= 0 || !Mode->Santa || Mode->Santa->Health <= 0)
	{
		return;
	}
	AYardCharacter* Santa = Mode->Santa;
	const FVector Origin = GetActorLocation() + FVector(0, 0, 100);
	const FVector Target = Santa->GetActorLocation();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(YardTower), false, this);
	Query.AddIgnoredActor(Santa);
	if (FVector::DistSquared2D(Origin, Target) > FMath::Square(TowerRange)
		|| GetWorld()->LineTraceTestByChannel(Origin, Target, ECC_Camera, Query))
	{
		return;
	}
	const bool bFrost = Kind == EYardKind::IceTower;
	if (AActor* Flash = GetWorld()->SpawnActor<AActor>())
	{
		const FVector Top = Origin + FVector(0, 0, 112);
		const FVector Ray = Target - Top;
		auto* Bolt = YardVisual::Block(*Flash, nullptr, Top + Ray * 0.5, FVector(Ray.Size(), 10, 10),
			bFrost ? YardPalette::Ice : YardPalette::Gold);
		Bolt->SetWorldRotation(Ray.Rotation());
		Flash->SetLifeSpan(0.16f);
	}
	Santa->Hurt(bFrost ? FrostDamage : TowerDamage);
	if (bFrost && Santa->Health > 0)
	{
		Santa->Combat->Slow(FrostFactor(), FrostSeconds);
	}
}

void AYardStructure::Shatter()
{
	CSV_EVENT_GLOBAL(TEXT("YardShatter"));
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardShatter);
	AActor* Debris = GetWorld()->SpawnActor<AActor>();
	if (!Debris)
	{
		return;
	}
	Debris->SetLifeSpan(3.f);
	const FVector Here = GetActorLocation();

	// Декорации взаимодействуют только с неподвижным окружением, без трассировок и навигации.
	auto Prepare = [](UPrimitiveComponent* Chunk)
	{
		Chunk->SetCanEverAffectNavigation(false);
		Chunk->SetGenerateOverlapEvents(false);
		Chunk->SetCollisionObjectType(ECC_PhysicsBody);
		Chunk->SetCollisionResponseToAllChannels(ECR_Ignore);
		Chunk->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		Chunk->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	};

	if (Kind == EYardKind::Wall && FParse::Param(FCommandLine::Get(), TEXT("YardChaos")))
	{
		const TSoftObjectPtr<UGeometryCollection> Asset(FSoftObjectPath(TEXT("/Game/Courtyard/GC_Wall.GC_Wall")));
		if (const UGeometryCollection* Collection = Asset.LoadSynchronous())
		{
			auto* Pieces = NewObject<UGeometryCollectionComponent>(Debris);
			Pieces->SetRestCollection(Collection);
			Pieces->EnableClustering = false;
			Pieces->SetWorldLocation(Here + FVector(0, 0, 80));
			Prepare(Pieces);
			Pieces->RegisterComponent();
			Pieces->SetSimulatePhysics(true);
			Pieces->AddRadialImpulse(Here, 260, 145, RIF_Constant, true);
			UE_LOG(LogTemp, Display, TEXT("YardChaos GC_Wall"));
			return;
		}
	}
	const double Size = Kind == EYardKind::Speaker ? 0.5 : 1.;
	for (int32 i = 0; i < 8; ++i)
	{
		const double X = (i & 1) ? 1 : -1;
		const double Y = (i & 2) ? 1 : -1;
		const FVector At = Here + Size * FVector(X * 45, Y * 45, i < 4 ? 40 : 120);
		auto* Chunk = YardVisual::Block(*Debris, nullptr, At, FVector(84, 84, 68) * Size,
			i < 4 ? YardPalette::Wood : YardPalette::Base);
		Prepare(Chunk);
		Chunk->SetSimulatePhysics(true);
		Chunk->AddImpulse(FVector(X * 95, Y * 85, 100 + i * 9), NAME_None, true);
		Chunk->AddAngularImpulseInDegrees(FVector(-Y * 180, X * 135, 80), NAME_None, true);
	}
}

void AYardStructure::Shutdown()
{
	GetWorldTimerManager().ClearTimer(QueueTimer);
	GetWorldTimerManager().ClearTimer(TowerTimer);
}

void AYardStructure::EndPlay(const EEndPlayReason::Type Reason)
{
	EndWork(false);
	Shutdown();
	Super::EndPlay(Reason);
}

#undef LOCTEXT_NAMESPACE

