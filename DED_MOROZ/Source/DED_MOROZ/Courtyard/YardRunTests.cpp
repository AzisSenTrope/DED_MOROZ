#include "YardRun.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardRunTest, "DED_MOROZ.Run.DeadlinesAndRewards",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardRunTest::RunTest(const FString& Parameters)
{
	FYardRun WithoutArena;
	WithoutArena.XP = 3;
	TestFalse(TEXT("Три опыта без успеха на арене не открывают осаду"), WithoutArena.Choose());
	TestFalse(TEXT("После отказа удар остаётся базовым"), WithoutArena.bSiege);

	FYardRun Run;
	Run.Enter(10);
	TestFalse(TEXT("На границе попытка уже истекла"), Run.Finish(70, true));
	TestEqual(TEXT("За провал нет опыта"), Run.XP, 0);
	TestFalse(TEXT("Усиление закрыто"), Run.Choose());
	Run.Enter(71);
	TestTrue(TEXT("Успел на финиш"), Run.Finish(130.99, true));
	TestFalse(TEXT("Дублирование завершения"), Run.Finish(130.99, true));
	TestEqual(TEXT("Первая награда"), Run.XP, 3);

	Run.Enter(133);
	Run.LoseSanta(135);
	TestFalse(TEXT("Старая попытка закрыта"), Run.Finish(136, true));
	TestFalse(TEXT("Еще выбыл"), Run.CanRespawn(194.99));
	TestTrue(TEXT("Возрождение точно через минуту"), Run.CanRespawn(195));
	TestFalse(TEXT("Выбор отложен"), Run.bSiege);
	TestTrue(TEXT("Отложенный выбор доступен"), Run.Choose());
	TestFalse(TEXT("Второй выбор запрещён"), Run.Choose());

	Run.Enter(200);
	TestTrue(TEXT("Повторный финиш"), Run.Finish(205, true));
	TestEqual(TEXT("Повтор без награды"), Run.XP, 3);
	Run.SpeakerBroken();
	Run.SpeakerBroken();
	TestEqual(TEXT("Сумма за два события"), Run.XP, 4);

	FYardRun Custom;
	Custom.Settings.ArenaSeconds = 12;
	Custom.Settings.RespawnSeconds = 8;
	Custom.Settings.ArenaXP = 4;
	Custom.Settings.SpeakerXP = 2;
	Custom.Settings.SiegeThreshold = 6;
	Custom.Enter(1);
	TestFalse(TEXT("Изменённый срок арены"), Custom.Finish(13, true));
	Custom.Enter(14);
	TestTrue(TEXT("Повторная попытка успешна"), Custom.Finish(25, true));
	TestEqual(TEXT("Настроенная награда за арену"), Custom.XP, 4);
	TestFalse(TEXT("После успеха порог ещё не достигнут"), Custom.Choose());
	Custom.SpeakerBroken();
	Custom.SpeakerBroken();
	TestEqual(TEXT("Изменённая награда города выдана один раз"), Custom.XP, 6);
	TestTrue(TEXT("Достигнут новый порог"), Custom.Choose());
	Custom.LoseSanta(26);
	TestTrue(TEXT("Изменённый срок возврата"), Custom.CanRespawn(34));
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardRevive, "DED_MOROZ.Run.EarlyReturn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardRevive::RunTest(const FString& Parameters)
{
	FYardRun Run;
	TestFalse(TEXT("Нет срока выбытия"), Run.CanRevive(true, false, false));
	Run.LoseSanta(10);
	TestFalse(TEXT("Вне тестового PIE"), Run.CanRevive(false, false, false));
	TestFalse(TEXT("После победы"), Run.CanRevive(true, true, false));
	TestFalse(TEXT("Живой Клаус"), Run.CanRevive(true, false, true));
	TestFalse(TEXT("Без кнопки ждём минуту"), Run.TakeRespawn(69.99, false));
	TestTrue(TEXT("Кнопка доступна"), Run.CanRevive(true, false, false));
	TestTrue(TEXT("Возрождение кнопкой"), Run.TakeRespawn(20, Run.CanRevive(true, false, false)));
	TestFalse(TEXT("Повтор команды"), Run.TakeRespawn(20, true));
	TestFalse(TEXT("Старый срок погашен"), Run.TakeRespawn(70, false));
	Run.LoseSanta(80);
	TestTrue(TEXT("Новый отсчёт работает"), Run.TakeRespawn(140, false));
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardFighters, "DED_MOROZ.Run.Fighters",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardFighters::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Первый боец"), FYardRun::CanAddFighter(true, false, 0));
	TestTrue(TEXT("Третий боец"), FYardRun::CanAddFighter(true, false, 2));
	TestFalse(TEXT("Четвёртый сверх строителя"), FYardRun::CanAddFighter(true, false, 3));
	TestFalse(TEXT("Вне PIE"), FYardRun::CanAddFighter(false, false, 0));
	TestFalse(TEXT("Итог"), FYardRun::CanAddFighter(true, true, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardOutcomeTest, "DED_MOROZ.Run.Outcome",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardOutcomeTest::RunTest(const FString& Parameters)
{
	using R = EYardResult;
	TestTrue(TEXT("Успели"), FYardRun::Resolve(false,false,true,59.999,60)==R::Totem);
	TestTrue(TEXT("В срок"), FYardRun::Resolve(false,false,true,60,60)==R::Playing);
	TestTrue(TEXT("Опоздали"), FYardRun::Resolve(false,false,true,60.1,60)==R::Playing);
	TestTrue(TEXT("Выход"), FYardRun::Resolve(false,true,false,10,0)==R::Exit);
	TestTrue(TEXT("Приоритет"), FYardRun::Resolve(true,true,true,10,60)==R::Santa);
	return true;
}
#endif
