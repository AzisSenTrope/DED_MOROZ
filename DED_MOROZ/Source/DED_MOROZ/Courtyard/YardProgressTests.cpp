#include "YardProgress.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardWorkProgressTest, "DED_MOROZ.Build.Progress",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardWorkProgressTest::RunTest(const FString& Parameters)
{
	FYardProgress Work;
	Work.Sample(6.f, 3.f);
	TestEqual(TEXT("Половина первой секции"), Work.Fraction, .5f);
	TestEqual(TEXT("Целое время"), Work.Seconds, 3);
	Work.Sample(6.f, .001f);
	TestEqual(TEXT("До завершения остаётся секунда"), Work.Seconds, 1);
	Work.Sample(6.f, 6.f);
	TestEqual(TEXT("Сброс на следующей секции"), Work.Fraction, 0.f);
	Work.Sample(1.5f, 1.125f);
	TestEqual(TEXT("Четверть ремонта"), Work.Fraction, .25f);
	TestEqual(TEXT("Дробное время ремонта"), Work.Seconds, 2);
	Work.Sample(1.5f, 0.f);
	TestEqual(TEXT("Шкала заполнена"), Work.Fraction, 1.f);
	TestEqual(TEXT("Срок истёк"), Work.Seconds, 0);
	return true;
}
#endif
