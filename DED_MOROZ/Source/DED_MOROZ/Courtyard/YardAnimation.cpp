#include "YardCharacter.h"
#include "YardMode.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "YardBuildVisual.h"

namespace YardAnimation
{
	// Максимальный вынос hand_r в MM_ChargedAttack и MM_Attack_01 при выборке в 30 Гц.
	constexpr float StrikeContact = 34.f / 30.f;
	constexpr float ThrowContact = 12.f / 30.f;
	constexpr float StrikeStart = .58f;
	constexpr float RecoverySeconds = .4f;
	constexpr float Blend = .055f;
}

void AYardCharacter::PrepareAnimations()
{
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		// В клипах атаки есть смещение корня. Маршрут и дальность удара задаёт только механика.
		Anim->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
	}
	Swing = LoadObject<UAnimSequence>(nullptr, bSanta ?
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_ChargedAttack.MM_ChargedAttack") :
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
	Fall = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01"));
	if (bSanta)
	{
		Land = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Land.MM_Land"));
	}
	else
	{
		Labor = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02.MM_Attack_02"));
		HandProp = NewObject<UStaticMeshComponent>(this);
		HandProp->SetupAttachment(GetMesh(), TEXT("hand_r"));
		HandProp->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
		HandProp->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Courtyard/MI_Snow.MI_Snow")));
		HandProp->SetRelativeScale3D(FVector(.26));
		HandProp->SetCanEverAffectNavigation(false);
		HandProp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HandProp->SetVisibility(false);
		HandProp->RegisterComponent();
		WorkProp = YardVisual::Block(*this, GetMesh(), FVector::ZeroVector, FVector(16, 40, 18),
			TEXT("/Game/Courtyard/MI_Gold.MI_Gold"));
		WorkProp->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepRelativeTransform, TEXT("hand_l"));
		WorkProp->SetVisibility(false);
	}
}

void AYardCharacter::PlayAction(EYardPose NewPose, UAnimSequence* Clip, float Rate, float Start, int32 Loops)
{
	Pose = NewPose;
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (Anim && Clip)
	{
		ActionMontage = Anim->PlaySlotAnimationAsDynamicMontage(Clip, TEXT("DefaultSlot"),
			YardAnimation::Blend, YardAnimation::Blend, Rate, Loops, -1.f, Start);
	}
}

void AYardCharacter::ResumeLocomotion()
{
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance(); Anim && ActionMontage)
	{
		Anim->Montage_Stop(YardAnimation::Blend, ActionMontage);
	}
	ActionMontage = nullptr;
	Pose = EYardPose::Locomotion;
	if (HandProp)
	{
		HandProp->SetVisibility(false);
	}
}

void AYardCharacter::ShowWindup(float ContactDelay)
{
	using namespace YardAnimation;
	const float Start = bSanta ? StrikeStart : 0.f;
	const float Contact = bSanta ? StrikeContact : ThrowContact;
	PlayAction(EYardPose::Windup, Swing, (Contact - Start) / FMath::Max(ContactDelay, Blend), Start);
	if (HandProp)
	{
		HandProp->SetVisibility(true);
	}
}

void AYardCharacter::ShowContact()
{
	using namespace YardAnimation;
	Pose = EYardPose::Contact;
	if (HandProp)
	{
		HandProp->SetVisibility(false);
	}
	// Закрепляем позу на фактическом событии боя даже при изменённой длине замаха.
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance(); Anim && ActionMontage && Swing)
	{
		const float Contact = bSanta ? StrikeContact : ThrowContact;
		Anim->Montage_SetPosition(ActionMontage, Contact);
		Anim->Montage_SetPlayRate(ActionMontage, (Swing->GetPlayLength() - Contact) / RecoverySeconds);
	}
}

void AYardCharacter::CancelWindup()
{
	if (Pose == EYardPose::Windup)
	{
		ResumeLocomotion();
	}
}

void AYardCharacter::ShowWork(float Duration)
{
	if (Labor)
	{
		WorkProp->SetVisibility(true);
		PlayAction(EYardPose::Working, Labor, Labor->GetPlayLength() / WorkCycle, 0.f,
			FMath::CeilToInt(Duration / WorkCycle) + 1);
	}
}

void AYardCharacter::StopWork()
{
	if (Pose == EYardPose::Working)
	{
		WorkProp->SetVisibility(false);
		ResumeLocomotion();
	}
}

void AYardCharacter::ShowFall()
{
	ReturnPulse = 0.f;
	Disk->SetVisibility(false);
	PlayAction(EYardPose::Falling, Fall, 1.f);
	GetWorldTimerManager().SetTimer(FallTimer, this, &AYardCharacter::HideFallen,
		Fall ? Fall->GetPlayLength() - YardAnimation::Blend : 1.f);
}

void AYardCharacter::HideFallen()
{
	if (Health == 0)
	{
		SetActorHiddenInGame(true);
		const auto* Mode = GetWorld()->GetAuthGameMode<AYardMode>();
		if (Mode && !bSanta && this != Mode->Survivor)
		{
			Destroy();
		}
	}
}

void AYardCharacter::ShowReturn()
{
	GetWorldTimerManager().ClearTimer(FallTimer);
	SetActorHiddenInGame(false);
	Disk->SetVisibility(true);
	ReturnPulse = 1.f;
	PlayAction(EYardPose::Returning, Land, 1.f);
}

void AYardCharacter::AnimateReaction(float DeltaSeconds)
{
	if (Pose == EYardPose::Contact || Pose == EYardPose::Returning)
	{
		UAnimInstance* Anim = GetMesh()->GetAnimInstance();
		if (!Anim || !ActionMontage || !Anim->Montage_IsPlaying(ActionMontage))
		{
			ResumeLocomotion();
		}
	}
	// Короткий отскок только модели. Не заменяем текущий монтаж работы или замаха.
	if (HitReaction > 0.f)
	{
		HitReaction = Health > 0 ? FMath::Max(0.f, HitReaction - DeltaSeconds / RecoilSeconds) : 0.f;
		const float Recoil = FMath::Sin(PI * HitReaction);
		GetMesh()->SetRelativeLocationAndRotation(FVector(-26 * Recoil, 0, -96), FRotator(0, -90, 14 * Recoil));
	}
	if (ReturnPulse > 0.f || HitReaction > 0.f || bFlashing)
	{
		ReturnPulse = FMath::Max(0.f, ReturnPulse - DeltaSeconds / .55f);
		const float Pulse = FMath::Max(ReturnPulse, HitReaction);
		if (bFlashing != (Pulse > 0.f))
		{
			bFlashing = Pulse > 0.f;
			Disk->SetMaterial(0, bFlashing ? FlashTint : RoleTint);
		}
		const double Size = 1.14 + .48 * FMath::Sin(PI * Pulse);
		Disk->SetRelativeScale3D(FVector(Size, Size, .015));
	}
}
