#include "YardInputRules.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardRightClick, "DED_MOROZ.Input.RightClick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardRightClick::RunTest(const FString& Parameters)
{
	using namespace YardInput;
	TestTrue(TEXT("HUD выше размещения"), RightClick(true,true,true,true,EHit::Santa) == EOrder::Ignore);
	TestTrue(TEXT("Отмена выше атаки"), RightClick(false,true,true,true,EHit::Santa) == EOrder::CancelPlacement);
	for (EHit Hit : {EHit::Ground,EHit::Santa,EHit::Damaged})
	{
		TestTrue(TEXT("Без исполнителя нет приказа"), RightClick(false,false,false,false,Hit) == EOrder::Ignore);
	}
	for (bool bBuilder : {false,true})
	{
		auto Command = [bBuilder](EHit Hit) { return RightClick(false,false,true,bBuilder,Hit); };
		TestTrue(TEXT("Промах не даёт приказа"), Command(EHit::Miss) == EOrder::Ignore);
		TestTrue(TEXT("Земля и вход"), Command(EHit::Ground) == EOrder::Move);
		TestTrue(TEXT("Атака Клауса"), Command(EHit::Santa) == EOrder::Attack);
		TestTrue(TEXT("Цель не превращается в землю"), Command(EHit::Unavailable) == EOrder::Invalid);
		TestTrue(TEXT("Целое укрепление"), Command(EHit::Full) == EOrder::NoRepair);
		TestTrue(TEXT("Стройка продолжается"), Command(EHit::InProgress) == EOrder::Building);
		TestTrue(TEXT("Повреждение"), Command(EHit::Damaged) == (bBuilder ? EOrder::Repair : EOrder::NeedBuilder));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardDragThreshold, "DED_MOROZ.Input.DragThreshold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardDragThreshold::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("Клик при малом движении"), YardInput::IsMarquee({100,200},{97,197},5));
	TestTrue(TEXT("Диагональ ровно на пороге"), YardInput::IsMarquee({100,200},{97,196},5));
	TestTrue(TEXT("Вертикальная протяжка"), YardInput::IsMarquee({100,200},{100,260},5));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardScroll, "DED_MOROZ.Input.EdgeScroll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardScroll::RunTest(const FString& Parameters)
{
	const FBox2D Limits(FVector2D(-1000,-1400),FVector2D(1000,1400));
	for (int32 FPS : {30,60})
	{
		FVector2D Center(0,0);
		for (int32 i=0; i<FPS; ++i)
		{
			Center = YardInput::Scroll(Center,{1279,360},{1280,720},20,775. / FPS,Limits,true);
		}
		TestTrue(TEXT("За секунду вправо"), Center.Equals({0,775},0.001));
	}
	const FVector2D Start(990,-1390);
	auto Step = [&](FVector2D Cursor, bool bEnabled = true)
	{
		return YardInput::Scroll(Start,Cursor,{1280,720},20,100,Limits,bEnabled);
	};
	TestTrue(TEXT("Оба ограничения в углу"), Step({0,0}) == Limits.GetClosestPointTo({1100,-1500}));
	TestTrue(TEXT("Нет ускорения по диагонали"), FMath::IsNearlyEqual((Step({1279,719})-Start).Size(),100.,0.001));
	TestTrue(TEXT("Курсор в центре"), Step({640,360}) == Start);
	TestTrue(TEXT("Курсор снаружи"), Step({1280,719}) == Start);
	TestTrue(TEXT("Потеря фокуса или жест"), Step({1279,360},false) == Start);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardBuildingSelection, "DED_MOROZ.Input.Buildings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardBuildingSelection::RunTest(const FString& Parameters)
{
	using namespace YardInput;
	auto Pair = [](double Time, FVector2D Point)
	{
		return YardInput::IsDoubleClick(10.,{100,200},Time,Point,.35,8.);
	};
	TestTrue(TEXT("Оба порога включены"),Pair(10.35,{108,200}));
	TestTrue(TEXT("Короткий интервал"),Pair(10.12,{97,205}));
	TestFalse(TEXT("Лишняя миллисекунда"),Pair(10.351,{100,200}));
	TestFalse(TEXT("Лишний пиксель"),Pair(10.35,{100,209}));
	TestFalse(TEXT("Диагональ за пределами"),Pair(10.3,{106,206}));
	for (auto Kind : {EYardKind::Wall, EYardKind::Gate, EYardKind::Tower, EYardKind::IceTower})
	{
		TestTrue(TEXT("Созданное укрепление"), IsBuilding(Kind,1));
		TestFalse(TEXT("Разрушенное укрепление"), IsBuilding(Kind,0));
	}
	for (auto Kind : {EYardKind::None, EYardKind::Repair, EYardKind::Speaker, EYardKind::Barrier})
	{
		TestFalse(TEXT("Не своё укрепление"), IsBuilding(Kind,8));
	}
	const FIntPoint Size(1280,720);
	TestTrue(TEXT("Верхний левый угол"), InViewport({0,0},Size));
	TestTrue(TEXT("Последний пиксель"), InViewport({1279.9,719.9},Size));
	TestFalse(TEXT("Справа"), InViewport({1280,560},Size));
	TestFalse(TEXT("Снизу"), InViewport({640,720},Size));
	TestFalse(TEXT("Слева"), InViewport({-.01,1},Size));
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardDiskTest, "DED_MOROZ.Input.Disk",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FYardDiskTest::RunTest(const FString& Parameters)
{
	using namespace YardInput;
	const FVector2D Center(0,0);
	TestTrue(TEXT("Касание стороны"), TouchesDisk(Center,5,{-2,5},{4,5}));
	TestTrue(TEXT("Угол на круге"), TouchesDisk(Center,5,{3,4},{8,4}));
	TestTrue(TEXT("Точка внутри"), TouchesDisk(Center,5,{1,2},{1,2}));
	TestFalse(TEXT("Зазор"), TouchesDisk(Center,5,{4,5.01},{-4,5.01}));
	TestFalse(TEXT("Пустой угол"), TouchesDisk(Center,5,{4,4},{4,4}));
	return true;
}
#endif
