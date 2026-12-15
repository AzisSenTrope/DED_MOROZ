#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Editor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "YardCharacter.h"
#include "YardMode.h"
#include "YardFoundationScope.h"
#include "YardStructure.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardArenaDeath, "DED_MOROZ.Arena.EliminationDuringAttempt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

class FYardArenaSteps final : public IAutomationLatentCommand
{
public:
	explicit FYardArenaSteps(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		if (FPlatformTime::Seconds() > Deadline)
		{
			Test->AddError(TEXT("Не дождались состояния арены"));
			return true;
		}
		UWorld* World = GEditor->PlayWorld;
		auto* Mode = World ? World->GetAuthGameMode<AYardMode>() : nullptr;
		if (!Mode || !Mode->Santa)
		{
			return false;
		}
		auto* Santa = Mode->Santa.Get();
		const double Now = World->GetTimeSeconds();
		if (Stage == 0)
		{
			Santa->SetActorLocation(Mode->Entrance+FVector(100,0,100));
			Mode->EnterArena();
			Test->TestFalse(TEXT("Граница отметки исключена"), Mode->bArena);
			Santa->SetActorLocation(Mode->Entrance+FVector(95,0,100));
			Mode->EnterArena();
			Test->TestTrue(TEXT("Начата попытка с целым рубежом"), Mode->bArena && Mode->Barrier && Mode->Barrier->Health == 8);
			if (!Mode->bArena)
			{
				return true;
			}
			OldDeadline = Mode->Run.FinishAt;
			++Stage;
		}
		else if (Stage == 1 && Now >= OldDeadline-57)
		{
			Santa->Hurt(Santa->Health);
			Test->TestFalse(TEXT("Попытка снята"), Mode->bArena);
			Test->TestEqual(TEXT("Нет таймера"), Mode->Run.FinishAt, 0.);
			Test->TestEqual(TEXT("Нет награды"), Mode->Run.XP, 0);
			Test->TestEqual(TEXT("Возрождение через минуту"), Mode->Run.RespawnAt, Now+60.);
			DeathPosition = Santa->GetActorLocation();
			UGameplayStatics::SetGlobalTimeDilation(World, 15);
			++Stage;
		}
		else if (Stage == 2 && Now > OldDeadline)
		{
			Test->TestTrue(TEXT("Старый срок прошёл без возврата"), !Santa->Health &&
				FVector::Dist2D(Santa->GetActorLocation(),DeathPosition) < 1 && !Mode->Run.bArenaReward);
			++Stage;
		}
		else if (Stage == 3 && Santa->Health > 0)
		{
			UGameplayStatics::SetGlobalTimeDilation(World, 1);
			Test->TestTrue(TEXT("Обычное возрождение"), FVector::Dist2D(Santa->GetActorLocation(),Mode->Spawn) < 1);
			Santa->SetActorLocation(Mode->Entrance+FVector(0,0,100));
			Mode->EnterArena();
			Test->TestTrue(TEXT("Новый вход без прежних наград"), Mode->bArena && Mode->Run.FinishAt > Now && Mode->Run.XP == 0);
			return true;
		}
		return false;
	}

private:
	FAutomationTestBase* Test;
	double Deadline = FPlatformTime::Seconds()+90;
	double OldDeadline = 0;
	FVector DeathPosition;
	int32 Stage = 0;
};

bool FYardArenaDeath::RunTest(const FString& Parameters)
{
	auto Scope = MakeShared<FYardFoundationScope>();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Maps/TestCourtyard")));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FYardArenaSteps(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FYardRestoreMode(Scope));
	return true;
}
#endif
