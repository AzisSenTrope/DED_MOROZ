#include "YardMap.h"

#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "YardCharacter.h"
#include "YardController.h"
#include "YardMode.h"
#include "YardStructure.h"

FYardMapProjection::FYardMapProjection(FBox2D Zone, FVector2D Center, double Span, bool bRound)
	: GroundCenter(Zone.GetCenter())
{
	const FVector2D Extent = Zone.GetSize();
	// В круг вписываем всю диагональ, чтобы дальние углы тоже принимали клики.
	Scale = Span / (bRound ? Extent.Size() : Extent.GetMax());
	const FVector2D Half = FVector2D(Extent.Y,Extent.X) * (.5 * Scale);
	Field = FBox2D(Center-Half,Center+Half);
}

FVector2D FYardMapProjection::Project(FVector2D Ground) const
{
	const FVector2D Offset = Ground - GroundCenter;
	return Field.GetCenter() + FVector2D(Offset.Y,-Offset.X) * Scale;
}

TOptional<FVector2D> FYardMapProjection::GroundAt(FVector2D Local) const
{
	if (!Field.IsInsideOrOn(Local)) return {};
	const FVector2D Offset = (Local - Field.GetCenter()) / Scale;
	return GroundCenter + FVector2D(-Offset.Y,Offset.X);
}

namespace YardMap
{
	constexpr int32 Diameter = 246;
	constexpr int32 Radius = Diameter / 2;

	struct FLayout
	{
		bool Hero;
		bool Arena;
		FVector2D Center;
		FYardMapProjection Projection;

		FLayout(FVector2D Size, const AYardController& PC, const AYardMode& Mode)
			: Hero(PC.Active == Mode.Santa)
			, Arena(Hero && Mode.bArena)
			, Center(Hero ? FVector2D(Size.X-44-Radius,22+Radius) : FVector2D(24+Radius,Size.Y-24-Radius))
			, Projection(Arena ? FBox2D(Mode.ArenaCameraMin,Mode.ArenaCameraMax) : FBox2D(Mode.CameraMin,Mode.CameraMax),
				Center, Hero ? 214 : 226, Hero)
		{}
	};

	FColor Rim(FVector2D P, double Edge, bool Hero)
	{
		const double Distance = P.Size();
		const double Y = FMath::Abs(P.Y);
		const double X = FMath::Abs(P.X);
		const double Fold = FMath::Max(0.,1.-FMath::Abs(Distance-102.)/30.);
		const int Glow = FMath::RoundToInt(Fold*Fold*20);
		const FColor Steel(5+Glow/2,15+Glow,27+Glow);
		if (Hero && Edge<12 && FMath::Abs(FMath::Sin(FMath::Atan2(P.Y,P.X)*24))<.17)
			return FColor(195,153,90);

		// Симметричная снежинка на оси и золотые лучи на тёмном поле за пределами карты.
		const double DY = FMath::Abs(Y-(Hero ? 91. : 99.));
		const double Ray = FMath::Abs(.8660254*X-.5*DY);
		if (DY+X<2.8) return FColor(251,215,140);
		if (X*X+DY*DY < (Hero ? 120. : 75.) && (X<.8 || Ray<.7))
			return FColor(133,197,221);
		if (Hero)
		{
			if (FMath::Abs(Distance-107)<.65 || FMath::Abs(Distance-78)<.55)
				return FColor(61,96,116);
			if (X<1 && Y>96) return FColor(246,199,117);
		}
		else
		{
			if (FMath::Abs(Y-99)<1 && X>12 && X<67) return FColor(151,115,74);
			if (FMath::Abs(X-76)*.55+DY<3.2) return FColor(219,180,112);
		}
		return Steel;
	}

