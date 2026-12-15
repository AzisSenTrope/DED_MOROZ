#include "YardMap.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "YardController.h"
#include "YardMode.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardMapTest, "DED_MOROZ.HUD.Map.Projection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardMapTest::RunTest(const FString& Parameters)
{
	const FBox2D Yard({-4500,-9500},{4500,2700});
	const FVector2D Center(147,933);
	const FYardMapProjection Square(Yard,Center,244,false);
	TestTrue(TEXT("Северо-западная граница"),Square.Project({4500,-9500}).Equals({25,843}));
	TestTrue(TEXT("Юго-восточная граница"),Square.Project({-4500,2700}).Equals({269,1023}));
	const TOptional<FVector2D> Top = Square.GroundAt({147,843});
	TestTrue(TEXT("Верхняя кромка входит в схему"),Top && Top->Equals({4500,-3400}));
	TestFalse(TEXT("Полоса над рисунком не переносит обзор"),Square.GroundAt({147,842}).IsSet());
	const FYardMapProjection Arena(FBox2D({-500,3100},{500,4900}),Center,220,true);
	TestTrue(TEXT("Арена центрирована"),Arena.Project({0,4000}).Equals(Center));
	TestTrue(TEXT("Угол вписан в окружность"),FMath::IsNearlyEqual(FVector2D::Distance(Arena.Project({500,4900}),Center),110.));
	const TOptional<FVector2D> Start = Arena.GroundAt(Arena.Project({0,3400}));
	TestTrue(TEXT("Клик возвращает реальную точку текущей зоны"),Start && Start->Equals({0,3400}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardMapBrakingTest, "DED_MOROZ.HUD.Map.Braking",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardMapBrakingTest::RunTest(const FString& Parameters)
{
	const auto* Settings = GetDefault<AYardMode>();
	const FBox2D Limits({-4500,-6100},{4500,6100});
	auto Check = [&](double Scale, double Dt, FVector2D Lead, FVector2D Rise, FVector2D Peak,
		FVector2D Brake, double BrakeDt, FVector2D Tail)
	{
		FYardMapMotion Motion{{0,0},{0,0},Scale};
		FVector2D View(0,0);
		auto Move = [&](FVector2D Pixels, double Seconds)
		{
			Motion.Target += Pixels/Scale;
			const FVector2D Before = View;
			View = Motion.Advance(View,Limits,Seconds,Settings->MapSpeedRange,Settings->MapLagSeconds);
			const double Lag = (Motion.Target-View).Size()*Scale;
			TestTrue(TEXT("Без перелёта и задержки свыше 8 мс"),
				(Motion.Target-View).Dot(Pixels)>=-1.e-6 && Lag<=600*.008+1.e-6);
			return (View-Before).Size()*Scale/Seconds;
		};
		Move(Lead,Dt);
		Move(Rise,Dt);
		const double High = Move(Peak,Dt);
		TestTrue(TEXT("Пик быстрого хода сглажен"),High<Peak.Size()/Dt);
		const double Low = Move(Brake,BrakeDt);
		const double End = Move(Tail,Dt);
		AddInfo(FString::Printf(TEXT("Ход камеры на пике и после, пикс/с %.3f, %.3f, %.3f"),High,Low,End));
		TestTrue(TEXT("Вид замедляется вместе с курсором"),Low<=High+.01 && End<=Low+.01);
		Move({0,0},Dt);
		TestTrue(TEXT("При остановке достигнута цель"),View.Equals(Motion.Target));
	};
	// Два фрагмента ручного ведения в осях двора. Начинаем до ускорения.
	constexpr double Dt = .0083334;
	Check(.02387614,Dt,{3,0},{5,0},{11,-3},{9,-2},Dt,{6,-2});
	Check(.02387614,Dt,{1,-4},{1,-5},{1,-9},{1,-6},Dt,{1,-6});
	// Меняем размер карты, направление и интервал замедления.
	for (FVector2D Direction : {FVector2D(0,-1),FVector2D(-.6,.8)})
	for (double Seconds : {.006,.010,.014})
	{
		Check(.016,Seconds,Direction*(450*Seconds),Direction*(650*Seconds),
			Direction*(1250*Seconds),Direction*(1000*.008),.008,Direction*(700*Seconds));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardMapGapsTest, "DED_MOROZ.HUD.Map.Gaps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardMapGapsTest::RunTest(const FString& Parameters)
{
	const auto* Settings = GetDefault<AYardMode>();
	const FBox2D Limits({-200000,-200000},{200000,200000});
	constexpr double Dt = 1. / 120.;
	for (const FVector2D Direction : {FVector2D(0,1), FVector2D(-.6,.8)})
	{
		FYardMapMotion Motion{{0,0},{0,0},.016};
		FVector2D View = FVector2D::ZeroVector;
		auto Move = [&](double Pixels)
		{
			Motion.Target += Direction*(Pixels/Motion.PixelsPerCm);
			const FVector2D Before = View;
			View = Motion.Advance(View,Limits,Dt,Settings->MapSpeedRange,Settings->MapLagSeconds);
			return (View-Before).Dot(Direction)*Motion.PixelsPerCm;
		};
		// После быстрого участка камера снова движется по пикселю через кадр.
		for (double Pixels : {1.,1.,5.,5.}) Move(Pixels);
		for (int32 Cycle = 0; Cycle < 15; ++Cycle)
		{
			Move(1.);
			Move(0.);
		}
		const double BeforeGap = Move(1.);
		const double Gap = Move(0.);
		const double AfterGap = Move(1.);
		AddInfo(FString::Printf(TEXT("Шаги вида после пика %.6f / %.6f / %.6f"), BeforeGap,Gap,AfterGap));
		TestTrue(TEXT("Без почти полной остановки между мелкими сдвигами"), Gap>=.05);
		TestTrue(TEXT("Оба соседних шага движутся к цели"), BeforeGap>0 && AfterGap>0);

		for (int32 I=0; I<3; ++I) Move(0.);
		Move(1.);
		TestTrue(TEXT("После длинной паузы первый пропуск не останавливает вид"), Move(0.)>=.05);
		Move(1.);
		for (int32 I=0; I<4; ++I) Move(0.);
		TestTrue(TEXT("Остановка к первому кадру через 33 мс"), View.Equals(Motion.Target));

		// После ровной серии шаг чуть короче ожидаемого. Следующий
		// отсчёт мыши приходит через кадр.
		Motion = {View,View,.016};
		for (double Pixels : {1.25,1.25,1.}) Move(Pixels);
		const double ShortGap = Move(0.);
		AddInfo(FString::Printf(TEXT("Шаг вида после короткого сдвига %.6f"), ShortGap));
		TestTrue(TEXT("После короткого сдвига вид движется между отсчётами"), ShortGap>=.05);
		TestTrue(TEXT("После пропуска сразу движемся дальше"), Move(1.)>0.);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardMapMotionTest, "DED_MOROZ.HUD.Map.Motion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardMapMotionTest::RunTest(const FString& Parameters)
{
	const auto* Settings = GetDefault<AYardMode>();
	// Длинная прямая вне реальной карты исключает влияние края на разгон.
	const FBox2D Limits({-200000,-200000},{200000,200000});
	const FVector2D Direction(.6,.8);
	constexpr double Scale = .012;
	// Реальный шаг кадра плавает. При 30 пикс/с между отсчётами
	// теряется до трёх кадров, при 180 возможна пачка в три пикселя.
	for (int Speed : {30,180})
	{
		FYardMapMotion Motion{{0,0},{0,0},Scale};
		FVector2D View = FVector2D::ZeroVector;
		double Time = 0, Direct = 0, Filtered = 0;
		int Stops = 0, Pauses = 0;
		for (int I=0; I<160; ++I)
		{
			const double Dt = .007 + (I*7%11)*.0003;
			Time += Dt;
			const double Pixels = Speed==30 ? FMath::FloorToDouble(Time*Speed) : 3.*((I+2)/2);
			const double Step = Pixels-Motion.Target.Dot(Direction)*Scale;
			Motion.Target = Direction*(Pixels/Scale);
			const FVector2D Before = View;
			View = Motion.Advance(View,Limits,Dt,Settings->MapSpeedRange,Settings->MapLagSeconds);
			const double Travel = (View-Before).Dot(Direction)*Scale;
			const double Lag = (Motion.Target-View).Dot(Direction)*Scale;
			TestTrue(TEXT("Переменный шаг без возврата, перелёта и задержки свыше 33 мс"),
				Travel>=-1.e-6 && Lag>=-1.e-6 && Lag<=.033*Speed+1.e-6);
			if (I<16) continue;
			Direct += FMath::Square(Step/Dt-Speed);
			Filtered += FMath::Square(Travel/Dt-Speed);
			Pauses += Step<.0001;
			Stops += Travel<.0001;
		}
		AddInfo(FString::Printf(TEXT("Переменный шаг %d пикс/с, остановок %d -> %d, СКО %.3f -> %.3f"),
			Speed,Pauses,Stops,FMath::Sqrt(Direct/144),FMath::Sqrt(Filtered/144)));
		TestTrue(TEXT("Меньше остановок и ниже отклонение скорости при неравномерном вводе"),
			Stops*2<Pauses && Filtered<Direct);
	}
	// Редкие и частые отсчёты мыши. Время между обновлениями камеры
	// меняется, в один кадр попадают несколько отсчётов.
	double DirectCV = 0, FilteredCV = 0;
	for (int Speed : {600,1000,1500})
	for (int Rate : {125,1000})
	{
		FYardMapMotion Motion{{0,0},{0,0},Scale};
		FVector2D View(0,0);
		double Time = 0, Sum = 0, Squares = 0, Travel = 0, TravelSquares = 0, Delay = 0;
		constexpr int Frames = 120;
		for (int I=0; I<Frames; ++I)
		{
			const double Dt = .008+(I*7%13)*.00023;
			Time += Dt;
			const double Pixels = FMath::RoundToDouble(FMath::FloorToDouble(Time*Rate)*Speed/Rate);
			const double Step = Pixels-Motion.Target.Dot(Direction)*Scale;
			Motion.Target = Direction*(Pixels/Scale);
			const FVector2D Before = View;
			View = Motion.Advance(View,Limits,Dt,Settings->MapSpeedRange,Settings->MapLagSeconds);
			const double Delta = (View-Before).Dot(Direction)*Scale;
			const double Lag = (Motion.Target-View).Dot(Direction)*Scale;
			TestTrue(TEXT("Без остановки, перелёта и задержки старта"),Delta>0 && Lag>=-1.e-6 &&
				((I>0 && Step<20-1.e-6) || View.Equals(Motion.Target)));
			Delay = FMath::Max(Delay,Lag/Speed);
			Sum += Step/Dt;
			Squares += FMath::Square(Step/Dt);
			Travel += Delta/Dt;
			TravelSquares += FMath::Square(Delta/Dt);
		}
		const double Input = FMath::Sqrt(Frames*Squares/(Sum*Sum)-1.);
		const double Output = FMath::Sqrt(Frames*TravelSquares/(Travel*Travel)-1.);
		AddInfo(FString::Printf(TEXT("%d пикс/с, %d Гц, CV %.6f -> %.6f, до %.4f мс"),Speed,Rate,Input,Output,1000*Delay));
		TestTrue(TEXT("Неровный быстрый ход до 8 мс"),Delay<=.008+1.e-6);
		DirectCV += Input;
		FilteredCV += Output;
	}
	TestTrue(TEXT("На неровном быстром ходе средний разброс ниже прямого"),FilteredCV<DirectCV-.001);
	for (int Speed : {600,1000,1500})
	{
		FYardMapMotion Motion{{0,0},{0,0},Scale};
		FVector2D View(0,0);
		auto Move = [&](double Pixels, double Dt)
		{
			Motion.Target += Direction*(Pixels/Scale);
			View = Motion.Advance(View,Limits,Dt,Settings->MapSpeedRange,Settings->MapLagSeconds);
			return View.Equals(Motion.Target);
		};
		for (double Dt : {.008,.012,.007,.010,.009})
			TestTrue(TEXT("Ровный быстрый ход на переменном кадре сразу"),Move(Speed*Dt,Dt));
		TestTrue(TEXT("Быстрый разворот сразу"),Move(-5,.008));
		TestFalse(TEXT("Сглаживание неровного быстрого шага"),Move(-11,.008));
		TestTrue(TEXT("Остановка без инерции"),Move(0,.008));
		TestTrue(TEXT("После остановки сразу"),Move(-5,.008));
		TestFalse(TEXT("Повторный пик"),Move(-11,.008));
		TestTrue(TEXT("Разворот с отставанием сразу"),Move(6,.008));
		TestTrue(TEXT("Перенос с границы 20 пикселей сразу"),Move(20,.008));
	}
	for (int Hz : {30,60,144})
	{
		FYardMapMotion Motion{{0,0},{0,0},Scale};
		FVector2D View(0,0);
		auto Step = [&](double Seconds, double Speed)
		{
			Motion.Target += Direction * (Speed*Seconds/Scale);
			const FVector2D Before = View;
			View = Motion.Advance(View,Limits,Seconds,Settings->MapSpeedRange,Settings->MapLagSeconds);
			const double Lag = (Motion.Target-View).Dot(Direction)*Scale;
			TestTrue(TEXT("Без обратного хода и перелёта"), (View-Before).Dot(Direction)>=0 && Lag>=-1.e-6);
			TestTrue(TEXT("В пределах допустимой задержки"), Lag <= Speed*.033 + 1.e-6);
			if (Speed==600) TestTrue(TEXT("Быстрый ход сразу"),View.Equals(Motion.Target));
			return (View-Before).Size()*Scale - Speed*Seconds;
		};
		Step(1./Hz,15);
		for (int Sign : {1,-1})
		{
			double MaxExtra = 0, MaxDifference = 0;
			for (int I=1; I<=Hz; ++I)
			{
				const double Speed = 15 + 585. * (Sign>0 ? I : Hz-I)/Hz;
				const double Difference = Step(1./Hz,Speed);
				MaxExtra = FMath::Max(MaxExtra,Difference);
				MaxDifference = FMath::Max(MaxDifference,FMath::Abs(Difference));
			}
			AddInfo(FString::Printf(TEXT("%d Гц, %s, максимум %.6f пикселя"),Hz,Sign>0 ? TEXT("разгон") : TEXT("торможение"),MaxExtra));
			TestTrue(TEXT("Переход между скоростями"), MaxExtra<=.25 + 1.e-6);
			TestTrue(TEXT("Плавное изменение отставания в обе стороны"), MaxDifference<=.25 + 1.e-6);
		}
		for (double Dt : {1./Hz,.025,1./Hz,.040,1./Hz}) Step(Dt,15);
		const double Last = View.Dot(Direction);
		Motion.Target -= Direction*(.01/Scale);
		View = Motion.Advance(View,Limits,1./Hz,Settings->MapSpeedRange,Settings->MapLagSeconds);
		TestTrue(TEXT("Разворот внутри зазора"),View.Dot(Direction)<=Last);
		Step(.033,0);

		// В №20 камера повторяла шаг входа. Пропуски входят в период и в среднюю скорость.
		TArray<TArray<int>> Patterns{{1,0}, {2,0}, {2,1,0}, {3,0}, {3,0,0}, {2,0,0,0},
			{1,1,2,0}, {1,2,1,0}, {1,2}};
		if (Hz==30 || Hz==60)
		{
			Patterns.Add({5,0});
			Patterns.Add({4,5,0,0});
			Patterns.Add({5,4,0,0});
			Patterns.Add({2,3});
		}
		if (Hz==30) Patterns.Add({1,1,0,0,0});
		for (int Speed : {7,8,9})
		{
			TArray<int>& Pattern = Patterns.AddDefaulted_GetRef();
			for (int I=0; I<Hz; ++I)
				Pattern.Add(((I+1)*Speed+Hz-1)/Hz-(I*Speed+Hz-1)/Hz);
		}
		for (const TArray<int>& Pattern : Patterns)
		{
			Motion = {{0,0},{0,0},Scale};
			View = FVector2D::ZeroVector;
			double Mean = 0;
			FString Name;
			for (int Pixels : Pattern)
			{
				Mean += Pixels;
				Name += FString::FromInt(Pixels);
			}
			Mean /= Pattern.Num();
			double InputVariance = 0, ViewVariance = 0, MaxDelay = 0;
			for (int Cycle=0; Cycle<12; ++Cycle)
			{
				for (int Pixels : Pattern)
				{
					const FVector2D Before = View;
					Motion.Target += Direction*(Pixels/Scale);
					View = Motion.Advance(View,Limits,1./Hz,Settings->MapSpeedRange,Settings->MapLagSeconds);
					const double Lag = (Motion.Target-View).Dot(Direction)*Scale;
					const double Delta = (View-Before).Dot(Direction)*Scale;
					TestTrue(TEXT("Прямая с пропусками без возврата или перелёта"),Delta>=-1.e-6 && Lag>=-1.e-6);
					MaxDelay = FMath::Max(MaxDelay,Lag/(Mean*Hz));
					if (Cycle<2) continue;
					InputVariance += FMath::Square(Pixels-Mean);
					ViewVariance += FMath::Square(Delta-Mean);
				}
			}
			const double ScaleCV = 1./(Mean*FMath::Sqrt(10.*Pattern.Num()));
			const double Direct = FMath::Sqrt(InputVariance)*ScaleCV;
			const double Filtered = FMath::Sqrt(ViewVariance)*ScaleCV;
			AddInfo(FString::Printf(TEXT("%d Гц, %s, CV %.6f -> %.6f, до %.4f мс"),Hz,*Name,Direct,Filtered,MaxDelay*1000));
			TestTrue(TEXT("При пропусках разброс снижен"),Filtered<Direct-.001);
			TestTrue(TEXT("При пропусках задержка до 33 мс"),MaxDelay<=.033+1.e-6);
			if (Hz==144 && Pattern.Num()==2 && Pattern[0]==2)
			{
				const auto Sparse = Motion;
				const auto Start = View;
				for (int Speed : {300,400,580})
				{
					Motion = Sparse;
					View = Start;
					const double Extra = Step(1./Hz,Speed);
					AddInfo(FString::Printf(TEXT("После 2/0 к %d пикс/с, превышение %.6f"),Speed,Extra));
					TestTrue(TEXT("После редких отсчётов быстрый ход сразу"),View.Equals(Motion.Target) && Extra<=.25+1.e-6);
				}
			}
			if (Hz==60 && Pattern.Num()==2 && Pattern[0]==5)
			{
				// Первый шаг такой же, как при редком вводе. Второй показывает смену ритма.
				Step(1./Hz,300);
				TestTrue(TEXT("Смена ритма без скачка"),Step(1./Hz,300)<=.25+1.e-6);
				TestTrue(TEXT("Непрерывный ход сразу"),View.Equals(Motion.Target));
			}
		}
		// Варьируем фазу пропуска отдельно от фазы пика. Сравнение за целые
		// периоды исключает вклад незавершённого шага в разброс скорости.
		int32 Series = 0;
		double WorstGrowth = -1., LongestDelay = 0;
		FString WorstSeries;
		auto CheckSeries = [&](const TArray<double>& Steps)
		{
			Motion = {{0,0},{0,0},Scale};
			View = FVector2D::ZeroVector;
			double Mean = 0;
			for (double Pixels : Steps) Mean += Pixels;
			Mean /= Steps.Num();
			double InputVariance = 0, ViewVariance = 0;
			for (int Cycle=0; Cycle<12; ++Cycle)
			for (double Pixels : Steps)
			{
				const FVector2D Before = View;
				Motion.Target += Direction*(Pixels/Scale);
				View = Motion.Advance(View,Limits,1./Hz,Settings->MapSpeedRange,Settings->MapLagSeconds);
				const double Lag = (Motion.Target-View).Dot(Direction)*Scale;
				const double Delta = (View-Before).Dot(Direction)*Scale;
				if (Delta< -1.e-6 || Lag< -1.e-6) AddError(TEXT("Возврат или перелёт при повторении пика"));
				LongestDelay = FMath::Max(LongestDelay,Lag/(Mean*Hz));
				if (Cycle<2) continue;
				InputVariance += FMath::Square(Pixels-Mean);
				ViewVariance += FMath::Square(Delta-Mean);
			}
			const double Growth = (FMath::Sqrt(ViewVariance)-FMath::Sqrt(InputVariance))/(Mean*FMath::Sqrt(10.*Steps.Num()));
			if (Growth>WorstGrowth)
			{
				WorstSeries.Reset();
				for (double Pixels : Steps) WorstSeries += FString::Printf(TEXT("%.3f/"),Pixels);
				WorstGrowth = Growth;
			}
			++Series;
		};
		if (Hz==144)
		{
			CheckSeries({1,1,2.01,0});
			CheckSeries({1,1,2.02,0});
			CheckSeries({.95,.95,2.1,0});
			CheckSeries({0,0,1,1,3});
		}
		const double Limit = Settings->MapSpeedRange.Y/Hz;
		// Последний короткий промежуток не предсказывает длину всей пачки.
		for (int Length=5; Length<=12; ++Length)
		for (int First=0; First<Length; ++First)
		for (int Second=First+1; Second<Length; ++Second)
		for (int Gap=0; Gap<Length; ++Gap)
		{
			if (Gap==First || Gap==Second) continue;
			TArray<double> Steps;
			Steps.Init(1.,Length);
			Steps[Gap] = 0;
			Steps[First] = Steps[Second] = FMath::CeilToDouble(Limit);
			CheckSeries(Steps);
		}
		for (int Length : {17,23,31,37,53,71,79})
		{
			if (Length>Hz*.55) continue;
			for (int Gap=0; Gap<Length-1; ++Gap)
			{
				TArray<double> Steps;
				Steps.Init(Limit*.45,Length);
				Steps[Gap] = 0;
				Steps.Last() = Limit+.01;
				CheckSeries(Steps);
			}
		}
		for (int Length=3; Length<=16; ++Length)
		for (int Peak=0; Peak<Length; ++Peak)
		for (int Gap=0; Gap<Length; ++Gap)
		for (double High : {FMath::FloorToDouble(Limit),Limit-.01,Limit+.01,FMath::CeilToDouble(Limit)})
		for (double Low : {1.,FMath::FloorToDouble(Limit/2),Limit*.47})
		{
			if (Gap==Peak) continue;
			TArray<double> Steps;
			Steps.Init(Low,Length);
			Steps[Gap] = 0;
			Steps[Peak] = High;
			CheckSeries(Steps);
			// Между пиками шаги также могут отличаться друг от друга.
			for (int I=0; I<Length; ++I)
				if (I!=Peak && I!=Gap) Steps[I] *= 1.25-.125*(I%5);
			CheckSeries(Steps);
		}
		AddInfo(FString::Printf(TEXT("%d Гц, серий %d, прирост CV до %.8f (%s), до %.4f мс"),
			Hz,Series,WorstGrowth,*WorstSeries,1000*LongestDelay));
		TestTrue(TEXT("При повторении пика у границы быстрого хода разброс снижен"),WorstGrowth<0);
		TestTrue(TEXT("Пик не увеличивает задержку сверх 33 мс"),LongestDelay<=.033+1.e-6);
		// Входим по диагонали. Дальше одна ось ограничена, на другой
		// повторяется пик с пропуском до или после него.
		const double Low = Hz==60 ? 2 : 1;
		const double High = Hz==30 ? 9.8 : Hz==60 ? 5 : 2.02;
		for (int Axis : {0,1})
		for (int Sign : {-1,1})
		for (int Gap : {2,3})
		{
			const int Free = 1-Axis;
			const double Edge = Sign*Limits.Max[Axis];
			View = FVector2D::ZeroVector;
			View[Axis] = Edge-Sign/Scale;
			Motion = {View,View,Scale};
			auto Move = [&](double Normal,double Along)
			{
				const double Before = View[Free];
				Motion.Target[Axis] = Normal;
				Motion.Target[Free] += Along/Scale;
				Motion.Target = Limits.GetClosestPointTo(Motion.Target);
				View = Motion.Advance(View,Limits,1./Hz,Settings->MapSpeedRange,Settings->MapLagSeconds);
				if (FMath::Abs(Normal-Edge)<.001 || Sign*Normal>Sign*Edge)
					TestTrue(TEXT("На границе зафиксирована ограниченная ось"),View[Axis]==Motion.Target[Axis]);
				return (View[Free]-Before)*Scale;
			};
			Move(Edge+Sign,1);
			const double Mean = (2*Low+High)/4;
			double Direct = 0, Filtered = 0;
			for (int I=0; I<32; ++I)
			{
				const double Pixels = I%4<2 ? Low : I%4==Gap ? 0 : High;
				const double Delta = Move(Edge-Sign*(I%2)*1.e-8,Pixels);
				const double Lag = (Motion.Target[Free]-View[Free])*Scale;
				TestTrue(TEXT("Вдоль края без возврата, перелёта и задержки свыше 33 мс"),
					Delta>=-1.e-6 && Lag>=-1.e-6 && Lag<=.033*Mean*Hz+1.e-6);
				if (I<8) continue;
				Direct += FMath::Square(Pixels-Mean);
				Filtered += FMath::Square(Delta-Mean);
			}
			TestTrue(TEXT("Вдоль края разброс снижен"),Filtered<Direct);
			Move(Edge,-600./Hz);
			TestTrue(TEXT("Разворот вдоль края сразу"),View.Equals(Motion.Target));
			for (int Pass : {1,-1,1})
			{
				Move(Edge,Pass*3*Limits.Max[Free]*Scale);
				TestTrue(TEXT("Угол сразу"),View.Equals(Motion.Target));
				Move(Edge-Sign*600./(Scale*Hz),-Pass*600./Hz);
				TestTrue(TEXT("Возврат с угла по диагонали сразу"),View.Equals(Motion.Target));
			}
		}
		if (Hz==144)
		{
			for (double Pixels : {1.,1.8,2.})
			{
				Motion = {{0,0},{0,0},Scale};
				View = FVector2D::ZeroVector;
				double InputVariance = 0, ViewVariance = 0;
				const double Mean = Pixels*125/Hz;
				for (int I=0; I<2*Hz; ++I)
				{
					const double Delta = Pixels*((I+1)*125/Hz-I*125/Hz);
					const auto Before = View;
					Motion.Target += Direction*(Delta/Scale);
					View = Motion.Advance(View,Limits,1./Hz,Settings->MapSpeedRange,Settings->MapLagSeconds);
					if (I<Hz) continue;
					InputVariance += FMath::Square(Delta-Mean);
					ViewVariance += FMath::Square((View-Before).Dot(Direction)*Scale-Mean);
				}
				AddInfo(FString::Printf(TEXT("125 Гц, %.1f пикселя, CV %.6f -> %.6f"),Pixels,
					FMath::Sqrt(InputVariance/Hz)/Mean,FMath::Sqrt(ViewVariance/Hz)/Mean));
				TestTrue(TEXT("Мышь 125 Гц при 144 Гц без роста разброса"),ViewVariance<=InputVariance+1.e-6);
			}
		}
		// Равномерная прямая с округлением положения до целого пикселя.
		// События приходят в разной фазе относительно обновления камеры.
		int32 Runs = 0;
		double WorstCV = 0, WorstDelay = 0;
		FString WorstLine;
		for (int Rate : {Hz,100,125,250,500,1000})
		for (int PollPhase=0; PollPhase<4; ++PollPhase)
		for (int PixelPhase=0; PixelPhase<4; ++PixelPhase)
		for (int Speed=1; Speed<=300; ++Speed)
		{
			Motion = {{0,0},{0,0},Scale};
			View = FVector2D::ZeroVector;
			const double Mean = double(Speed)/Hz;
			double InputVariance = 0, ViewVariance = 0;
			auto Position = [&](int Frame)
			{
				const int Events = (Frame*Rate+PollPhase*Hz/4)/Hz;
				return (Events*Speed+PixelPhase*Rate/4)/Rate;
			};
			for (int Frame=1; Frame<=2*Hz; ++Frame)
			{
				const FVector2D Before = View;
				const int Pixels = Position(Frame)-Position(Frame-1);
				Motion.Target += Direction*(Pixels/Scale);
				View = Motion.Advance(View,Limits,1./Hz,Settings->MapSpeedRange,Settings->MapLagSeconds);
				if (Frame<=Hz) continue;
				InputVariance += FMath::Square(Pixels-Mean);
				ViewVariance += FMath::Square((View-Before).Dot(Direction)*Scale-Mean);
				WorstDelay = FMath::Max(WorstDelay,(Motion.Target-View).Dot(Direction)*Scale/Speed);
			}
			const double Growth = (FMath::Sqrt(ViewVariance/Hz)-FMath::Sqrt(InputVariance/Hz))/Mean;
			if (Growth>WorstCV)
			{
				WorstCV = Growth;
				WorstLine = FString::Printf(TEXT("%d пикс/с, %d событий/с, фазы %d и %d"),Speed,Rate,PollPhase,PixelPhase);
			}
			++Runs;
		}
		AddInfo(FString::Printf(TEXT("%d Гц, прямых %d, прирост CV до %.8f, до %.4f мс"),Hz,Runs,WorstCV,1000*WorstDelay));
		if (!WorstLine.IsEmpty()) AddInfo(WorstLine);
		TestTrue(TEXT("При округлении разброс не растёт"),WorstCV<=.0001);
		TestTrue(TEXT("При округлении задержка до 33 мс"),WorstDelay<=.033+1.e-6);
		// В реальном окне мышь меняет пиксель по каждой оси отдельно.
		// Соседние события по X и Y возможны даже на медленной прямой.
		int Diagonals = 0;
		double DiagonalDelay = 0, DiagonalGrowth = -1.;
		for (int Speed : {7,8,9,15})
		for (int Rate : {Hz,125,1000})
		for (FVector2D Path : {FVector2D(.8,.6),FVector2D(.6,.8),FVector2D(3,-1).GetSafeNormal(),
			FVector2D(-1,1).GetSafeNormal(),FVector2D(-1,-5).GetSafeNormal()})
		for (int PhaseX=0; PhaseX<4; ++PhaseX)
		for (int PhaseY=0; PhaseY<4; ++PhaseY)
		{
			Motion = {{0,0},{0,0},Scale};
			View = FVector2D::ZeroVector;
			double InputVariance = 0, ViewVariance = 0;
			for (int Frame=1; Frame<=5*Hz; ++Frame)
			{
				const double Time = double(Frame*Rate/Hz)/Rate;
				const FVector2D P = Path*(Time*Speed)+FVector2D(PhaseX*.25,PhaseY*.25);
				const FVector2D Before = View, Prior = Motion.Target;
				Motion.Target = FVector2D(FMath::FloorToDouble(P.X),FMath::FloorToDouble(P.Y))/Scale;
				View = Motion.Advance(View,Limits,1./Hz,Settings->MapSpeedRange,Settings->MapLagSeconds);
				const double Lag = (Motion.Target-View).Dot(Path)*Scale;
				DiagonalDelay = FMath::Max(DiagonalDelay,Lag/Speed);
				if (Frame<=2*Hz) continue;
				const double Mean = double(Speed)/Hz;
				InputVariance += FMath::Square((Motion.Target-Prior).Dot(Path)*Scale-Mean);
				ViewVariance += FMath::Square((View-Before).Dot(Path)*Scale-Mean);
			}
			DiagonalGrowth = FMath::Max(DiagonalGrowth,ViewVariance-InputVariance);
			++Diagonals;
		}
		AddInfo(FString::Printf(TEXT("%d Гц, диагоналей %d, добавка до %.4f мс"),Hz,Diagonals,1000*DiagonalDelay));
		TestTrue(TEXT("Независимое округление осей до 33 мс"),DiagonalDelay<=.033+1.e-6);
		TestTrue(TEXT("Независимое округление осей со снижением разброса"),DiagonalGrowth<0);
		for (int Speed : {300,400,500,580})
		{
			for (int Gap : {1,2,3,FMath::CeilToInt32(.05*Hz)})
			{
				for (int LeadSpeed : {0,60,Speed})
				{
					Motion = {{0,0},{0,0},Scale};
					View = FVector2D::ZeroVector;
					if (LeadSpeed) for (int I=0; I<4; ++I) Step(1./Hz,LeadSpeed);
					for (int I=0; I<Gap; ++I) Step(1./Hz,0);
					double MaxExtra = 0;
					for (int I=0; I<3; ++I)
					{
						MaxExtra = FMath::Max(MaxExtra,Step(1./Hz,Speed));
						TestTrue(TEXT("Быстрый старт после паузы сразу"),View.Equals(Motion.Target));
					}
					TestTrue(TEXT("Без скачка после паузы"),MaxExtra<=.25+1.e-6);
				}
			}
		}
		for (int Gap : {1,Hz/5})
		{
			for (int I=0; I<Gap; ++I) Step(1./Hz,0);
			Step(1./Hz,600);
			for (int I=0; I<Gap; ++I) Step(1./Hz,0);
			Step(1./Hz,20.*Hz);
			TestTrue(TEXT("Перенос после паузы сразу"),View.Equals(Motion.Target));
		}
		for (int FastCount : {0,8})
		{
			Motion = {{0,0},{0,0},Scale};
			View = FVector2D::ZeroVector;
			if (FastCount==0) Step(1./Hz,24.*Hz);
			else for (int I=0; I<FastCount; ++I) Step(1./Hz,600);
			double FirstSmooth = -1.;
			for (int I=0; I<Hz; ++I)
			{
				Step(1./Hz,I%2 ? 0 : Hz);
				if (FirstSmooth<0 && !View.Equals(Motion.Target)) FirstSmooth = double(I)/Hz;
			}
			AddInfo(FString::Printf(TEXT("%d Гц, 1/0 после %s, первый сглаженный шаг через %.2f мс"),
				Hz,FastCount ? TEXT("600 пикс/с") : TEXT("переноса"),FirstSmooth*1000));
			TestTrue(TEXT("После переноса или быстрого хода сглаживание возвращается"),FirstSmooth>=0 && FirstSmooth<.2);
		}
	}
	return true;
}
#endif
