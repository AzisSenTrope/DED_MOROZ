#include "YardMode.h"
#include "YardBuildVisual.h"
#include "YardCharacter.h"
#include "Engine/World.h"
#include "Components/WidgetComponent.h"

#define LOCTEXT_NAMESPACE "YardSettlements"

void AYardMode::OpenSettlements()
{
	const FText Names[][3] = {
		{LOCTEXT("Baker","Пекарь"),LOCTEXT("Merchant","Купец"),LOCTEXT("Tailor","Портной")},
		{LOCTEXT("Logger","Лесоруб"),LOCTEXT("Carpenter","Плотник"),LOCTEXT("Sawyer","Пильщик")},
		{LOCTEXT("Fisher","Рыбак"),LOCTEXT("Sailor","Матрос"),LOCTEXT("Ferryman","Паромщик")}
	};
	for (int I=0; I<SettlementCount; ++I)
	{
		auto& Place = Settlements[I];
		for (int J=0; J<Place.Population; ++J)
		{
			const FVector Position = Place.Center+FVector((J-1)*420,J==1 ? 156 : 62,100);
			auto* Person = GetWorld()->SpawnActor<AYardCharacter>(CharacterType,Position,FRotator(0,90,0));
			Person->bHostile = true;
			Person->Settlement = I;
			Person->CitizenName = Names[I][J];
			Person->MaxHealth = EnemyHealth;
			Person->Prepare(false);
			YardVisual::Label(*Person,Person->GetRootComponent(),FVector(0,0,152),
				FText::Format(LOCTEXT("Citizen","Горожанин · {0}"),Person->CitizenName),FLinearColor(1,.91f,.65f))->SetPivot(FVector2D(.5,1.5));
			Citizens.Add(Person);
		}
	}
}

void AYardMode::TrackSettlement()
{
	int32 Current = INDEX_NONE;
	double Limit = FMath::Square(5.*Construction.CellSize);
	if (!bArena && Santa->Health)
		for (int I=0; I<SettlementCount; ++I)
		{
			const auto& Place = Settlements[I];
			const double Distance = FVector::DistSquared2D(Santa->GetActorLocation(),Place.Center);
			if (Distance<=Limit && !Hero.Claimed.Contains(Place.Reward))
			{
				Limit = Distance;
				Current = I;
			}
		}
	if (Current!=NearbySettlement)
	{
		NearbySettlement = Current;
		Changed();
	}
}

#undef LOCTEXT_NAMESPACE