	// Неподвижный слой строится один раз для каждого сочетания роли и зоны в этом мире.
	UTexture2D* BuildBackground(const FLayout& Layout, AYardMode& Mode)
	{
		CSV_SCOPED_TIMING_STAT_GLOBAL(YardMapBackground);
		const auto& Map = Layout.Projection;
		const FVector2D Origin = Layout.Center - FVector2D(Radius);
		const FVector2D Half = Map.Field.GetExtent();
		const double Grid = Map.Scale * Mode.Construction.CellSize * (Layout.Arena ? 1 : 5);
		TArray<FColor> Pixels;
		Pixels.SetNumZeroed(Diameter*Diameter);
		for (int32 Y=0; Y<Diameter; ++Y)
		{
			for (int32 X=0; X<Diameter; ++X)
			{
				const FVector2D P = FVector2D(X+.5,Y+.5) - FVector2D(Radius);
				const double R = Layout.Hero ? P.Size() : P.GetAbs().GetMax();
				const double Edge = Radius - R;
				if (Edge < 0) continue;
				FColor& Pixel = Pixels[Y*Diameter+X];
				Pixel = FColor(5,14,24);
				if (Edge < 2) continue;
				if (Edge < 4 || (Edge > 7 && Edge < 8))
				{
					Pixel = P.Y < 0 ? FColor(240,197,124) : FColor(177,124,62);
					continue;
				}
				if (Edge < 7)
				{
					Pixel = P.Y < 0 ? FColor(82,104,121) : FColor(49,67,81);
					continue;
				}
				const double Margin = (Half-P.GetAbs()).GetMin();
				if (Margin < -1)
				{
					Pixel = Rim(P,Edge,Layout.Hero);
					continue;
				}
				if (Margin < 1)
				{
					Pixel = FColor(112,169,189);
					continue;
				}
				const int32 Light = FMath::RoundToInt(21 * (1.-R/Radius)) + ((X*7+Y*11+X*Y)%6);
				Pixel = FColor(8+Light/2,24+Light,42+Light);
				if (!Layout.Arena) Pixel = FColor(30+Light,63+Light,88+Light);
				else if (FMath::Fmod(P.X+Half.X,Grid)<1 || FMath::Fmod(P.Y+Half.Y,Grid)<1)
					Pixel = FColor(40,70,83);
			}
		}

		auto House = [&](const FBox2D& Footprint)
		{
			const FVector2D Center = Map.Project(Footprint.GetCenter()) - Origin;
			const FVector2D Size = Footprint.GetExtent();
			const FVector2D HalfHouse = FVector2D(Size.Y,Size.X) * Map.Scale;
			const FVector2D First = Center-HalfHouse;
			const FVector2D Last = Center+HalfHouse;
			for (int Y=FMath::Max(0,FMath::RoundToInt(First.Y)); Y<FMath::Min(Diameter,FMath::RoundToInt(Last.Y)); ++Y)
				for (int X=FMath::Max(0,FMath::RoundToInt(First.X)); X<FMath::Min(Diameter,FMath::RoundToInt(Last.X)); ++X)
					Pixels[Y*Diameter+X] = X < Center.X ? FColor(160,194,207) : FColor(92,129,150);
		};
		if (Layout.Arena)
		{
			for (TActorIterator<AStaticMeshActor> It(Mode.GetWorld()); It; ++It)
			{
				const FVector At = It->GetActorLocation();
				const FVector Size = It->GetActorScale3D()*100.;
				if (At.Y >= Mode.ArenaCameraMin.Y && FMath::IsNearlyEqual(Size.Z,186.,.1))
					House(FBox2D(FVector2D(At-Size*.5),FVector2D(At+Size*.5)));
			}
		}
		else
		{
			for (const auto& Area : Mode.Construction.Terrain.Terraces)
			{
				const FVector2D At = Map.Project(FVector2D(Area.Center))-Origin;
				const double HalfSize = Area.Half*Map.Scale;
				const double Lane = Area.Lane*Map.Scale;
				const double End = HalfSize+Area.Run*Map.Scale;
				const bool High = Area.Center.Z>0;
				for (int Y=FMath::CeilToInt(At.Y-End); Y<=At.Y+End; ++Y)
					for (int X=FMath::CeilToInt(At.X-HalfSize); X<=At.X+HalfSize; ++X)
					{
						const FVector2D D = (At-FVector2D(X,Y)).GetAbs();
						auto& Pixel = Pixels[Y*Diameter+X];
						if (D.Y>HalfSize && D.X<=Lane) Pixel = High ? FColor(85,139,145) : FColor(72,92,139);
						else if (D.Y<=HalfSize)
						{
							const bool Rimmed = HalfSize-D.GetMax()<1.8 && (D.X>Lane || D.X>D.Y);
							const int Rough = (X*7+Y*11+X*Y)%9;
							Pixel = High ? (Rimmed ? FColor(115+Rough,164+Rough,171+Rough) : FColor(67+Rough,122+Rough,135+Rough)) :
								(Rimmed ? FColor(37+Rough,54+Rough,96+Rough) : FColor(51+Rough,78+Rough,121+Rough));
						}
					}
			}
			const auto& Plan = Mode.Construction.Terrain;
			const double Cell = Mode.Construction.CellSize;
			auto Dot = [&](FVector2D Center, double RadiusPx, FColor Color)
			{
				const auto At = Map.Project(Center)-Origin;
				for (int Y=FMath::CeilToInt(At.Y-RadiusPx); Y<=At.Y+RadiusPx; ++Y)
					for (int X=FMath::CeilToInt(At.X-RadiusPx); X<=At.X+RadiusPx; ++X)
						if ((FVector2D(X,Y)-At).SizeSquared()<=RadiusPx*RadiusPx)
							Pixels[Y*Diameter+X] = Color;
			};
			for (const auto& Terrace : Plan.Terraces)
			{
				const auto Center = FVector2D(Terrace.Center)+FVector2D(0,2*Cell);
				Dot(Center,Cell*Map.Scale*2.7,FColor(142,207,197));
				Dot(Center,Cell*Map.Scale*2.3,Terrace.Center.Z>0 ? FColor(69,134,147) : FColor(54,85,125));
			}
			for (auto P : Plan.Glades)
			{
				Dot(FVector2D(P)*Cell,Cell*Map.Scale*2.7,FColor(142,207,197));
				Dot(FVector2D(P)*Cell,Cell*Map.Scale*2.3,FColor(55,129,133));
			}
			for (const auto& Road : Plan.Trails)
				for (int I=1; I<Road.Num(); ++I)
				{
					const int Steps = FMath::CeilToInt((Road[I]-Road[I-1]).Size()*Map.Scale*2);
					for (int K=0; K<Steps; ++K)
						Dot(FMath::Lerp(Road[I-1],Road[I],K/double(Steps)),1,FColor(182,163,128));
				}
			// Сплошная тень по нижней кромке и свет сверху на всей гряде.
			for (int Pass : {0,1})
				for (const auto& Pair : Plan.Barriers)
				{
					const FVector2D P = FVector2D(Pair.Key)*Cell;
					const int Noise = FMath::Abs(Pair.Key.X*27+Pair.Key.Y*7)%13;
					if (Pass==0)
						Dot(P,Cell*Map.Scale*.73,Pair.Value ? FColor(3,29,36) : FColor(22,28,47));
					else
						Dot(P+FVector2D(43,-12),Cell*Map.Scale*.57,Pair.Value ?
							FColor(6,54+Noise,51+Noise) : FColor(78+Noise,88+Noise,111+Noise));
				}
			for (const FBox2D& Footprint : Mode.CityBlocks) House(Footprint);
		}
		auto* Texture = UTexture2D::CreateTransient(Diameter,Diameter,PF_B8G8R8A8,NAME_None,
			TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)));
		Texture->UpdateResource();
		return Texture;
	}

	// Обрезаем трапецию перспективного обзора по границам поля, включая случай,
	// когда все четыре угла за пределами маленькой арены.
	TArray<FVector2D> View(const FYardMapProjection& Map, AYardController& PC, const FYardTerrain& Terrain)
	{
		FIntPoint Size;
		PC.GetViewportSize(Size.X,Size.Y);
		if (Size.X <= 0 || Size.Y <= 0) return {};
		TArray<FVector2D> Polygon;
		for (FIntPoint Corner : {FIntPoint(0,0),FIntPoint(Size.X,0),Size,FIntPoint(0,Size.Y)})
		{
			FVector Eye, Ray;
			if (!PC.DeprojectScreenPositionToWorld(Corner.X,Corner.Y,Eye,Ray) || Ray.Z >= -UE_SMALL_NUMBER) return {};
			Polygon.Add(Map.Project(FVector2D(Terrain.UnderRay(Eye,Ray))));
		}
		TArray<FVector2D> Cut;
		for (int32 Axis=0; Axis<2; ++Axis)
		{
			for (int32 Side : {-1,1})
			{
				if (Polygon.IsEmpty()) return {};
				const double Limit = Side < 0 ? Map.Field.Min[Axis] : Map.Field.Max[Axis];
				Cut.Reset();
				FVector2D Previous = Polygon.Last();
				for (const FVector2D& Next : Polygon)
				{
					const double A = (Previous[Axis]-Limit)*Side;
					const double B = (Next[Axis]-Limit)*Side;
					if ((A>0) != (B>0)) Cut.Add(Previous+(Next-Previous)*(A/(A-B)));
					if (B<=0) Cut.Add(Next);
					Previous = Next;
				}
				Swap(Cut,Polygon);
			}
		}
		if (!Polygon.IsEmpty())
		{
			const FVector2D First = Polygon[0];
			Polygon.Add(First);
		}
		return Polygon;
	}
}

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
bool FYardMap::MatchesView(FVector2D Size, AYardController& PC, AYardMode& Mode) const
{
	const auto View = YardMap::View(YardMap::FLayout(Size,PC,Mode).Projection,PC,Mode.Construction.Terrain);
	return Painted.Num()>2 && Painted == View;
}
#endif

