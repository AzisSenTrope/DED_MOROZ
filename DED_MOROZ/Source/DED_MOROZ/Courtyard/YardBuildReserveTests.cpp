#include "YardBuildReserve.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardReserveTest, "DED_MOROZ.Build.Reserve",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardReserveTest::RunTest(const FString& Parameters)
{
	FYardBuildSettings Settings;
	for (auto Kind : {EYardKind::Wall,EYardKind::Gate,EYardKind::Tower,EYardKind::IceTower})
	{
		auto Cells = [&](FVector End){ return Settings.Cells(Kind,FVector::ZeroVector,End); };
		TestTrue(TEXT("Одна клетка"), Cells({60,-50,0}) == TArray<FVector>{{0,0,0}});
		for (int Sign : {-1,1})
		{
			const double Step = Sign * Settings.CellSize;
			TestTrue(TEXT("По большей оси X от нажатия"),
				Cells({2*Step,Step,0}) == TArray<FVector>{{0,0,0},{Step,0,0},{2*Step,0,0}});
			TestTrue(TEXT("При равенстве по оси Y"),
				Cells({2*Step,2*Step,0}) == TArray<FVector>{{0,0,0},{0,Step,0},{0,2*Step,0}});
		}
	}
	int32 Stock = Settings.StartingMaterials;
	FYardBuildReserve Order;
	TestTrue(TEXT("Три стены"), Order.TryBook(Stock, 3, 3));
	TestEqual(TEXT("Свободный запас на подходе"), Stock, 15);
	Order.FinishOne();
	TestEqual(TEXT("Без повторного списания"), Stock, 15);
	TestFalse(TEXT("Нельзя заменить восемью"), Order.TryBook(Stock, 3, 8));
	TestEqual(TEXT("Сохранён резерв двух секций"), Order.Amount(), 6);

	int32 AfterLoss = Stock;
	FYardBuildReserve Broken = Order;
	Broken.TargetLost(AfterLoss);
	TestEqual(TEXT("Вторую разрушили, третья возвращена"), AfterLoss, 18);
	Broken.TargetLost(AfterLoss);
	TestEqual(TEXT("Повторная потеря не меняет запас"), AfterLoss, 18);

	int32 AfterCancel = Stock;
	FYardBuildReserve Interrupted = Order;
	Interrupted.Cancel(AfterCancel);
	TestEqual(TEXT("Отмена вернула две секции"), AfterCancel, 21);

	int32 AfterCompletion = Stock;
	FYardBuildReserve Completed = Order;
	Completed.FinishOne();
	Completed.FinishOne();
	Completed.Cancel(AfterCompletion);
	TestEqual(TEXT("Готовый ряд стоит девять"), AfterCompletion, 15);

	TestTrue(TEXT("Замена с учётом освобождения"), Order.TryBook(Stock, 3, 7));
	TestEqual(TEXT("Весь запас в резерве"), Stock, 0);
	TestTrue(TEXT("Замена ремонтом"), Order.TryBook(Stock, 1, 1, true));
	TestEqual(TEXT("Ремонт стоит один"), Stock, 20);
	Order.TargetLost(Stock);
	TestEqual(TEXT("Потеря цели ремонта вернула материал"), Stock, 21);

	TestEqual(TEXT("Ремонт пяти"), FYardBuildReserve::RepairedHealth(5, Settings), 7);
	TestEqual(TEXT("Предел ремонта"), FYardBuildReserve::RepairedHealth(7, Settings), 8);
	Settings.MaxHealth = 11;
	Settings.RepairAmount = 4;
	TestEqual(TEXT("Изменённый ремонт"), FYardBuildReserve::RepairedHealth(5, Settings), 9);
	TestEqual(TEXT("Новый предел прочности"), FYardBuildReserve::RepairedHealth(9, Settings), 11);
	Settings.WallPrice = 2;
	Settings.GatePrice = 6;
	Settings.TowerPrice = 7;
	Settings.RepairPrice = 3;
	TestEqual(TEXT("Новая цена ворот"), Settings.Price(EYardKind::Gate), 6);
	TestEqual(TEXT("Новая цена башни"), Settings.Price(EYardKind::Tower), 7);
	TestEqual(TEXT("Цена ледяной башни"), Settings.Price(EYardKind::IceTower), 7);
	TestEqual(TEXT("Новая цена ремонта"), Settings.Price(EYardKind::Repair), 3);
	Settings.CellSize = 160;
	Settings.BuildMin = FVector2D(-320, -160);
	Settings.BuildMax = FVector2D(320, 2560);
	const auto Row = Settings.Cells(EYardKind::Wall, FVector(14,-159,0), FVector(18,2550,0));
	TestEqual(TEXT("Вытянутая зона вмещает 18 клеток"), Row.Num(), 18);
	TestTrue(TEXT("Край включён"), Settings.Contains(FVector(320,2560,0)));
	TestFalse(TEXT("За нижней границей"), Settings.Contains(FVector(0,-320,0)));
	Stock = 36;
	TestTrue(TEXT("Ряд по изменённой цене"), Order.TryBook(Stock, Settings.Price(EYardKind::Wall), Row.Num()));
	TestEqual(TEXT("Запас точно исчерпан"), Stock, 0);
	return true;
}
#endif
