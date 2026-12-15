#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Algo/Count.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "YardBuildComponent.h"
#include "YardCharacter.h"
#include "YardCombatComponent.h"
#include "YardMode.h"
#include "YardFoundationScope.h"
#include "YardStructure.h"

namespace YardPresentationTests
{
	FVector Hand(AYardCharacter& Unit)
	{
		return Unit.GetActorTransform().InverseTransformPosition(Unit.GetMesh()->GetSocketLocation(TEXT("hand_r")));
	}

	bool Playing(AYardCharacter& Unit, EYardPose Pose)
	{
		const UAnimInstance* Anim = Unit.GetMesh()->GetAnimInstance();
		return Unit.Pose == Pose && Anim && Anim->GetCurrentActiveMontage();
	}

	class FPlaySteps : public IAutomationLatentCommand
	{
	public:
		explicit FPlaySteps(FAutomationTestBase* InTest) : Test(*InTest) {}

		virtual bool Update() final override
		{
			if (FPlatformTime::Seconds() > Deadline)
			{
				Test.AddError(FString::Printf(TEXT("Нет ожидаемого состояния на шаге %d"), Stage));
				return true;
			}
			UWorld* World = GEditor->PlayWorld;
			auto* Mode = World ? World->GetAuthGameMode<AYardMode>() : nullptr;
			return Mode && Mode->Survivor && Mode->Santa && (Stage || !Mode->NavigationPending())
				&& Step(*Mode, *Mode->Survivor, *Mode->Santa);
		}

	protected:
		virtual bool Step(AYardMode& Mode, AYardCharacter& Builder, AYardCharacter& Santa) = 0;
		FAutomationTestBase& Test;
		double Deadline = FPlatformTime::Seconds() + 60;
		int32 Stage = 0;
	};

	class FWorkSteps final : public FPlaySteps
	{
	public:
		using FPlaySteps::FPlaySteps;

		virtual bool Step(AYardMode& Mode, AYardCharacter& Builder, AYardCharacter& Santa) override
		{
			UWorld* World = Mode.GetWorld();
			auto& Build = *Builder.Build;
			const FYardProgress Work = Build.Progress();
			const FVector GateCell(0, -800, 0);
			const FVector WallCell(0, -400, 0);
			if (Stage == 0)
			{
				Builder.GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
				// Подписка нужна до первого кадра секции, снимается с окончанием тестового мира PIE.
				World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([Log = Phases](AActor* Actor)
				{
					if (auto* Part = Cast<AYardStructure>(Actor))
					{
						Part->AssemblySignal.AddLambda([Log](EYardAssembly Phase, float)
						{
							Log->Add(Phase);
						});
					}
				}));
				Build.SectionSeconds = 1.5f;
				Test.TestTrue(TEXT("Приказ поставить ворота"), Build.Order(EYardKind::Gate, GateCell, GateCell));
				++Stage;
			}
			else if (Stage == 1 && Work.Part)
			{
				Gate = Work.Part;
				HandStart = Hand(Builder);
				Start = World->GetTimeSeconds();
				Test.TestTrue(TEXT("В начале есть монтаж работы"), Playing(Builder, EYardPose::Working));
				Test.TestFalse(TEXT("Недострой проходим"), Blocks(*World, GateCell));
				Test.TestEqual(TEXT("Зарезервированы ворота"), Build.Reserved(), 4);
				++Stage;
			}
			else if (Stage == 2 && Work.Part && Work.Fraction > .25f)
			{
				Test.TestTrue(TEXT("Кисть сместилась в процессе работы"), FVector::Dist(HandStart, Hand(Builder)) > 20);
				Builder.Hurt(1);
				Test.TestTrue(TEXT("Попадание и работа видны вместе"), Builder.HitReaction > 0 &&
					Playing(Builder, EYardPose::Working));
				Test.TestTrue(TEXT("Отсчёт сохранился"), Build.Progress().Fraction >= Work.Fraction);
				Test.TestTrue(TEXT("Положение строителя сохранилось"),
					FVector::Dist2D(Builder.GetActorLocation(), Mode.SurvivorSpawn) < 1.);
				++Stage;
			}
			else if (Stage == 3 && Gate.IsValid() && Gate->bComplete && !Mode.NavigationPending())
			{
				Test.TestTrue(TEXT("Не раньше срока"), World->GetTimeSeconds() - Start >= Build.SectionSeconds - .1);
				Test.TestTrue(TEXT("Проход закрыт по завершении"), Blocks(*World, GateCell));
				Test.TestTrue(TEXT("Ворота готовы"), !Work.Part && !Build.Reserved() && Mode.Stock.Wood == 20);
				CheckPhases(EYardAssembly::Completed);
				Test.TestTrue(TEXT("Приказ поставить стену"), Build.Order(EYardKind::Wall, WallCell, WallCell));
				++Stage;
			}
			else if (Stage == 4 && Gate.IsValid() && Work.Part && Work.Fraction > .15f)
			{
				Test.TestTrue(TEXT("Створ открыт"), Gate->RequestToggle());
				Santa.SetActorLocation(GateCell + FVector(0,0,98));
				Test.TestFalse(TEXT("Створ занят"), Gate->RequestToggle());
				Test.TestTrue(TEXT("Оба запроса сохранили приказ"), Build.Progress().Part == Work.Part && Build.Reserved() == 3);
				Builder.StopOrder();
				CheckPhases(EYardAssembly::Interrupted);
				Test.TestTrue(TEXT("Работа отменена с возвратом цены стены"),
					!Build.Progress().Part && !Build.Reserved() && Mode.Stock.Wood == 20 &&
					Builder.Pose == EYardPose::Locomotion && !Blocks(*World, WallCell));
				return true;
			}
			return false;
		}

