#include "YardMode.h"
#include "YardCharacter.h"
#include "YardCombatComponent.h"
#include "YardController.h"
#include "YardStructure.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "YardInventory"

bool AYardMode::CanUseHero() const
{
	auto* PC = Cast<AYardController>(GetWorld()->GetFirstPlayerController());
	return !bFoundation && !bFinished && Santa && Santa->Health > 0 && PC && PC->Active == Santa;
}

namespace
{
	bool Reaches(const AYardCharacter* Unit,const AYardStructure* Target,double Range)
	{
		FVector From = Unit->GetActorLocation(), To = Target->GetActorLocation();
		To.Z += 98;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(YardInteraction),false,Unit);
		Query.AddIgnoredActor(Target);
		return FVector::Dist2D(From,To) <= Range && !Unit->GetWorld()->LineTraceTestByChannel(From,To,ECC_Camera,Query);
	}
}

bool AYardMode::CanShop() const
{
	return CanUseHero() && !bArena && Shop.IsValid() && Reaches(Santa, Shop.Get(), 270);
}

void AYardMode::Buy(EYardItem Item)
{
	if (!CanShop() || CastChecked<AYardController>(GetWorld()->GetFirstPlayerController())->Menu != EYardScreen::Shop) return;
	if (Hero.Gold < Hero.Price(Item)) Refuse(LOCTEXT("Gold","Недостаточно золота"));
	else if (!Hero.Buy(Item)) Refuse(LOCTEXT("Full","Сумка полна"));
	else Refuse(LOCTEXT("Bought","Покупка в сумке"));
}

void AYardMode::SortBag()
{
	if (!CanUseHero() || CastChecked<AYardController>(GetWorld()->GetFirstPlayerController())->Menu!=EYardScreen::Bag) return;
	if (!Hero.Sort()) Refuse(LOCTEXT("SortFailed","Нет общей раскладки"));
	else Refuse(LOCTEXT("Sorted","Сумка упорядочена"));
}

void AYardMode::MoveItem(int32 From,int32 To,int32 Id,int32 Version)
{
	if (!CanUseHero() || CastChecked<AYardController>(GetWorld()->GetFirstPlayerController())->Menu!=EYardScreen::Bag ||
		!Id || Hero.Revision!=Version || Hero.IdAt(From)!=Id) return;
	const bool Quick = To==INDEX_NONE;
	if (Quick && Hero.ItemAt(From)==EYardItem::Heal)
	{
		Heal(From);
		return;
	}
	if (!(Quick ? Hero.Quick(From) : Hero.Transfer(From,To)))
	{
		Refuse(LOCTEXT("Wrong","Не подходит или не хватает места"));
		return;
	}
	if (Quick || From>=60 || To>=60)
	{
		Santa->MaxHealth = BaseHealth + Hero.Vitality();
		Santa->Health = FMath::Min(Santa->Health,Santa->MaxHealth);
		Santa->Combat->RefreshLoadout();
		Wardrobe.Dress(*Santa,Hero);
	}
	Notice = FText::GetEmpty();
	Changed();
}

void AYardMode::Heal(int32 Index)
{
	if (!CanUseHero()) return;
	if (!Hero.Heal(Santa->Health,Santa->MaxHealth,GetWorld()->GetTimeSeconds(),Index))
	{
		Refuse(!Hero.Count() ? LOCTEXT("Empty","Нет лечения") : Santa->Health >= Santa->MaxHealth ?
			LOCTEXT("Healthy","Здоровье полное") : LOCTEXT("Wait","Лечение восстанавливается"));
		return;
	}
	Refuse(LOCTEXT("Healed","Лечение применено"));
}

bool AYardMode::Collect(AYardStructure* Item, bool bDeferred)
{
	if ((!bDeferred && !CanUseHero()) || bFinished || !Santa->Health || bArena ||
		!IsValid(Item) || Item->Kind != EYardKind::Loot) return false;
	if (Santa->Combat->IsWindingUp() || NavigationPending())
	{
		Santa->Combat->DeferPickup(Item);
		return true;
	}
	FVector Point;
	const bool Near = Reaches(Santa,Item,155);
	if (!Near && (!Santa->Approach(Item->GetActorLocation(),155,Point,Item) ||
		!Santa->Move(Point)))
	{
		Refuse(LOCTEXT("NoPath","Сейчас нельзя подойти"));
		return false;
	}
	if (Near) Santa->StopOrder();
	Pickup = Item;
	CheckPickup();
	return true;
}

void AYardMode::CheckPickup()
{
	auto* Item = Pickup.Get();
	if (!Item || !Santa->Health || bArena)
	{
		Pickup.Reset();
		Refuse(LOCTEXT("Lost","Вещь недоступна"));
		return;
	}
	if (!Reaches(Santa,Item,155))
	{
		if (Santa->IsRouting() || NavigationPending()) return;
		Pickup.Reset();
		Refuse(LOCTEXT("NoPath","Сейчас нельзя подойти"));
		return;
	}
	Pickup.Reset();
	if (!Hero.Add(Item->Loot))
	{
		Refuse(LOCTEXT("Full","Сумка полна"));
		return;
	}
	Item->Destroy();
	Refuse(LOCTEXT("Taken","Вещь в сумке"));
}

#undef LOCTEXT_NAMESPACE
