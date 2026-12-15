#include "YardCombatRules.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardCombatDamage, "DED_MOROZ.Combat.Damage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardCombatDamage::RunTest(const FString& Parameters)
{
	using enum EYardKind;
	FYardAttack Strike;
	Strike.CharacterDamage = 13;
	for (const EYardKind Target : {Wall, Gate, Tower, IceTower, Barrier})
	{
		TestEqual(TEXT("Базовый удар"), Strike.Damage(true, Target, false), 2);
		TestEqual(TEXT("Осадный удар"), Strike.Damage(true, Target, true), 3);
		TestEqual(TEXT("Укрепление останавливает снежок без урона"), Strike.Damage(false, Target, false), 0);
	}
	for (const bool bSiege : {false, true})
	{
		TestEqual(TEXT("Громкоговоритель не получает усиленный урон"), Strike.Damage(true, Speaker, bSiege), 2);
		TestEqual(TEXT("Снежок не повреждает громкоговоритель"), Strike.Damage(false, Speaker, bSiege), 0);
		TestEqual(TEXT("Без бонуса против выживающего"), Strike.Damage(true, Survivor, bSiege), 13);
		TestEqual(TEXT("По себе ударить нельзя"), Strike.Damage(true, Santa, bSiege), 0);
		TestEqual(TEXT("Снежок поражает Клауса"), Strike.Damage(false, Santa, bSiege), 13);
		TestEqual(TEXT("Нет допустимой цели"), Strike.Damage(true, None, bSiege), 0);
	}
	Strike.StructureDamage = 4;
	Strike.SpeakerDamage = 5;
	Strike.SiegeBonus = 2;
	TestEqual(TEXT("Настроенная осада рубежа"), Strike.Damage(true, Barrier, true), 6);
	TestEqual(TEXT("Собственный урон по громкоговорителю"), Strike.Damage(true, Speaker, true), 5);
	TestEqual(TEXT("Вариант настройки стены"), Strike.Damage(true, Wall, false), 4);
	TestEqual(TEXT("Здоровье персонажа рассчитывается отдельно"), Strike.Damage(true, Survivor, false), 13);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardCombatTiming, "DED_MOROZ.Combat.Timing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardCombatTiming::RunTest(const FString& Parameters)
{
	FYardAttack Attack;
	Attack.Windup = 0.5f;
	Attack.ContactFraction = 0.5f;
	Attack.Recovery = 0.75f;
	FYardAttackClock Clock;
	TestTrue(TEXT("Первый замах"), Clock.Start(1, Attack));
	TestFalse(TEXT("Замах ещё продолжается"), Clock.Contact(1.249));
	Clock.Cancel();
	TestFalse(TEXT("Прерванный бросок не выпускает снежок"), Clock.Contact(1.25));
	TestTrue(TEXT("После отмены броска атака доступна"), Clock.Start(2, Attack));
	TestFalse(TEXT("Второй замах до контакта запрещён"), Clock.Start(2.1, Attack));
	TestTrue(TEXT("Контакт в заданной фазе замаха"), Clock.Contact(2.25));
	TestFalse(TEXT("Повтор контакта невозможен"), Clock.Contact(2.26));
	Clock.Cancel();
	TestFalse(TEXT("Движение не обнуляет паузу"), Clock.Start(2.999, Attack));
	TestTrue(TEXT("На границе восстановления можно повторить"), Clock.Start(3, Attack));
	TestTrue(TEXT("Кадр пересёк момент контакта"), Clock.Contact(3.28));
	return true;
}
#endif
