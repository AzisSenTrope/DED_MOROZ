#include "YardMode.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	// M_Winter покрывает пол, склоны и площадки в одной проекции XY.
	constexpr int32 Density = 24;
	constexpr int32 Width = 45*Density, Height = 61*Density;
	struct FSample
	{
		float Trail = 500, Shade = 0, Elevation = 0;
	};
}

void AYardMode::PaintGround(AActor& District)
{
	const double Step = double(Construction.CellSize)/Density;
	const auto& Plan = Construction.Terrain;
	TArray<FSample> Field;
	Field.SetNum(Width*Height);
	auto Stamp = [&](FVector2D Center, FVector2D Half, auto Draw)
	{
		const auto Min = (Center-Half-CameraMin)/Step;
		const auto Max = (Center+Half-CameraMin)/Step;
		for (int Y=FMath::Max(0,FMath::FloorToInt(Min.Y)); Y<Height && Y<=Max.Y; ++Y)
			for (int X=FMath::Max(0,FMath::FloorToInt(Min.X)); X<Width && X<=Max.X; ++X)
				Draw(Field[Y*Width+X],CameraMin+FVector2D(X+.5,Y+.5)*Step);
	};
	for (const auto& Curve : Plan.Trails)
		for (int32 I=1; I<Curve.Num(); ++I)
		{
			const auto A = Curve[I-1], B = Curve[I], Segment = B-A;
			Stamp((A+B)*.5,Segment.GetAbs()*.5+FVector2D(210),[&](FSample& P,FVector2D At)
			{
				const double T = FMath::Clamp(((At-A)|Segment)/FMath::Max(1.,Segment.SizeSquared()),0.,1.);
				P.Trail = FMath::Min(P.Trail,float((At-A-Segment*T).Size()));
			});
		}
	auto Shade = [&](FVector2D Center, FVector2D Half)
	{
		Stamp(Center,Half+FVector2D(165),[&](FSample& P,FVector2D At)
		{
			const auto D = ((At-Center).GetAbs()-Half).ComponentMax(FVector2D::ZeroVector);
			P.Shade = FMath::Max(P.Shade,1.f-float(D.Size())/165);
		});
	};
	for (auto& Pair : Plan.Barriers) Shade(FVector2D(Pair.Key)*Construction.CellSize,FVector2D(90));
	for (const auto& House : CityBlocks) Shade(House.GetCenter(),House.GetExtent());
	for (const auto& T : Plan.Terraces)
		Stamp(FVector2D(T.Center),FVector2D(T.Half+T.Run,T.Half+94),[&](FSample& P,FVector2D At)
		{
			const FVector2D D = (At-FVector2D(T.Center)).GetAbs();
			if (T.Contains(At)) P.Elevation = T.Height(At.X)/200;
			const float Dist = D.Y<T.Lane+16 ? FMath::Abs(D.Y-T.Lane)+FMath::Max(0.,T.Half-D.X) :
				FMath::Max(FMath::Abs(D.GetMax()-T.Half),FMath::Max(0.,T.Lane-D.Y));
			P.Shade = FMath::Max(P.Shade,.68f-Dist/143);
		});
	// Насыпи снега, размытый край зимника и две колеи. В альфе хранится разметка для установки.
	TArray<FColor> Pixels;
	Pixels.SetNumUninitialized(Width*Height);
	ParallelFor(Height,[&](int32 Y)
	{
		FRandomStream Grain(27217+Y);
		for (int32 X=0; X<Width; ++X)
		{
			const auto& P = Field[Y*Width+X];
			const FVector2D At(X+.5,Y+.5);
			const float Wave = FMath::PerlinNoise2D(At/47.)*1.6f;
			const float Drift = FMath::PerlinNoise2D(At/12.);
			const float Ice = FMath::PerlinNoise2D(At/3.5);
			const float Noise = Grain.FRand()-.5f;
			const float Distance = P.Trail+Ice*12+Noise*6;
			const float WidthCm = 90+Wave*22+Drift*31;
			const float Path = 1-FMath::SmoothStep(WidthCm-36,WidthCm+24,Distance);
			const float Track = 1-FMath::SmoothStep(4.f,18.f,FMath::Abs(P.Trail+Drift*6-38));
			const float Bank = 1-FMath::SmoothStep(6.f,39.f,FMath::Abs(WidthCm-Distance+22));
			const float Light = Wave*18 + Drift*17 + Ice*16 + Noise*13 + Bank*20 + P.Elevation*27;
			const FVector3f Snow = FVector3f(181,210,231) + FVector3f(1,.83f,.62f)*Light;
			const FVector3f Trail = FVector3f(151,155,158)+FVector3f(Light*.38f+Ice*15+Noise*22-Track*22);
			const FVector3f Tint = FMath::Lerp(Snow,Trail,Path)-FVector3f(78,74,55)*P.Shade;
			auto Channel=[](float V){return uint8(FMath::Clamp(V,0.f,255.f));};
			Pixels[Y*Width+X] = FColor(Channel(Tint.X),Channel(Tint.Y),Channel(Tint.Z),X%Density==0 || Y%Density==0 ? 175 : 0);
		}
	});
	auto* Texture = UTexture2D::CreateTransient(Width,Height,PF_B8G8R8A8,NAME_None,
		TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)));
	Texture->AddressX = Texture->AddressY = TA_Clamp;
	Texture->UpdateResource();
	GroundMaterial = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Courtyard/M_Winter.M_Winter")),&District);
	GroundMaterial->SetTextureParameterValue(TEXT("Ground"),Texture);
}

void AYardMode::ShowGrid(bool Visible)
{
	if (GroundMaterial) GroundMaterial->SetScalarParameterValue(TEXT("Grid"),Visible ? 1.f : 0.f);
}