bool FYardMap::Aim(FVector2D Local, FVector2D Size, AYardController& PC, AYardMode& Mode, EYardMapInput Input) const
{
	if (Mode.bFoundation || Mode.bFinished || !PC.Active || PC.Menu != EYardScreen::None) return false;
	const auto Map = YardMap::FLayout(Size,PC,Mode).Projection;
	const auto Ground = Map.GroundAt(Input==EYardMapInput::Press ? Local : Map.Field.GetClosestPointTo(Local));
	if (!Ground) return false;
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
	if (Input!=EYardMapInput::Move) ++Samples;
	LastLocal = Local;
	LastGround = *Ground;
#endif
	if (Input==EYardMapInput::Move)
	{
		PC.MoveOnMap(*Ground);
	}
	else
	{
		PC.SetFocusPoint(*Ground);
		if (Input==EYardMapInput::Press)
		{
			FIntPoint Viewport;
			PC.GetViewportSize(Viewport.X,Viewport.Y);
			PC.StartMapMotion(Map.Scale * Viewport.X / Size.X);
		}
	}
	return true;
}

void FYardMap::Paint(const FGeometry& Geometry, FSlateWindowElementList& Draw, int32 Layer, AYardController& PC, AYardMode& Mode) const
{
	if (Mode.bFoundation || Mode.bFinished || !PC.Active || PC.Menu != EYardScreen::None) return;
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardMapPaint);
	const YardMap::FLayout Layout(Geometry.GetLocalSize(),PC,Mode);
	const auto& Map = Layout.Projection;
	auto& Texture = Backgrounds[Layout.Arena ? 2 : Layout.Hero ? 1 : 0];
	if (!Texture.IsValid()) Texture.Reset(YardMap::BuildBackground(Layout,Mode));

	const FLinearColor Ink(.001f,.004f,.009f);
	const FLinearColor Friend(.03f,1.f,.72f);
	const FLinearColor Threat(1.f,.065f,.09f);
	const FLinearColor Gold(1.f,.57f,.06f);
	const auto Space = Geometry.ToPaintGeometry();
	const auto* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	auto Box = [&](FVector2D Center, FVector2D Size, FLinearColor Color, const FSlateBrush* Brush=nullptr)
	{
		const auto Rect = Geometry.ToPaintGeometry(FVector2f(Size),FSlateLayoutTransform(FVector2f(Center-Size*.5)));
		FSlateDrawElement::MakeBox(Draw,Layer,Rect,Brush ? Brush : White,ESlateDrawEffect::None,Color);
	};
	auto Line = [&](const TArray<FVector2D>& Points, FLinearColor Color, float Thickness)
	{
		FSlateDrawElement::MakeLines(Draw,Layer,Space,Points,ESlateDrawEffect::None,Color,true,Thickness);
	};
	FSlateBrush Background;
	Background.DrawAs = ESlateBrushDrawType::Image;
	Background.SetResourceObject(Texture.Get());
	Box(Layout.Center,FVector2D(YardMap::Diameter),FLinearColor::White,&Background);

	// Одна и та же проекция для меток, рамки и клика. Статические постройки
	// перечитываем только при оповещении. Движение персонажей видно каждый кадр.
	if (bRefresh)
	{
		Structures.Reset();
		for (TActorIterator<AYardStructure> It(Mode.GetWorld()); It; ++It)
			if (It->Health>0) Structures.Add(*It);
		bRefresh = false;
	}
	const double Cell = Mode.Construction.CellSize*Map.Scale;
	auto Diamond = [&](FVector2D At, FLinearColor Color)
	{
		const FVector2D X(3,0), Y(0,3);
		Line({At-Y,At+X,At+Y,At-X,At-Y},Color,2);
	};
	if (!Layout.Arena)
	{
		for (const auto& Ref : Structures)
		{
			const auto* Part = Ref.Get();
			if (!Part || Part->Health<=0) continue;
			const FVector2D At = Map.Project(FVector2D(Part->GetActorLocation()));
			if (!Map.Field.IsInsideOrOn(At)) continue;
			switch (Part->Kind)
			{
			case EYardKind::Tree:
				Box(At,FVector2D(3,4),Part->Resource.Left ? FLinearColor(.025f,.51f,.20f) : Ink);
				break;
			case EYardKind::Scrap:
				Box(At,FVector2D(5,3),Part->Resource.Left ? FLinearColor(.39f,.79f,1.f) : Ink);
				break;
			case EYardKind::Loot:
				Box(At,FVector2D(3),FLinearColor(.72f,.28f,1.f));
				break;
			case EYardKind::Speaker:
			case EYardKind::Festival:
			case EYardKind::Totem:
				Diamond(At,Gold);
				break;
			case EYardKind::Store:
				Box(At,FVector2D(7,3),Gold);
				Box(At,FVector2D(3,7),Gold);
				break;
			default:
				Box(At,FVector2D(Cell),Part->bOpen ? Ink : !Part->bComplete ? Gold :
					Layout.Hero ? Threat : Friend);
				break;
			}
		}
		const FVector2D Gate = Map.Project(FVector2D(Mode.Entrance));
		Line({Gate+FVector2D(-4,1),Gate+FVector2D(0,-4),Gate+FVector2D(4,1)},FLinearColor::White,2);
	}

	const TArray<FVector2D> Bounds = YardMap::View(Map,PC,Mode.Construction.Terrain);
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
	if (PC.TrackingMap()) Painted = Bounds;