	private:
		static bool Blocks(UWorld& World, FVector Cell)
		{
			return World.LineTraceTestByChannel(Cell + FVector(0,0,250), Cell + FVector(0,0,30), ECC_Camera);
		}

		void CheckPhases(EYardAssembly End)
		{
			if (Test.TestTrue(TEXT("Начало, ход и финал"), Phases->Num() > 2))
			{
				Test.TestTrue(TEXT("Первое событие — начало"), (*Phases)[0] == EYardAssembly::Started);
				Test.TestTrue(TEXT("Одна конечная фаза"), Phases->Last() == End);
				Test.TestEqual(TEXT("Между ними только процесс"), int32(Algo::Count(*Phases, EYardAssembly::Raising)), Phases->Num() - 2);
			}
			Phases->Reset();
		}
		TSharedRef<TArray<EYardAssembly>> Phases = MakeShared<TArray<EYardAssembly>>();
		TWeakObjectPtr<AYardStructure> Gate;
		FVector HandStart;
		double Start = 0.;
	};

	class FAnimationSteps final : public FPlaySteps
	{
	public:
		using FPlaySteps::FPlaySteps;

		virtual bool Step(AYardMode& Mode, AYardCharacter& Builder, AYardCharacter& Santa) override
		{
			const double Now = Mode.GetWorld()->GetTimeSeconds();
			if (Stage == 2 || Stage == 3)
			{
				Reach = FMath::Max(Reach, Hand(Santa).X);
			}
			if (Stage == 5)
			{
				ThrowReach = FMath::Max(ThrowReach, Hand(Builder).X);
			}
			if (Stage == 0)
			{
				Santa.GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
				Builder.GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
				Santa.SetActorLocation(Builder.GetActorLocation() + FVector(180, 0, 0));
				Santa.Combat->Strike.Windup = .8f;
				Test.TestTrue(TEXT("Удар вблизи"), Santa.Combat->Attack(&Builder));
				++Stage;
			}
			else if (Stage == 1 && Santa.Combat->IsWindingUp())
			{
				Start = Now;
				Origin = Santa.GetActorLocation();
				Test.TestTrue(TEXT("Есть монтаж замаха"), Playing(Santa, EYardPose::Windup));
				++Stage;
			}
			else if (Stage == 2 && Builder.Health < Builder.MaxHealth)
			{
				Test.TestTrue(TEXT("После одиночного клика приказ сохраняется"), Santa.Combat->IsAttacking());
				Test.TestTrue(TEXT("Удар совпал с контактом"), Playing(Santa, EYardPose::Contact) &&
					Builder.HitReaction > 0 && FMath::Abs(Now - Start - Santa.Combat->Strike.ContactDelay()) < .1);
				Test.TestTrue(TEXT("Смещение корня не переносит персонажа"), FVector::Dist2D(Origin, Santa.GetActorLocation()) < 1.);
				Test.TestTrue(TEXT("Подготовка броска"), Builder.Combat->Attack(&Santa));
				++Stage;
			}
			else if (Stage == 3 && Builder.Combat->IsWindingUp())
			{
				Test.TestTrue(TEXT("Есть замах броска"), Playing(Builder, EYardPose::Windup));
				Test.TestTrue(TEXT("Движение принято"), Builder.Move(Mode.SurvivorSpawn + FVector(0, -170, 0)));
				Test.TestTrue(TEXT("Замах остановлен"), Builder.Pose == EYardPose::Locomotion && !Builder.Combat->IsAttacking());
				++Stage;
			}
			else if (Stage == 4 && !Builder.IsRouting())
			{
				Test.TestTrue(TEXT("Кисть при ударе вынесена вперёд"), Reach > 65.);
				Test.TestEqual(TEXT("Нет урона отменённого броска"), Santa.Health, Santa.MaxHealth);
				Test.TestTrue(TEXT("Новый бросок"), Builder.Combat->Attack(&Santa));
				++Stage;
			}
			else if (Stage == 5 && Santa.Health < Santa.MaxHealth)
			{
				Test.TestTrue(TEXT("Кисть при броске вынесена вперёд"), ThrowReach > 55.);
				Test.TestTrue(TEXT("Бросок и реакция на попадание"), Playing(Builder, EYardPose::Contact) && Santa.HitReaction > 0);
				Santa.Hurt(Santa.Health);
				Test.TestTrue(TEXT("Падение без коллизии"), Playing(Santa, EYardPose::Falling) && !Santa.GetActorEnableCollision());
				Start = Now;
				++Stage;
			}
			else if (Stage == 6 && Now - Start > .8)
			{
				Test.TestTrue(TEXT("Голова упавшего у земли"), Santa.GetMesh()->GetSocketLocation(TEXT("head")).Z < 90.);
				Mode.Revive();
				Test.TestTrue(TEXT("Досрочное появление"), Playing(Santa, EYardPose::Returning) && Santa.GetActorEnableCollision());
				Start = Now;
				++Stage;
			}
			else if (Stage == 7 && Now - Start > 1.5)
			{
				Test.TestTrue(TEXT("Старое падение не скрыло живого Клауса"), !Santa.IsHidden() && Santa.Pose == EYardPose::Locomotion);
				return true;
			}
			return false;
		}
	private:
		double Start = 0.;
		FVector Origin;
		double Reach = 0.;
		double ThrowReach = 0.;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardWorkPhases, "DED_MOROZ.Build.WorkPhases",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardWorkPhases::RunTest(const FString& Parameters)
{
	auto Scope = MakeShared<FYardFoundationScope>();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Maps/TestCourtyard")));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(YardPresentationTests::FWorkSteps(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FYardRestoreMode(Scope));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardAnimationTest, "DED_MOROZ.Build.Animation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardAnimationTest::RunTest(const FString& Parameters)
{
	auto Scope = MakeShared<FYardFoundationScope>();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Maps/TestCourtyard")));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(YardPresentationTests::FAnimationSteps(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FYardRestoreMode(Scope));
	return true;
}
#endif
