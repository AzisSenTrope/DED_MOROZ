#include "YardMode.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	// Статичные детали живут только в экземплярах и не меняют навигацию и луч выбора.
	struct FScenery
	{
		AActor& District;
		FRandomStream RNG{7921};
		TMap<FName,UInstancedStaticMeshComponent*> Pieces;
		enum ETone { Granite, Slate, Shale, Fir, Pine, Spruce, Ice, Snow, Frost, Bark, Berry, Lamp };
		double Rand(double A, double B) { return RNG.FRandRange(A,B); }
		void Add(ETone Tone, const TCHAR* Form, FVector At, FVector Size, FRotator Turn=FRotator::ZeroRotator)
		{
			static const FLinearColor Palette[] = {
				{.11f,.16f,.24f},{.18f,.25f,.36f},{.27f,.35f,.44f},
				{.016f,.093f,.11f},{.034f,.19f,.175f},{.062f,.273f,.246f},
				{.35f,.61f,.8f},{.83f,.93f,1},{.55f,.76f,.9f},{.16f,.06f,.04f},{.83f,.028f,.04f},{1,.63f,.1f}
			};
			auto*& Mesh = Pieces.FindOrAdd(FName(Form,Tone+1));
			if (!Mesh)
			{
				Mesh = NewObject<UInstancedStaticMeshComponent>(&District);
				const auto* Folder = FCString::Strncmp(Form,TEXT("SM_"),3)==0 ? TEXT("/Game/Courtyard") : TEXT("/Engine/BasicShapes");
				Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("%s/%s.%s"),Folder,Form,Form)));
				auto* M = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Courtyard/MI_Snow.MI_Snow")),Mesh);
				M->SetVectorParameterValue(TEXT("Color"),Palette[Tone]);
				Mesh->SetMaterial(0,M);
				Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Mesh->SetCanEverAffectNavigation(false);
				Mesh->SetGenerateOverlapEvents(false);
				Mesh->SetVisibleInRayTracing(false);
				Mesh->SetAffectDistanceFieldLighting(false);
				Mesh->RegisterComponent();
			}
			Mesh->AddInstance(FTransform(Turn,At,Size/100),true);
		}
		void PineTree(FVector At, double H)
		{
			const int Layers = H>250 ? 4 : 3;
			const ETone Needles = ETone(RNG.RandRange(int(Fir),int(Spruce)));
			const FRotator Turn(Rand(-6,6),Rand(0,360),Rand(-6,6));
			const double Width = H*Rand(.56,.71);
			const double Cover = Rand(.73,.92);
			Add(Bark,TEXT("Cylinder"),At+FVector(0,0,.14*H),FVector(.1*H,.1*H,.32*H));
			for (int I=0; I<Layers; ++I)
			{
				const double F = I/double(Layers-1);
				const double D = Width*(1-.49*F);
				const double L = H*(.52-.145*F);
				const auto Center = At+Turn.RotateVector({0,0,H*(.38+.43*F)});
				const auto Angle = Turn+FRotator(0,I*23,0);
				Add(Needles,TEXT("SM_FirLayer"),Center,{D,D,L},Angle);
				Add(I==Layers-1 || Cover>.7 ? Snow : Frost,TEXT("SM_FirLayer"),Center+
					Turn.RotateVector({0,0,L*(.54-Cover*.5)}),{D*Cover,D*Cover,L*Cover},Angle);
			}
		}

		void Drift(FVector At, double Width)
		{
			Add(RNG.FRand()<.8 ? Snow : Frost,TEXT("SM_Snowbank"),At,
				{Width,Width*Rand(.6,.9),Width*Rand(.22,.45)},FRotator(0,Rand(0,180),0));
		}
		void Boulder(FVector At, double W, double H)
		{
			const auto Tone = ETone(RNG.RandRange(int(Granite),int(Shale)));
			const FRotator Turn(Rand(-12,12),Rand(-38,38),Rand(-13,13));
			const double D = Rand(.65,1.14)*W;
			const auto Mid = At+FVector(0,0,.4*H);
			const auto Peak = Mid+Turn.RotateVector({0,0,.6*H});
			Add(Tone,TEXT("SM_Talus"),Mid,{W,D,1.2*H},Turn);
			const double Cap = FMath::Max(25.,H*Rand(.3,.48));
			Add(RNG.FRand()<.75 ? Snow : Frost,TEXT("SM_Snowbank"),
				Peak-Turn.RotateVector({0,0,Cap*.24}),{W*.88,D*.88,Cap},Turn);
		}
	};
}

