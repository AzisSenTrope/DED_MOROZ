#include "YardHero.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardRewardTest, "DED_MOROZ.Hero.Rewards",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardRewardTest::RunTest(const FString& Parameters)
{
	FYardHero Hero;
	for (auto Event : {EYardReward::Speaker,EYardReward::Guard,EYardReward::Festival})
	{
		TestTrue(TEXT("Первый зачёт"), Hero.Claim(Event));
		TestFalse(TEXT("Дубль"), Hero.Claim(Event));
	}
	TestTrue(TEXT("Город"),Hero.Gold == 10 && Hero.Experience == 2);
	Hero.Pending = 4;
	TestFalse(TEXT("Ровно в срок"),Hero.Settle(true,60,60));
	TestTrue(TEXT("Всё сгорает"),!Hero.Pending && Hero.Gold==10);
	Hero.Pending = 4;
	TestTrue(TEXT("Успех"),Hero.Settle(true,59.999,60));
	TestFalse(TEXT("Пустая попытка"),Hero.Settle(true,59.999,60));
	Hero.Pending = 4;
	TestTrue(TEXT("Повтор"),Hero.Settle(true,59,60));
	TestTrue(TEXT("Повтор без бонуса"), Hero.Gold == 22 && Hero.Experience == 5 && Hero.bArenaWon);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardInventoryTest, "DED_MOROZ.Hero.Inventory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardInventoryTest::RunTest(const FString& Parameters)
{
	FYardHero Hero;
	Hero.Gold = 3;
	TestTrue(TEXT("Точная цена"),Hero.Buy(EYardItem::Coat));
	TestTrue(TEXT("Без дубля"), !Hero.Buy(EYardItem::Coat) && !Hero.Gold);
	TestTrue(TEXT("Куртка"), Hero.Equip(0,1));
	TestTrue(TEXT("Тулуп в сумке"), Hero.Add(EYardItem::Fur));
	int32 Accepted = 0;
	for (int I=0; I<54; ++I) Accepted += Hero.Add(EYardItem::Heal);
	TestTrue(TEXT("Тулуп и 54 отдельные дозы"),Accepted==54 && Hero.Count()==54 && !Hero.Add(EYardItem::Heal));
	TestFalse(TEXT("Не та ячейка"), Hero.Equip(0,0));
	TestTrue(TEXT("Полная сумка"), Hero.Equip(0,1) && Hero.Bag[0]==EYardItem::Coat);
	TestFalse(TEXT("Снять некуда"), Hero.Unequip(1));
	Hero = {};
	for (int I=0; I<60; ++I) Hero.Add(EYardItem::Heal);
	int32 Health = 99;
	TestTrue(TEXT("60 доз"), Hero.Count()==60 && !Hero.Add(EYardItem::Heal));
	TestTrue(TEXT("Лечение"), Hero.Heal(Health,100,1) && Hero.Count()==59 && Health==100);
	Health = 50;
	TestFalse(TEXT("Восстановление"), Hero.Heal(Health,100,5));
	TestTrue(TEXT("Подбор"), Hero.Add(EYardItem::Heal) && Hero.Count()==60);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardGridTest, "DED_MOROZ.Hero.Grid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardGridTest::RunTest(const FString& Parameters)
{
	using I = EYardItem;
	FYardHero Hero;
	Hero.Add(I::Hammer);
	const int32 Hammer = Hero.IdAt(0);
	TestTrue(TEXT("Три клетки одного молота"),Hammer > 0 && Hero.IdAt(10)==Hammer && Hero.Origin(20)==0 && Hero.ItemAt(20)==I::Hammer);
	TestTrue(TEXT("Предпросмотр сдвига не перемещает вещь"),Hero.CanTransfer(20,10) && Hero.IdAt(0)==Hammer);
	TestTrue(TEXT("Перенос за нижнюю клетку"),Hero.Transfer(20,10) && Hero.IdAt(0)==0 && Hero.Origin(30)==10 && Hero.IdAt(30)==Hammer);
	Hero.Add(I::Heal);
	const int32 Dose = Hero.IdAt(0);
	TestTrue(TEXT("Обмен на дозу"),Hero.Transfer(10,1) && Hero.Transfer(1,0) && Hero.IdAt(20)==Hammer && Hero.IdAt(1)==Dose);
	Hero.Add(I::Heal);
	TestTrue(TEXT("Вторая доза на пути"),Hero.Transfer(2,11));
	const int32 Before = Hero.Revision;
	TestFalse(TEXT("Две вещи под молотом"),Hero.Transfer(0,1));
	TestFalse(TEXT("Нижняя граница"),Hero.Transfer(0,40));
	TestFalse(TEXT("Пустой источник"),Hero.Transfer(59,0));
	TestFalse(TEXT("Лечение нельзя надеть"),Hero.Transfer(1,60));
	TestTrue(TEXT("Сохранена раскладка"),Before==Hero.Revision && Hero.IdAt(20)==Hammer && Hero.IdAt(1)==Dose && Hero.Count()==2);
	TestTrue(TEXT("Ровно у границы"),Hero.Transfer(0,39) && Hero.IdAt(59)==Hammer);
	Hero.Add(I::Hat);
	TestTrue(TEXT("Шапка ищет первый прямоугольник"),Hero.Origin(23)==2);
	TestFalse(TEXT("Без переноса на новую строку"),Hero.Transfer(2,9));
	TestFalse(TEXT("Обратная сторона обмена выходит за границу"),Hero.Transfer(39,2));
	TestTrue(TEXT("Оружие по-прежнему в углу"),Hero.IdAt(59)==Hammer && Hero.Origin(23)==2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardBagSpaceTest, "DED_MOROZ.Hero.BagSpace",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardBagSpaceTest::RunTest(const FString& Parameters)
{
	using I = EYardItem;
	FYardHero Hero;
	TestTrue(TEXT("Куртка надета"),Hero.Add(I::Coat) && Hero.Quick(0));
	const int32 Coat = Hero.IdAt(61);
	for (int32 N=0; N<60; ++N) Hero.Add(I::Heal);
	int32 Health = 10;
	for (int32 N=0; N<6; ++N)
	{
		Health = 10;
		TestTrue(TEXT("Выбранная доза"),Hero.Heal(Health,100,N*5,11*N) && !Hero.IdAt(11*N));
	}
	Hero.Gold = 5;
	const int32 Before = Hero.Revision;
	TestTrue(TEXT("Шесть свободных клеток"),Hero.Count()==54);
	TestFalse(TEXT("Купить одежду некуда"),Hero.Buy(I::Fur));
	TestFalse(TEXT("Подобрать одежду некуда"),Hero.Add(I::Fur));
	TestFalse(TEXT("Снять одежду некуда"),Hero.Quick(61));
	TestTrue(TEXT("Отказы без потерь"),Hero.Gold==5 && Hero.Revision==Before && Hero.IdAt(61)==Coat && Hero.Count()==54);
	TestTrue(TEXT("По клавише расходуется первая по строкам"),Hero.Heal(Health,100,30) && Hero.IdAt(1)==0 && Hero.Count()==53);

	Hero = {};
	Hero.Add(I::LifeRing);
	Hero.Quick(0);
	const int32 Ring = Hero.IdAt(68);
	for (int32 At : {21,23,25,27,29,31,33,35,37,39})
		TestTrue(TEXT("Расставлены дозы"),Hero.Add(I::Heal) && Hero.Transfer(0,At));
	TestFalse(TEXT("Место разделено дозами"),Hero.Add(I::Fur));
	const int32 LastDose = Hero.IdAt(39);
	TestTrue(TEXT("Уплотнение"),Hero.Sort() && Hero.IdAt(9)==LastDose && Hero.IdAt(68)==Ring && Hero.Count()==10);
	const FYardHero Sorted = Hero;
	TestTrue(TEXT("Повторная сортировка"),Hero.Sort());
	for (int32 At=0; At<70; ++At)
		TestTrue(TEXT("Совпадение экземпляров"),Hero.IdAt(At)==Sorted.IdAt(At));
	TestTrue(TEXT("Освободилось место"),Hero.Add(I::Fur) && Hero.Origin(31)==10);
	Hero.Add(I::Hammer);
	TestTrue(TEXT("Сначала крупные предметы"),Hero.Sort() && Hero.ItemAt(0)==I::Fur && Hero.ItemAt(2)==I::Hammer &&
		Hero.ItemAt(3)==I::Heal && Hero.IdAt(68)==Ring && Hero.Vitality()==3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardWearTest, "DED_MOROZ.Hero.Wear",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardWearTest::RunTest(const FString& Parameters)
{
	using I = EYardItem;
	FYardHero Hero;
	Hero.Gold = 36;
	for (I Item : {I::Hammer,I::Coat,I::Charm,I::Hat,I::Gloves,I::Boots,I::Belt,I::Pants,I::LifeRing,I::LifeRing})
		TestTrue(TEXT("Купить и надеть"),Hero.Buy(Item) && Hero.Quick(0));
	const int32 Left = Hero.IdAt(68);
	const int32 Right = Hero.IdAt(69);
	TestTrue(TEXT("Два независимых кольца"),Left && Right && Left!=Right && Hero.Vitality()==29);
	TestTrue(TEXT("Стоимость комплекта"),Hero.Gold==2);
	TestTrue(TEXT("Бонусы"),Hero.Power()==1 && Hero.StrikeBonus()==1 && Hero.Healing()==25 && FMath::IsNearlyEqual(Hero.DashFactor(),.8f));
	TestTrue(TEXT("Сапоги и ускорение под замедлением"),FMath::IsNearlyEqual(Hero.WalkSpeed(420,true,.6f),315.f,.001f));
	TestTrue(TEXT("Ускорение закончилось"),FMath::IsNearlyEqual(Hero.WalkSpeed(420,false,.6f),264.6f,.001f));
	TestTrue(TEXT("Замедление закончилось"),FMath::IsNearlyEqual(Hero.WalkSpeed(420,false,1),441.f,.001f));
	TestTrue(TEXT("Снять сапоги"),Hero.Quick(65) && Hero.WalkSpeed(420,false,1)==420 && Hero.Quick(0));
	Hero.Add(I::HealRing);
	const int32 Replacement = Hero.IdAt(0);
	TestTrue(TEXT("Явная замена второго кольца"),Hero.Transfer(0,69) && Hero.IdAt(0)==Right && Hero.IdAt(68)==Left &&
		Hero.IdAt(69)==Replacement && Hero.Vitality()==26 && Hero.Healing()==27);
	TestTrue(TEXT("Быстрая замена первого кольца"),Hero.Quick(0) && Hero.IdAt(0)==Left && Hero.IdAt(68)==Right && Hero.IdAt(69)==Replacement);
	TestTrue(TEXT("Снять первое"),Hero.Quick(68) && Hero.Vitality()==23 && Hero.Healing()==27);
	TestTrue(TEXT("Снять второе"),Hero.Transfer(69,59) && Hero.IdAt(59)==Replacement && Hero.Healing()==25);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardSkillTest, "DED_MOROZ.Hero.Skills",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardSkillTest::RunTest(const FString& Parameters)
{
	FYardHero Hero;
	using S = EYardSkill;
	TestTrue(TEXT("Только рывок на Q"),Hero.Bar[4]==S::Dash && !Hero.Points());
	TestFalse(TEXT("Рано"),Hero.Learn(S::Heavy));
	const int32 Experience[] = {0,1,2,4,5,8,9,13,14,15};
	const int32 Levels[] = {1,1,2,2,3,3,4,4,5,5};
	for (int32 I=0; I<10; ++I)
	{
		Hero.Experience=Experience[I];
		TestEqual(FString::Printf(TEXT("Опыт %d"),Experience[I]),Hero.Level(),Levels[I]);
		TestEqual(TEXT("Свободные очки"),Hero.Points(),Levels[I]-1);
		TestFalse(TEXT("Осада без победы"),Hero.CanLearn(S::Siege));
	}
	Hero.Experience=5;
	TestTrue(TEXT("Два порога"), Hero.Level()==3 && Hero.Points()==2);
	TestFalse(TEXT("Предшественник"),Hero.Learn(S::Ward));
	TestTrue(TEXT("Покупка один раз"), Hero.Learn(S::Heavy) && !Hero.Learn(S::Heavy) && Hero.Points()==1);
	TestFalse(TEXT("Нет победы"), Hero.Learn(S::Siege));
	Hero.bArenaWon = true;
	Hero.Experience=15;
	TestTrue(TEXT("Предел"), Hero.Level()==5 && Hero.Points()==3);
	TestTrue(TEXT("Только после назначения"), Hero.Learn(S::Siege) && !Hero.Active(S::Siege));
	TestFalse(TEXT("Неверный тип"),Hero.Assign(S::Siege,0));
	TestTrue(TEXT("Пассивный слот"), Hero.Assign(S::Siege,8) && Hero.Active(S::Siege));
	Hero.Ready[1]=7;
	TestTrue(TEXT("Перенос"),Hero.Assign(S::Heavy,0) && Hero.Assign(S::Dash,0) && Hero.Bar[4]==S::Empty &&
		Hero.Bar[0]==S::Dash && Hero.Learned.Contains(S::Heavy) && Hero.Ready[1]==7);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardSettingsTest, "DED_MOROZ.Hero.Settings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardSettingsTest::RunTest(const FString& Parameters)
{
	FYardHero Hero;
	Hero.Settings.Thresholds = {3,5,7,9};
	Hero.Settings.QuestGold = 8;
	Hero.Settings.QuestXP = 3;
	Hero.Settings.MaulPrice = 8;
	Hero.Settings.MaulDamage = 5;
	Hero.Claim(EYardReward::Speaker);
	TestTrue(TEXT("Настройка награды"), Hero.Gold==8 && Hero.Experience==3 && Hero.Level()==2 && Hero.Next()==2);
	TestTrue(TEXT("Цена и эффект"), Hero.Buy(EYardItem::Maul) && !Hero.Gold && Hero.Equip(0,0) && Hero.Power()==5);
	Hero.Pending = 2;
	TestTrue(TEXT("Срыв после волны"), !Hero.Settle(false,15,60) && !Hero.Pending && !Hero.Gold);
	return true;
}
#endif