#endif
	if (Bounds.Num()>2)
	{
		Line(Bounds,Ink,3);
		Line(Bounds,FLinearColor(.92f,.97f,1.f,.90f),1.4f);
	}
	auto Unit = [&](const AYardCharacter* Actor, bool Ally)
	{
		if (!IsValid(Actor) || Actor->Health<=0) return;
		const FVector2D Pos = Map.Project(FVector2D(Actor->GetActorLocation()));
		if (!Map.Field.IsInsideOrOn(Pos)) return;
		if (Actor == PC.Active)
		{
			Box(Pos,FVector2D(9),Ink);
			Box(Pos,FVector2D(7),FLinearColor::White);
			Box(Pos,FVector2D(4),Friend);
		}
		else if (Ally) Box(Pos,FVector2D(5),Friend);
		else Line({Pos+FVector2D(-3,2),Pos+FVector2D(0,-3),Pos+FVector2D(3,2)},Threat,3);
	};
	if (Layout.Arena)
	{
		for (const auto& Enemy : Mode.Wave) Unit(Enemy.Get(),false);
	}
	else
	{
		for (const auto& Fighter : Mode.Fighters) Unit(Fighter.Get(),!Layout.Hero);
		for (const auto& Place : Mode.Settlements)
		{
			const auto P = Map.Project(FVector2D(Place.Center));
			const bool Done = Mode.Hero.Claimed.Contains(Place.Reward);
			Box(P,FVector2D(13),Ink);
			if (Done)
				Line({P+FVector2D(-5,0),P+FVector2D(-1,4),P+FVector2D(5,-4)},Friend,2.4f);
			else
			{
				Line({P+FVector2D(0,-5),P+FVector2D(0,1)},Gold,3);
				Box(P+FVector2D(0,4),FVector2D(3),Gold);
			}
		}
		Unit(Mode.Guard.Get(),false);
		Unit(Mode.Survivor,!Layout.Hero);
	}
	if (Layout.Arena == Mode.bArena) Unit(Mode.Santa,Layout.Hero);
	if (!Layout.Hero)
	{
		for (const auto& Selected : PC.SelectedBuildings)
		{
			if (!Selected.IsValid() || !Selected->Rally) continue;
			const FVector2D At = Map.Project(FVector2D(*Selected->Rally));
			const auto Kind = Selected->RallyKind;
			Line({At,At-FVector2D(0,17)},FLinearColor::White,2);
			const auto Center = At+FVector2D(6,-13);
			Box(Center,FVector2D(14,11),Ink);
			if (Kind==EYardKind::Tree) Diamond(Center,FLinearColor(.07f,1.f,.33f));
			else if (Kind==EYardKind::Scrap) Box(Center,FVector2D(7),FLinearColor(.27f,.71f,1.f));
			else Box(Center,FVector2D(11,8),Gold);
		}
	}
}