void AYardMode::DressWinter(AActor& District)
{
	const double Cell = Construction.CellSize;
	const auto& Plan = Construction.Terrain;
	FScenery S{District};
	S.Add(FScenery::Frost,TEXT("Cube"),FVector(0,-3400,-275),{18400,21700,74});
	for (const auto& Pair : Plan.Barriers)
	{
		const FVector At(Pair.Key.X*Cell,Pair.Key.Y*Cell,0);
		const double Angle = S.Rand(0,360);
		const auto Axis = FVector::ForwardVector.RotateAngleAxis(Angle,FVector::UpVector);
		if (Pair.Value)
		{
			S.PineTree(At+Axis*42,S.Rand(231,382));
			S.PineTree(At-Axis*62,S.Rand(142,247));
			if (S.RNG.FRand()<.56) S.PineTree(At+Axis.RotateAngleAxis(100,FVector::UpVector)*82,S.Rand(80,169));
		}
		else
		{
			S.Boulder(At+Axis*24,S.Rand(156,204),S.Rand(106,234));
			if (S.RNG.FRand()>.58) S.PineTree(At-Axis*62,S.Rand(233,318));
			else S.Boulder(At-Axis*67,S.Rand(69,118),S.Rand(68,184));
			S.Boulder(At+Axis.RotateAngleAxis(104,FVector::UpVector)*72,S.Rand(54,85),S.Rand(37,94));
		}
		for (FIntPoint D : {FIntPoint(0,1),FIntPoint(0,-1),FIntPoint(1,0),FIntPoint(-1,0)})
		{
			if (Plan.Barriers.Contains(Pair.Key+D)) continue;
			const FVector Edge = At+FVector(D.X*88,D.Y*88,0);
			S.Drift(Edge,S.Rand(74,152));
			if (S.RNG.FRand()<.59)
				S.Boulder(Edge+FVector(-D.Y*58,D.X*58,0),S.Rand(27,65),S.Rand(22,79));
		}
	}
	// Передний край гряды у посёлка. Кроны внутри непроходимых клеток.
	S.PineTree({152,-1965,0},347);
	S.PineTree({274,-2030,0},253);
	S.PineTree({389,-1780,0},303);
	for (int Axis : {0,1})
		for (int Side : {-1,1})
			for (double F=CameraMin[1-Axis]; F<CameraMax[1-Axis]+100; F+=145)
			{
				FVector At(0,0,-12);
				At[Axis] = (Side>0 ? CameraMax : CameraMin)[Axis] + Side*S.Rand(72,113);
				At[1-Axis] = F;
				S.Boulder(At,S.Rand(198,267),S.Rand(157,274));
				At[Axis]+=Side*135;
				S.PineTree(At,S.Rand(280,483));
				for (int I=0; I<4; ++I)
				{
					At[Axis]+=Side*S.Rand(177,314);
					At[1-Axis]+=S.Rand(-67,67);
					At.Z=-242;
					if (At.Y>3000 && FMath::Abs(At.X)<1470) continue;
					if (S.RNG.FRand()>.69) S.PineTree(At,S.Rand(393,681));
					else S.Boulder(At,S.Rand(345,622),S.Rand(361,664));
				}
			}
	for (const auto& Terrace : Plan.Terraces)
	{
		const auto C = Terrace.Center;
		const double H=Terrace.Half, W=Terrace.Lane, Bottom=FMath::Min(0.,C.Z);
		for (int Side : {-1,1})
		{
			for (double I=-H+52; I<H; I+=97)
			{
				const auto At = FVector(C.X+I,C.Y+Side*H+S.Rand(-25,25),Bottom);
				S.Boulder(At,S.Rand(113,169),S.Rand(184,274));
				if (FMath::Abs(I)>W)
					S.Boulder({C.X+Side*H+S.Rand(-27,27),C.Y+I,Bottom},S.Rand(111,161),S.Rand(187,286));
			}
			for (int Lip : {-1,1})
				for (double I=39; I<Terrace.Run; I+=89)
				{
					const double X = C.X+Side*(H+I);
					auto Edge = FVector(X,C.Y+Lip*W,FMath::Min(0.,Terrace.Height(X)));
					S.Boulder(Edge+FVector(0,S.Rand(-23,23),0),S.Rand(84,131),FMath::Abs(Terrace.Height(X))+S.Rand(7,56));
					if (I>Terrace.Run-144 && S.RNG.FRand()<.65)
						S.PineTree(Edge+FVector(0,Lip*12,0),S.Rand(130,192));
				}
		}
	}
	// Вдоль колеи небольшие следы полозьев и осыпавшийся снег.
	for (const auto& Road : Plan.Trails)
		for (int I=1; I<Road.Num(); ++I)
		{
			const auto Span = Road[I]-Road[I-1];
			const auto Across = FVector2D(-Span.Y,Span.X).GetSafeNormal();
			for (double Along=0; Along<Span.Size(); Along+=48)
			{
				const auto Center = Road[I-1]+Span.GetSafeNormal()*Along;
				FVector At(Center+Across*(int(Along/48)%2 ? 11 : -11),0);
				At = Plan.Ground(At);
				if (!Plan.IsRamp(At) && S.RNG.FRand()<.57)
					S.Add(FScenery::Shale,TEXT("SM_Snowbank"),At+FVector(0,0,1.2),{21,12,1.6},FVector(Span,0).Rotation());
				if (S.RNG.FRand()>.18) continue;
				FVector Edge(Center+Across*(S.RNG.FRand()<.5 ? -118 : 118),0);
				Edge = Plan.Ground(Edge);
				if (Plan.IsRamp(Edge)) continue;
				S.Drift(Edge,S.Rand(27,65));
				for (int J=0; J<3; ++J)
					S.Add(FScenery::Shale,TEXT("SM_Talus"),Edge+FVector(S.Rand(-49,49),S.Rand(-35,35),2),
						{S.Rand(6,16),S.Rand(8,21),S.Rand(9,22)});
			}
		}
	// Низкий кустарник на обочинах дальних просветов и россыпи под снегом.
	for (int I=0; I<620; ++I)
	{
		const auto At = Plan.Ground({S.Rand(CameraMin.X+32,CameraMax.X-32),S.Rand(CameraMin.Y+32,CameraMax.Y-32),0});
		if (Plan.IsRamp(At) || Plan.Barriers.Contains((FVector2D(At)/Cell).IntPoint())) continue;
		if (FMath::Abs(At.X)<1700 && At.Y>-2000) continue;
		const double Width = S.Rand(38,94);
		S.Drift(At,Width);
		for (int J=0; J<3; ++J)
		{
			const auto Tip = At+FVector(S.Rand(-34,34),S.Rand(-32,32),7);
			S.Add(J ? FScenery::Pine : FScenery::Fir,TEXT("SM_FirLayer"),Tip,{39,37,S.Rand(19,43)},FRotator(S.Rand(-39,39),J*83,0));
			S.Add(FScenery::Snow,TEXT("SM_Snowbank"),Tip+FVector(0,0,9),{18,22,12});
		}
	}
	for (const auto& House : CityBlocks)
	{
		const auto C = FVector(House.GetCenter(),0);
		const auto E = House.GetExtent();
		for (int Side : {-1,1})
		{
			for (double I=-E.X+15; I<E.X; I+=S.Rand(55,122))
			{
				const auto Wall = C+FVector(I,Side*E.Y,0);
				S.Drift(Wall,S.Rand(46,125));
				S.Add(FScenery::Ice,TEXT("SM_FirLayer"),Wall+FVector(0,Side*11,182),{9,9,S.Rand(29,69)},FRotator(180,0,0));
				if (S.RNG.FRand()<.45) S.Drift(C+FVector(I,S.Rand(-39,39),208),S.Rand(41,104));
			}
			const auto Corner = C+FVector(E.X*Side,Side*E.Y*.77,0);
			S.PineTree(Corner+FVector(21*Side,0,0),S.Rand(180,259));
			const auto Light = C+FVector((E.X-64)*Side,(E.Y+29)*Side,0);
			S.Add(FScenery::Bark,TEXT("Cylinder"),Light+FVector(0,0,54),{11,11,108});
			S.Add(FScenery::Lamp,TEXT("Cylinder"),Light+FVector(0,0,122),{31,31,43});
			S.Add(FScenery::Granite,TEXT("Cone"),Light+FVector(0,0,156),{52,52,30});
			S.Drift(Light+FVector(0,0,158),36);
			S.Drift(Corner,116);
		}
	}
}
