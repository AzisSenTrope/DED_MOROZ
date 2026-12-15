#include "YardBuildPlacement.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardBuildPlacementTest, "DED_MOROZ.Build.Clearance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardBuildPlacementTest::RunTest(const FString& Parameters)
{
	const FVector Center = FVector::ZeroVector;
	const TArray<FVector> One{Center};
	const TArray<FVector> Row{Center, FVector(200, 0, 0), FVector(400, 0, 0)};
	const auto Free = [](FVector) { return true; };
	FVector Stand = Center;
	TestTrue(TEXT("Выход при равном расстоянии"), YardBuild::FindStand(
		Center, Center, 210, One, 98, 35, Free, Stand));
	TestTrue(TEXT("Первое направление при равенстве"), Stand.Equals(FVector(210, 0, 0), 0.01));
	TestTrue(TEXT("Одна сторона недоступна"), YardBuild::FindStand(
		FVector(0, -50, 0), Center, 210, One, 98, 35,
		[](FVector P) { return P.Y > -200; }, Stand));
	TestTrue(TEXT("Ближайшая из двух равноудалённых диагоналей"), Stand.Y < -140 && Stand.X < -140);

	TestFalse(TEXT("Капсула перекрывает соседнюю секцию"),
		YardBuild::OutsideCells(FVector(220, 130, 98), Row, 98, 35));
	TestTrue(TEXT("Та же позиция с меньшей капсулой свободна"),
		YardBuild::OutsideCells(FVector(220, 130, 98), Row, 98, 30));
	TestTrue(TEXT("Для первой секции можно выйти из середины ряда"),
		YardBuild::FindStand(Row[1], Center, 210, Row, 98, 35, Free, Stand));
	TestTrue(TEXT("Ближайшая позиция выше оси и вне всех секций"),
		Stand.X > 140 && Stand.Y > 140 && Stand.Size2D() <= 238);
	TestFalse(TEXT("Обе стороны ряда закрыты, соседние клетки непригодны"),
		YardBuild::FindStand(Row[1], Row[1], 210, Row, 98, 35,
			[](FVector P) { return FMath::Abs(P.Y) < 100; }, Stand));
	TestFalse(TEXT("Дистанция работы меньше свободного зазора"),
		YardBuild::FindStand(Center, Center, 120, One, 98, 35, Free, Stand));
	return true;
}
#endif
