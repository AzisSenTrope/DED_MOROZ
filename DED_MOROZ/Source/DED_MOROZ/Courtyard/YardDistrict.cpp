#include "YardMode.h"
#include "Components/BoxComponent.h"
#include "NavAreas/NavArea_Null.h"
#include "YardBuildVisual.h"
#include "Components/WidgetComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"

void AYardMode::ExpandCourtyard()
{
	const double Cell = Construction.CellSize;
	const FVector2D HalfCell(Cell * .5);
	const FVector2D Center(0, -17 * Cell);
	const FVector2D Size(45 * Cell, 61 * Cell);
	const FVector2D OldSize = CameraMax - CameraMin;
	CameraMin = Center - Size * .5;
	CameraMax = Center + Size * .5;
	Construction.BuildMin = CameraMin + HalfCell;
	Construction.BuildMax = CameraMax - HalfCell;
	Construction.Terrain.Create(Cell);
	YardNavMin = FVector(CameraMin,-400);
	YardNavMax = FVector(CameraMax,600);

	// У тестового уровня один объём на обе зоны. Расширяем только в игровом мире.
	for (TActorIterator<ANavMeshBoundsVolume> It(GetWorld()); It; ++It)
	{
		It->GetRootComponent()->SetMobility(EComponentMobility::Movable);
		It->SetActorLocation(FVector(0, (CameraMin.Y + ArenaCameraMax.Y) * .5, 100));
		It->SetActorScale3D(FVector(Size.X / Cell + 2, (ArenaCameraMax.Y-CameraMin.Y)/Cell + 2, 7));
		if (auto* Nav = UNavigationSystemV1::GetCurrent(GetWorld())) Nav->OnNavigationBoundsUpdated(*It);
	}

	// Старый пол, бортики, снежные шапки бортиков и разметка определяются по размеру.
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		const FVector Point = It->GetActorLocation();
		if (Point.Y >= ArenaCameraMin.Y) continue;
		const FVector Extent = It->GetActorScale3D() * 100;
		const UStaticMesh* Shape = It->GetStaticMeshComponent()->GetStaticMesh();
		const bool OldTree = Shape && (Shape->GetFName()==TEXT("Cone") || Extent.Equals({42,42,224},.1));
		if (Extent.X >= OldSize.X-1 || Extent.Y >= OldSize.Y-1 || OldTree) It->Destroy();
		else if (FMath::IsNearlyEqual(Extent.Z,186.,.1))
			CityBlocks.Add(FBox2D(FVector2D(Point-Extent*.5),FVector2D(Point+Extent*.5)));
	}

	AActor* District = GetWorld()->SpawnActor<AActor>();
	TMap<FName,UInstancedStaticMeshComponent*> Pieces;
	auto Box = [&](const TCHAR* Color, FVector At, FVector Dimensions, bool Solid=false, FRotator Rotation=FRotator::ZeroRotator, bool Fence=false, const TCHAR* Form=TEXT("Cube"))
	{
		auto*& Mesh = Pieces.FindOrAdd(FName(*(FString(Color)+Form),Fence ? 2 : Solid ? 1 : 0));
		if (!Mesh)
		{
			Mesh = NewObject<UInstancedStaticMeshComponent>(District);
			const TCHAR* Path = FName(Form)==TEXT("Cone") ? TEXT("/Game/Courtyard/SM_FirLayer.SM_FirLayer") : nullptr;
			Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Path ? Path : *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Form,Form)));
			if (FName(Color)==TEXT("Winter")) Mesh->SetMaterial(0,GroundMaterial);
			else Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,
				*FString::Printf(TEXT("/Game/Courtyard/MI_%s.MI_%s"),Color,Color)));
			Mesh->SetCollisionProfileName(Solid ? TEXT("BlockAll") : TEXT("NoCollision"));
			Mesh->SetCanEverAffectNavigation(Solid);
			Mesh->SetGenerateOverlapEvents(false);
			Mesh->SetCastShadow(Solid);
			// Тонкая разметка и оконные переплёты не должны занимать атлас непрямого света.
			Mesh->SetAffectDistanceFieldLighting(Solid);
			Mesh->SetVisibleInRayTracing(Solid);
			if (Fence)
			{
				// Кромка удерживает капсулу и перекрывает контакт в обе стороны.
				Mesh->SetVisibility(false);
				Mesh->SetCastShadow(false);
				Mesh->SetVisibleInRayTracing(false);
				Mesh->SetAffectDistanceFieldLighting(false);
				Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
			}
			Mesh->RegisterComponent();
		}
		Mesh->AddInstance(FTransform(Rotation,At,Dimensions/100.),true);
	};
	// Режем старый пол по границам площадок и дорог. Над низинами не остаётся коллизии.
	PaintGround(*District);
	TArray<double> Cuts[2] = {{CameraMin.X,CameraMax.X},{CameraMin.Y,CameraMax.Y}};
	for (const auto& Area : Construction.Terrain.Terraces)
		for (int Side : {-1,1})
		{
			Cuts[0].AddUnique(Area.Center.X+Side*Area.Half);
			Cuts[0].AddUnique(Area.Center.X+Side*(Area.Half+Area.Run));
			Cuts[1].AddUnique(Area.Center.Y+Side*Area.Half);
			Cuts[1].AddUnique(Area.Center.Y+Side*Area.Lane);
		}
	Cuts[0].Sort();
	Cuts[1].Sort();
	for (int X=1; X<Cuts[0].Num(); ++X)
		for (int Y=1; Y<Cuts[1].Num(); ++Y)
		{
			const FVector2D A(Cuts[0][X-1],Cuts[1][Y-1]), B(Cuts[0][X],Cuts[1][Y]);
			const FVector Mid((A+B)*.5,0);
			if (Construction.Terrain.Height(Mid)!=0) continue;
			Box(TEXT("Winter"),Mid-FVector(0,0,152),FVector(B-A,304),true);
		}

	for (const auto& Area : Construction.Terrain.Terraces)
	{
		const auto C = Area.Center;
		const double H=Area.Half, W=Area.Lane, L=Area.Run, Top=FMath::Max(0.,C.Z);
		Box(TEXT("Winter"),C-FVector(0,0,152),FVector(2*H,2*H,304),true);

		// Блокирующая кромка остаётся на точной границе игровой высоты.
		auto Edge = [&](FVector Along, FVector Start, double Length)
		{
			const auto Across = FVector::CrossProduct(Along,FVector::UpVector).GetAbs();
			const auto Middle = Start+Along*(Length*.5);
			Box(TEXT("Roof"),Middle+FVector(0,0,Top),Along*Length+Across*3+FVector(0,0,300),true,FRotator::ZeroRotator,true);
		};
		for (int Side : {-1,1})
		{
			Edge(FVector::ForwardVector,FVector(C.X-H,C.Y+Side*H,0),2*H);
			const double EndX=C.X+Side*H;
			Edge(FVector::RightVector,FVector(EndX,C.Y-H,0),H-W);
			Edge(FVector::RightVector,FVector(EndX,C.Y+W,0),H-W);

			const auto Mid = C+FVector(Side*L*.5+Side*H,0,-C.Z*.5);
			const auto Turn = FVector(L,0,-Side*C.Z).Rotation();
			const auto Normal = Turn.RotateVector(FVector::UpVector);
			const double Span = FMath::Sqrt(L*L+C.Z*C.Z);
			Box(TEXT("Winter"),Mid-Normal*116,FVector(Span,2*W,232),true,Turn);
			for (int Lip : {-1,1})
				Box(TEXT("Roof"),Mid+FVector(0,Lip*W,0),FVector(L,3,540),true,FRotator::ZeroRotator,true);
		}
	}
	for (int32 Axis=0; Axis<2; ++Axis)
	{
		FVector Strip(Size,0);
		FVector At(Center,0);
		for (int32 Side : {-1,1})
		{
			At[Axis] = Center[Axis] + Side*(Size[Axis]*.5 + 40);
			Strip[Axis] = 80;
			Box(TEXT("Roof"),At + FVector(0,0,58),Strip+FVector(0,0,116),true,FRotator::ZeroRotator,true);
		}
	}
	const auto& Plan = Construction.Terrain;
	// Соседние клетки объединяем в полосы. Нулевая область исключает путь и на вершине скалы.
	for (const auto& Pair : Plan.Barriers)
	{
		auto P = Pair.Key;
		if (Plan.Barriers.Contains(P-FIntPoint(0,1))) continue;
		int32 Length = 1;
		while (Plan.Barriers.Contains(P+FIntPoint(0,Length))) ++Length;
		auto* Obstacle = NewObject<UBoxComponent>(District);
		Obstacle->SetWorldLocation({P.X*Cell,(P.Y+(Length-1)*.5)*Cell,140});
		Obstacle->InitBoxExtent({Cell*.5,Length*Cell*.5,160});
		Obstacle->SetCollisionProfileName(TEXT("BlockAll"));
		Obstacle->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
		Obstacle->SetGenerateOverlapEvents(false);
		Obstacle->bDynamicObstacle = true;
		Obstacle->SetAreaClassOverride(UNavArea_Null::StaticClass());
		Obstacle->SetCanEverAffectNavigation(true);
		Obstacle->RegisterComponent();
	}
	for (auto P : Plan.Houses)
	{
		const FVector At(P.X*Cell,P.Y*Cell,0);
		const FVector Body(Cell*3,Cell,186);
		CityBlocks.Add(FBox2D(FVector2D(At-Body*.5),FVector2D(At+Body*.5)));
		Box(TEXT("Wood"),At+FVector(0,0,93),Body,true);
		Box(TEXT("Roof"),At+FVector(0,0,185),FVector(620,220,28));
		Box(TEXT("Snow"),At+FVector(0,0,204),FVector(618,218,14));
		Box(TEXT("Wine"),At+FVector(210,44,222),FVector(42,42,68));
		Box(TEXT("Snow"),At+FVector(210,44,260),FVector(52,52,10));
		for (int32 Window : {-225,-75,75,225})
			for (int32 Side : {-1,1})
			{
				Box(TEXT("Roof"),At+FVector(Window,100*Side,104),FVector(69,6,79));
				Box(TEXT("Lamp"),At+FVector(Window,104*Side,104),FVector(49,5,59));
				Box(TEXT("Roof"),At+FVector(Window,107*Side,104),FVector(5,3,62));
			}
	}
	// Места для заданий занимают дальнюю полосу двух площадок и отдельный ледяной берег.
	Settlements[0] = {EYardReward::Fair,{-2800,-7270,200},NSLOCTEXT("Places","Fair","Ярмарка")};
	Settlements[1] = {EYardReward::Mill,{2800,-7270,-200},NSLOCTEXT("Places","Mill","Лесопилка")};
	Settlements[2] = {EYardReward::Pier,{0,-4800,0},NSLOCTEXT("Places","Pier","Пристань")};
	for (int I=0; I<SettlementCount; ++I)
	{
		auto& Place = Settlements[I];
		Place.Center = Construction.Terrain.Ground(Place.Center);
		const auto C = Place.Center;
		YardVisual::Label(*District,nullptr,C+FVector(120,-407,268),Place.Name,FLinearColor(1,.83f,.27f));
		for (int Side : {-1,1})
		{
			const auto A = C+FVector(Side*415,-240,0);
			const auto Tree = C+FVector(Side*704,-274,0);
			Box(TEXT("Wood"),Tree+FVector(0,0,45),{65,65,90},true);
			for (int Layer=0; Layer<3; ++Layer)
			{
				const double Width = 260.-50*Layer;
				const auto Branch = Tree+FVector(0,0,137+Layer*82);
				Box(TEXT("Mint"),Branch,{Width,Width,200},false,FRotator::ZeroRotator,false,TEXT("Cone"));
				Box(TEXT("Snow"),Branch+FVector(0,0,20),{Width-13,Width-13,200},false,FRotator::ZeroRotator,false,TEXT("Cone"));
				if (I==0)
					for (int Bulb=0; Bulb<8; ++Bulb)
					{
						const FVector Offset = FVector(Width*.39,0,-52).RotateAngleAxis(Bulb*45+Layer*22,FVector::UpVector);
						Box(Bulb%2 ? TEXT("Wine") : TEXT("Gold"),Branch+Offset,{23,23,23},false,FRotator::ZeroRotator,false,TEXT("Sphere"));
					}
			}
			Box(TEXT("Gold"),Tree+FVector(0,0,411),{54,54,54},false,FRotator::ZeroRotator,false,TEXT("Sphere"));
			for (int Drift=0; Drift<5; ++Drift)
			{
				const FVector At = C+FVector(Side*(95+149*Drift),-379,3);
				Box(TEXT("Snow"),At,{207,94,58},false,FRotator::ZeroRotator,false,TEXT("Sphere"));
			}
			if (Place.Reward==EYardReward::Fair)
			{
				Box(TEXT("Wood"),A+FVector(0,0,45),{316,183,90},true);
				Box(TEXT("Wine"),A+FVector(0,0,79),{328,208,29});
				for (int End : {-1,1})
				{
					Box(TEXT("Wood"),A+FVector(152*End,-40,121),{16,16,168});
					Box(TEXT("Gold"),A+FVector(172*End,0,259),{32,32,36},false,FRotator::ZeroRotator,false,TEXT("Sphere"));
					Box(TEXT("Lamp"),A+FVector(152*End,134,147),{34,34,52});
				}
				for (int Strip=-4; Strip<=4; ++Strip)
				{
					const TCHAR* Paint = Strip%2 ? TEXT("Snow") : Side>0 ? TEXT("Wine") : TEXT("Mint");
					const FVector At = A+FVector(Strip*42,0,0);
					for (int Half : {-1,1})
						Box(Paint,At+FVector(0,Half*68,209),{42,160,14},false,FRotator(0,0,Half*30));
					Box(Paint,At+FVector(0,136,157),{42,16,38});
					Box(TEXT("Gold"),At+FVector(0,136,137),{41,18,8});
					Box(Strip%2 ? TEXT("Gold") : TEXT("Wine"),At+FVector(0,103,114),{34,34,34},false,FRotator::ZeroRotator,false,TEXT("Sphere"));
				}
			}
			else if (Place.Reward==EYardReward::Mill)
			{
				Box(TEXT("Roof"),A+FVector(0,0,13),{340,215,26},true);
				const FRotator Axis(0,0,90);
				for (int Layer=0; Layer<3; ++Layer)
					for (int Log=0; Log<5-Layer; ++Log)
					{
						const auto At = A+FVector(68*(Log-2+Layer*.5),0,59+Layer*59);
						Box(TEXT("Wood"),At,{68,68,268},false,Axis,false,TEXT("Cylinder"));
						Box(TEXT("Lamp"),At+FVector(0,136,0),{56,56,5},false,Axis,false,TEXT("Cylinder"));
						Box(TEXT("Gold"),At+FVector(0,140,0),{31,31,4},false,Axis,false,TEXT("Cylinder"));
						if (Layer==2) Box(TEXT("Snow"),At+FVector(0,-16,27),{56,221,15});
					}
				for (int End : {-1,1})
					Box(TEXT("Roof"),A+FVector(0,End*74,206),{210,14,12});
			}
			else
			{
				Box(TEXT("Roof"),A+FVector(0,0,1),{788,380,2});
				for (int B=0; B<10; ++B)
					Box(TEXT("Ice"),A+FVector((B-5)*74,(B%3)*137-132,4),{53,23,2},false,FRotator(0,35,0));
				for (int End : {-1,1})
				{
					const auto Post = A+FVector(End*136,173,0);
					Box(TEXT("Wood"),Post+FVector(0,0,46),{55,55,92},true,FRotator::ZeroRotator,false,TEXT("Cylinder"));
					Box(TEXT("Gold"),Post+FVector(0,0,68),{61,61,19},false,FRotator::ZeroRotator,false,TEXT("Cylinder"));
					Box(TEXT("Snow"),Post+FVector(0,0,101),{63,63,18},false,FRotator::ZeroRotator,false,TEXT("Cylinder"));
				}
				// Лодки у причала.
				Box(TEXT("Wood"),A+FVector(0,0,22),{296,134,44},true);
				Box(TEXT("Wine"),A+FVector(0,0,46),{305,134,12});
				for (int End : {-1,1})
					Box(TEXT("Wine"),A+FVector(End*135,0,48),{93,93,13},false,FRotator(0,45,0));
				Box(TEXT("Roof"),A+FVector(0,0,53),{278,113,6});
				for (int End : {-1,1})
				{
					Box(TEXT("Wine"),A+FVector(0,End*60,55),{303,16,38});
					Box(TEXT("Wood"),A+FVector(End*67,0,66),{27,123,12});
					Box(TEXT("Lamp"),A+FVector(0,End*57,86),{229,12,12},false,FRotator(0,End*28,0));
				}
			}
		}

		if (Place.Reward==EYardReward::Mill)
		{
			const auto A = C+FVector(0,-263,0);
			Box(TEXT("Wood"),A+FVector(0,0,66),{224,173,132},true);
			for (int N=0; N<6; ++N)
				Box(TEXT("Ice"),A+FVector(0,0,158),{213,32,14},false,FRotator(0,N*30,0));
			Box(TEXT("Snow"),A+FVector(0,0,160),{167,167,20},false,FRotator::ZeroRotator,false,TEXT("Cylinder"));
			Box(TEXT("Roof"),A+FVector(0,0,176),{52,52,15},false,FRotator::ZeroRotator,false,TEXT("Cylinder"));
		}
		else if (Place.Reward==EYardReward::Pier)
		{
			for (int Board=0; Board<24; ++Board)
				Box(TEXT("Wood"),C+FVector(60*(Board-11.5),12,1),{56,137,2});
			for (int Board=0; Board<8; ++Board)
				Box(TEXT("Wood"),C+FVector(0,-45-Board*47,8),{260,42,11});
		}
		else
		{
			for (int K=-2; K<=2; ++K)
			{
				const auto Gift = C+FVector(67*K,-218,33);
				Box(K%2 ? TEXT("Wine") : TEXT("Mint"),Gift,{62,62,66},true);
				Box(TEXT("Gold"),Gift,{15,65,68});
				Box(TEXT("Gold"),Gift,{65,15,68});
			}
		}
	}
	DressWinter(*District);
	NavigationChanged();
}
