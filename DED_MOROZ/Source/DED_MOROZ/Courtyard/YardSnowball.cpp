#include "YardSnowball.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "UObject/ConstructorHelpers.h"
#include "YardCharacter.h"
#include "YardMode.h"
#include "YardStructure.h"

namespace
{
	constexpr float SnowballRadiusCm = 12.f;
}

AYardSnowball::AYardSnowball()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	UStaticMeshComponent* Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Snowball"));
	SetRootComponent(Visual);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetCanEverAffectNavigation(false);
	Visual->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Visual->SetStaticMesh(Sphere.Object);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Snow(TEXT("/Game/Courtyard/MI_Snow.MI_Snow"));
	Visual->SetMaterial(0, Snow.Object);
	Visual->SetRelativeScale3D(FVector(SnowballRadiusCm / 50.f));
}

void AYardSnowball::Launch(const FYardAttack& Attack, float Speed)
{
	Shot = Attack;
	SpeedCmPerSecond = Speed;
	RemainingCm = Shot.Range + SnowballRadiusCm;
}

void AYardSnowball::Tick(float DeltaSeconds)
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardBallTick);
	Super::Tick(DeltaSeconds);
	const AYardMode* Mode = GetWorld()->GetAuthGameMode<AYardMode>();
	if (!Mode || Mode->bFinished)
	{
		Destroy();
		return;
	}

	const float Step = FMath::Min(DeltaSeconds * SpeedCmPerSecond, RemainingCm);
	const FVector From = GetActorLocation();
	const FVector To = From + GetActorForwardVector() * Step;
	// Преграда и капсула проверяются одним запросом по всему отрезку кадра.
	FCollisionQueryParams Query(SCENE_QUERY_STAT(YardSnowball), false, GetOwner());
	FHitResult Hit;
	if (GetWorld()->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Camera,
		FCollisionShape::MakeSphere(SnowballRadiusCm), Query))
	{
		if (Mode->bArena == (GetActorLocation().Y > Mode->YardNavMax.Y) && Mode->Santa && Mode->Santa->Health > 0 && Hit.GetActor() == Mode->Santa.Get())
		{
			CSV_SCOPED_TIMING_STAT_GLOBAL(YardBallHurt);
			Mode->Santa->Hurt(Shot.Damage(false, EYardKind::Santa, false));
		}
		if (Mode->Totem.IsValid() && Hit.GetActor()==Mode->Totem.Get() &&
			GetWorld()->GetTimeSeconds() < Mode->Run.RespawnAt)
		{
			Mode->Totem->Hurt(Shot.CharacterDamage);
		}
		if (Shot.ImpactEffect)
		{
			CSV_SCOPED_TIMING_STAT_GLOBAL(YardBallEffect);
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Shot.ImpactEffect, Hit.Location);
		}
		Destroy();
		return;
	}

	RemainingCm -= Step;
	if (RemainingCm <= 0.f)
	{
		Destroy();
		return;
	}
	SetActorLocation(To);
}
