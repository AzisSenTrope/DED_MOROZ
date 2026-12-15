#if WITH_DEV_AUTOMATION_TESTS

#include "YardController.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardMapCollectionTest, "DED_MOROZ.HUD.Map.Collection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardMapCollectionTest::RunTest(const FString& Parameters)
{
	FYardMapCollectionWindow Window;
	TestFalse(TEXT("Нажатие на неподвижную карту не откладывает сборку"), Window.ShouldDelay(0., false));
	TestTrue(TEXT("Камера начала движение"), Window.ShouldDelay(10., true));
	TestTrue(TEXT("Краткий пропуск ввода внутри жеста"), Window.ShouldDelay(10.050, false));
	TestFalse(TEXT("В покое сборка разрешена"), Window.ShouldDelay(10.5, false));

	for (int32 Step = 0; Step < 16; ++Step)
	{
		// Вызовы с большими промежутками моделируют быстрые повторные захваты.
		TestTrue(TEXT("Ведение между захватами"), Window.ShouldDelay(20. + .25 * Step, true));
	}
	TestFalse(TEXT("Повторный захват не продлевает защиту сверх четырёх секунд"), Window.ShouldDelay(24., true));
	TestFalse(TEXT("Продолжающийся жест не лишает движок сборки"), Window.ShouldDelay(24.125, true));
	TestTrue(TEXT("Новое движение после покоя"), Window.ShouldDelay(25., true));

	FYardMapCollectionWindow Capture;
	TestTrue(TEXT("Начало короткого жеста"), Capture.ShouldDelay(0., true));
	Capture.BeginDrag();
	TestTrue(TEXT("После долгого отпускания защита доступна сразу"), Capture.ShouldDelay(10., true));
	for (int32 Step = 1; Step <= 15; ++Step)
	{
		Capture.BeginDrag();
		TestTrue(TEXT("Быстрые перехваты"), Capture.ShouldDelay(10. + .25 * Step, true));
	}
	Capture.BeginDrag();
	TestFalse(TEXT("Перехват на четвёртой секунде не перезапускает отсрочку"), Capture.ShouldDelay(14., true));
	Capture.BeginDrag();
	TestFalse(TEXT("Перехват не сокращает время для сборки"), Capture.ShouldDelay(14.25, true));

	FYardMapCollectionWindow LongDrag;
	bool bAllowed = true;
	int32 Breaks = 0;
	double Since = 0.;
	for (int32 Frame = 0; Frame <= 25 * 120; ++Frame)
	{
		const double Now = Frame / 120.;
		const bool bOpen = !LongDrag.ShouldDelay(Now, true);
		if (bOpen != bAllowed)
		{
			if (bOpen)
			{
				TestTrue(TEXT("Безусловный предел отсрочки"), Now - Since <= 4.);
				++Breaks;
			}
			else if (Breaks > 0)
			{
				TestTrue(TEXT("Движок получает полсекунды на сборку"), Now - Since >= .5);
			}
			Since = Now;
			bAllowed = bOpen;
		}
		if (Frame == 7 * 120)
		{
			TestFalse(TEXT("Во второй части восьмисекундного ведения снова есть защита"), bOpen);
		}
	}
	TestTrue(TEXT("За 25 секунд непрерывного движения сборка разрешена минимум пять раз"), Breaks >= 5);

	// Движение приходит в первый кадр на границе покоя или чуть позже.
	// На предыдущем кадре запрос ещё действовал, даже при смене захвата.
	auto CheckPulses = [](double Step, bool bVariable, bool bRecapture)
	{
		FYardMapCollectionWindow Pulses;
		double FirstRequest = -1.;
		double FirstFree = -1.;
		int32 Pauses = 0;
		const int32 Frames = FMath::RoundToInt(25. / Step);
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			const double Now = 100. + Frame * Step + (bVariable ? (Frame % 7) * .0004 : 0.);
			const bool bMoved = Frame % 60 == 0;
			if (Frame == 0 || (bMoved && bRecapture)) Pulses.BeginDrag();
			if (Pulses.ShouldDelay(Now, bMoved))
			{
				if (FirstRequest < 0.)
				{
					if (!bMoved || (FirstFree >= 0. && Now - FirstFree < .5)) return false;
					FirstRequest = Now;
				}
				if (Now - FirstRequest >= 4.) return false;
			}
			else if (FirstRequest >= 0.)
			{
				if (Now - FirstRequest < 4.) return false;
				FirstFree = Now;
				FirstRequest = -1.;
				++Pauses;
			}
		}
		return Pauses >= 5;
	};
	TestTrue(TEXT("Сдвиг ровно через 500 мс"), CheckPulses(1. / 120., false, false));
	TestTrue(TEXT("Сдвиг через 504 мс"), CheckPulses(.0084, false, false));
	TestTrue(TEXT("Перехват через 504 мс"), CheckPulses(.0084, false, true));
	TestTrue(TEXT("Нерегулярные интервалы между кадрами"), CheckPulses(.0084, true, false));
	TestTrue(TEXT("Перехват при нерегулярных интервалах"), CheckPulses(.0084, true, true));

	FYardMapCollectionWindow SlowFrames;
	for (int32 Frame = 0; Frame < 8; ++Frame)
	{
		SlowFrames.BeginDrag(false);
		TestTrue(TEXT("Перехват в каждом длинном кадре"), SlowFrames.ShouldDelay(.5 * Frame, true));
	}
	SlowFrames.BeginDrag(false);
	TestFalse(TEXT("Долгий кадр не заменяет перерыв для сборки"), SlowFrames.ShouldDelay(4., true));
	SlowFrames.BeginDrag();
	TestFalse(TEXT("После перехвата перерыв остаётся обязательным"), SlowFrames.ShouldDelay(4.499, true));
	TestTrue(TEXT("После полных 500 мс движение защищено снова"), SlowFrames.ShouldDelay(4.5, true));

	FYardMapCollectionWindow Gap;
	for (int32 Step = 0; Step < 16; ++Step) Gap.ShouldDelay(.25 * Step, true);
	TestFalse(TEXT("Перескок срока не пропускает первый свободный кадр"), Gap.ShouldDelay(5., true));
	TestFalse(TEXT("Перезахват не сокращает свободный интервал"), Gap.ShouldDelay(5.375, true));
	TestFalse(TEXT("В покое защита не возобновляется"), Gap.ShouldDelay(5.5, false));
	TestTrue(TEXT("Движение после длинного перерыва"), Gap.ShouldDelay(8., true));
	return true;
}

#endif

