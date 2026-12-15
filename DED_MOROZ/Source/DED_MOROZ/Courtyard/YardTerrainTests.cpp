#include "YardBuildReserve.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardGradeTest,"DED_MOROZ.Courtyard.Grade",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardGradeTest::RunTest(const FString& Parameters)
{
	FYardBuildSettings Grid;
	const FVector Hill(2800,-3000,200);
	TestEqual(TEXT("Первый двор"),Grid.Terrain.Height(Hill),0.);
	Grid.Terrain.Create(Grid.CellSize);
	const FVector Ray = FVector(.38,.1,-1).GetSafeNormal();
	for (double Sign : {-1.,1.})
	{
		for (int Y : {-3000,-6800})
		{
			const double Level = (Y==-3000 ? 200 : -200)*Sign;
			for (int Offset : {-1,1})
			{
				const FVector Start(Sign*2800+Offset*400,Y,Level);
				const auto Cells = Grid.Cells(EYardKind::Wall,Start,Start+FVector(0,800,0));
				TestEqual(TEXT("Ровный ряд"),Cells.Num(),5);
				for (auto P : Cells)
				{
					TestEqual(TEXT("Опора"),P.Z,Level);
					TestTrue(TEXT("Проекция курсора"),Grid.Terrain.UnderRay(P-Ray*1800,Ray).Equals(P,.001));
				}
				const FVector Ramp(Sign*2800+Offset*1200,Y,Level*.5);
				TestTrue(TEXT("Середина въезда"),Grid.Terrain.IsRamp(Ramp) && Grid.Terrain.Height(Ramp)==Ramp.Z);
				TestTrue(TEXT("Курсор на склоне"),Grid.Terrain.UnderRay(Ramp-Ray*1800,Ray).Equals(Ramp,.001));
				const auto Mid = Grid.Terrain.DiskPlane(Ramp,57.);
				TestTrue(TEXT("Ориентация круга"),FMath::IsNearlyEqual(
					Mid.GetUnitAxis(EAxis::X).Z,-Offset*FMath::Sign(Level)/FMath::Sqrt(10.),.001));
				for (double Radius : {57.,81.})
					for (int Edge : {-300,300})
						for (int Delta : {-40,0,40})
						{
							const auto Disk = Grid.Terrain.DiskPlane(Ramp+FVector(Edge+Delta,0,0),Radius);
							for (double X=-Radius; X<=Radius; X+=3.)
							{
								const FVector P = Disk.TransformPosition(FVector(X,0,0));
								TestTrue(TEXT("Круг над стыком"),P.Z>=Grid.Terrain.Height(P)+4);
							}
						}
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FYardWoodlandTest,"DED_MOROZ.Courtyard.Woodland",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FYardWoodlandTest::RunTest(const FString& Parameters)
{
	FYardTerrain Plan;
	TestTrue(TEXT("Без ландшафта в первом дворе"), Plan.Barriers.IsEmpty() && Plan.Trails.IsEmpty());
	Plan.Create(200);
	Plan.Create(200);
	TestEqual(TEXT("Четыре яруса"),Plan.Terraces.Num(),4);
	TestEqual(TEXT("Шесть полян"),Plan.Glades.Num(),6);
	TestEqual(TEXT("Опушки"),Plan.Timber.Num(),32);
	TestEqual(TEXT("Металл"),Plan.Metal.Num(),12);
	TArray<FIntPoint> Sites = Plan.Glades;
	for (const auto& Area : Plan.Terraces)
		Sites.Add(FIntPoint(Area.Center.X/200,Area.Center.Y/200+2));
	TSet<FIntPoint> Used;
	for (auto P : Sites)
		for (int X=-2; X<=2; ++X)
			for (int Y=-2; Y<=2; ++Y)
			{
				const auto Cell = P+FIntPoint(X,Y);
				TestFalse(TEXT("Независимые площадки"),Used.Contains(Cell));
				Used.Add(Cell);
				TestFalse(TEXT("Нет препятствий"),Plan.Barriers.Contains(Cell) || Plan.Timber.Contains(Cell) ||
					Plan.Metal.Contains(Cell) || Plan.Houses.ContainsByPredicate([Cell](FIntPoint H)
					{ return H.Y==Cell.Y && FMath::Abs(H.X-Cell.X)<=1; }));
			}
	for (auto& Route : Plan.Trails)
		for (int I=1; I<Route.Num(); ++I)
			for (int J=0; J<=40; ++J)
			{
				const FVector2D At = FMath::Lerp(Route[I-1],Route[I],J/40.);
				const auto Cell = (At/200.).IntPoint();
				for (const auto& Terrace : Plan.Terraces)
				{
					const auto D = (At-FVector2D(Terrace.Center)).GetAbs();
					if ((D.Y>Terrace.Lane-20 && FMath::Abs(D.X-Terrace.Half)<20 && D.Y<Terrace.Half) ||
						(D.X<Terrace.Half && FMath::Abs(D.Y-Terrace.Half)<20) ||
						(D.X>Terrace.Half && D.X<Terrace.Half+Terrace.Run && FMath::Abs(D.Y-Terrace.Lane)<20))
					{
						AddError(FString::Printf(TEXT("Дорога утыкается в кромку в %s"),*At.ToString()));
						return false;
					}
				}
				if (Plan.Barriers.Contains(Cell))
				{
					AddError(FString::Printf(TEXT("Дорога проходит сквозь препятствие в %s"),*Cell.ToString()));
					break;
				}
			}
	return true;
}
#endif
