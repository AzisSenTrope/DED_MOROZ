#include "YardEconomy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardPricesTest, "DED_MOROZ.Economy.Prices",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardPricesTest::RunTest(const FString& Parameters)
{
	FYardFunds Wallet{9,4,0};
	FYardBooking Row;
	TestTrue(TEXT("Цена трёх секций"), Row.Book(Wallet, {3,0,0}, 3));
	TestEqual(TEXT("Свободного дерева нет"), Wallet.Wood, 0);
	Row.Finish();
	TestFalse(TEXT("Не хватает металла"), Row.Book(Wallet, {5,0,1}, 1));
	TestFalse(TEXT("Не хватает золота"), Row.Book(Wallet, {1,5,0}, 1));
	TestEqual(TEXT("Прежний резерв"), Row.Rest().Wood, 6);
	FYardFunds Other = Wallet;
	FYardBooking Cancelled = Row;
	Cancelled.Return(Other);
	Cancelled.Return(Other);
	TestEqual(TEXT("Отмена возвращает хвост один раз"), Other.Wood, 6);
	Row.Finish();
	Row.Return(Wallet);
	TestEqual(TEXT("При сносе вторая сгорела"), Wallet.Wood, 3);
	Wallet.Metal = 1;
	TestTrue(TEXT("Все валюты"), Row.Book(Wallet, {3,4,1}, 1));
	TestTrue(TEXT("Замена со своим возвратом"), Row.Book(Wallet, {1,0,0}, 1));
	TestTrue(TEXT("Вернулось всё кроме ремонта"), (Wallet == FYardFunds{2,4,1}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardQueueTest, "DED_MOROZ.Economy.Queue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardQueueTest::RunTest(const FString& Parameters)
{
	FYardFunds Wallet{10,10,0};
	FYardQueue Q;
	TestTrue(TEXT("Первый"),Q.Add(Wallet, EYardJob::Soldier, {2,4,0}, 5,0));
	TestTrue(TEXT("Второй"),Q.Add(Wallet, EYardJob::Soldier, {2,4,0}, 5,1));
	TestFalse(TEXT("Не хватает золота"),Q.Add(Wallet, EYardJob::Soldier, {2,4,0}, 5,2));
	TestTrue(TEXT("Первый готов, выход занят"), Q.Ready(15));
	FYardQueue Cancelled = Q;
	FYardFunds Refund = Wallet;
	Cancelled.Cancel(Refund,0,15);
	TestFalse(TEXT("Вторая запись начала работу с нуля"), Cancelled.Ready(19.99));
	TestTrue(TEXT("Возврат готового"),Refund.Gold==6 && Cancelled.Ready(20));
	Q.Destroy(Wallet);
	Q.Destroy(Wallet);
	TestTrue(TEXT("Активная сгорела, хвост вернулся раз"),Wallet.Gold==6 && Wallet.Wood==8 && Q.Jobs.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardGatherTest, "DED_MOROZ.Economy.Gather",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardGatherTest::RunTest(const FString& Parameters)
{
	FYardSource Metal{1};
	TestEqual(TEXT("Первый забрал"), Metal.Take(1,1,12),1);
	TestEqual(TEXT("Второй не забрал"), Metal.Take(1,1,12),0);
	Metal.Restore(12.99);
	TestEqual(TEXT("Рано"), Metal.Left,0);
	Metal.Restore(13);
	Metal.Restore(40);
	TestEqual(TEXT("Одна порция"), Metal.Left,1);
	FYardSource Tree{2};
	TestEqual(TEXT("Последний груз"),Tree.Take(4,1,0),2);
	Tree.Restore(60);
	TestEqual(TEXT("Истощено"),Tree.Left,0);
	double Start=2.;
	TestEqual(TEXT("Два платежа"),YardIncome(Start,16.9,5),2);
	TestEqual(TEXT("Без дубля"),YardIncome(Start,16.9,5),0);
	return true;
}
#endif
