#include "YardHero.h"

FIntPoint FYardBag::Size(EYardItem Item)
{
	using I = EYardItem;
	switch (Item)
	{
	case I::Hammer: case I::Maul: return {1,3};
	case I::Coat: case I::Fur: case I::Hat: case I::Gloves: case I::Boots: case I::Pants: return {2,3};
	case I::Heal: case I::Charm: case I::Belt: case I::LifeRing: case I::HealRing: return {1,1};
	default: return {0,0};
	}
}

int32 FYardBag::Slot(EYardItem Item)
{
	using I = EYardItem;
	switch (Item)
	{
	case I::Hammer: case I::Maul: return 0;
	case I::Coat: case I::Fur: return 1;
	case I::Charm: return 2;
	case I::Hat: return 3;
	case I::Gloves: return 4;
	case I::Boots: return 5;
	case I::Belt: return 6;
	case I::Pants: return 7;
	case I::LifeRing: case I::HealRing: return FirstRing;
	default: return INDEX_NONE;
	}
}

bool FYardBag::FitsSlot(EYardItem Item,int32 Destination)
{
	const int32 Primary = Slot(Item);
	return Primary != INDEX_NONE && (Destination == Primary || (Primary == FirstRing && Destination == SecondRing));
}

int32 FYardBag::Origin(int32 Index) const
{
	if (Index < 0 || Index >= Capacity + EquipmentCount) return INDEX_NONE;
	if (Index < Capacity) return int32(Cells[Index]) - 1;
	return Worn[Index-Capacity] == EYardItem::Empty ? INDEX_NONE : Index;
}

int32 FYardBag::IdAt(int32 Index) const
{
	const int32 Start = Origin(Index);
	return Start == INDEX_NONE ? 0 : Ids[Start];
}

EYardItem FYardBag::ItemAt(int32 Index) const
{
	const int32 Start = Origin(Index);
	if (Start == INDEX_NONE) return EYardItem::Empty;
	return Start < Capacity ? Bag[Start] : Worn[Start-Capacity];
}

bool FYardBag::FitsBounds(EYardItem Item,int32 At) const
{
	if (At < 0 || At >= Capacity + EquipmentCount) return false;
	if (At >= Capacity) return FitsSlot(Item,At-Capacity);
	const auto Shape = Size(Item);
	return Shape.X > 0 && At % Columns + Shape.X <= Columns && At / Columns + Shape.Y <= Rows;
}

void FYardBag::Remove(int32 Start)
{
	Ids[Start] = 0;
	if (Start >= Capacity)
	{
		Worn[Start-Capacity] = EYardItem::Empty;
		return;
	}
	const auto Shape = Size(Bag[Start]);
	for (int32 Y=0; Y<Shape.Y; ++Y)
		for (int32 X=0; X<Shape.X; ++X)
			Cells[Start+Y*Columns+X] = 0;
	Bag[Start] = EYardItem::Empty;
}

bool FYardBag::Place(EYardItem Item,int32 Id,int32 At)
{
	if (!FitsBounds(Item,At)) return false;
	if (At >= Capacity)
	{
		if (Worn[At-Capacity] != EYardItem::Empty) return false;
		Worn[At-Capacity] = Item;
	}
	else
	{
		const auto Shape = Size(Item);
		for (int32 Y=0; Y<Shape.Y; ++Y)
			for (int32 X=0; X<Shape.X; ++X)
				if (Cells[At+Y*Columns+X]) return false;
		Bag[At] = Item;
		for (int32 Y=0; Y<Shape.Y; ++Y)
			for (int32 X=0; X<Shape.X; ++X)
				Cells[At+Y*Columns+X] = uint8(At+1);
	}
	Ids[At] = Id;
	return true;
}

bool FYardBag::Insert(EYardItem Item,int32 Id)
{
	for (int32 At=0; At<Capacity; ++At)
		if (!Cells[At] && Place(Item,Id,At)) return true;
	return false;
}

bool FYardBag::Add(EYardItem Item)
{
	if (!Insert(Item,NextId)) return false;
	++NextId;
	++Revision;
	return true;
}

// Пробуем на копии. Сначала освобождаем исходную площадь, чтобы разрешить сдвиг на одну строку.
bool FYardBag::TryMove(int32 From,int32 To)
{
	const int32 Start = Origin(From);
	if (Start == INDEX_NONE || Start == To) return false;
	const EYardItem Item = ItemAt(Start);
	const int32 Id = Ids[Start];
	if (!FitsBounds(Item,To)) return false;
	Remove(Start);

	const auto Shape = To < Capacity ? Size(Item) : FIntPoint(1,1);
	int32 Other = INDEX_NONE;
	for (int32 Y=0; Y<Shape.Y; ++Y)
	{
		for (int32 X=0; X<Shape.X; ++X)
		{
			const int32 Hit = Origin(To+Y*Columns+X);
			if (Hit == INDEX_NONE) continue;
			if (Other != INDEX_NONE && Other != Hit) return false;
			Other = Hit;
		}
	}
	if (Other != INDEX_NONE)
	{
		const EYardItem Displaced = ItemAt(Other);
		const int32 OtherId = Ids[Other];
		Remove(Other);
		if (!Place(Displaced,OtherId,Start)) return false;
	}
	return Place(Item,Id,To);
}

bool FYardBag::CanTransfer(int32 From,int32 To) const
{
	FYardBag Trial = *this;
	return Trial.TryMove(From,To);
}

bool FYardBag::Transfer(int32 From,int32 To)
{
	FYardBag Trial = *this;
	if (!Trial.TryMove(From,To)) return false;
	*this = Trial;
	++Revision;
	return true;
}

bool FYardBag::Equip(int32 Index,int32 Destination)
{
	return Index >= 0 && Index < Capacity && FitsSlot(ItemAt(Index),Destination) && Transfer(Index,Capacity+Destination);
}

bool FYardBag::Unequip(int32 Index)
{
	if (Index < 0 || Index >= EquipmentCount || !Insert(Worn[Index],Ids[Capacity+Index])) return false;
	Remove(Capacity+Index);
	++Revision;
	return true;
}

bool FYardBag::Quick(int32 Index)
{
	if (Index >= Capacity) return Unequip(Index-Capacity);
	int32 Destination = Slot(ItemAt(Index));
	if (Destination == FirstRing && Worn[FirstRing] != EYardItem::Empty && Worn[SecondRing] == EYardItem::Empty)
		Destination = SecondRing;
	return Equip(Index,Destination);
}

bool FYardBag::Sort()
{
	FYardBag Trial = *this;
	TArray<int32,TInlineAllocator<Capacity>> Order;
	for (int32 At=0; At<Capacity; ++At)
	{
		if (Bag[At] == EYardItem::Empty) continue;
		Order.Add(At);
		Trial.Remove(At);
	}
	Order.Sort([this](int32 A,int32 B)
	{
		const int32 AreaA = Size(Bag[A]).X * Size(Bag[A]).Y;
		const int32 AreaB = Size(Bag[B]).X * Size(Bag[B]).Y;
		if (AreaA != AreaB) return AreaA > AreaB;
		if (Bag[A] != Bag[B]) return Bag[A] < Bag[B];
		return Ids[A] < Ids[B];
	});
	for (int32 At : Order)
		if (!Trial.Insert(Bag[At],Ids[At])) return false;
	*this = Trial;
	++Revision;
	return true;
}

int32 FYardHero::Price(EYardItem Item) const
{
	const int32 Prices[] = {0,Settings.HealPrice,Settings.HammerPrice,Settings.MaulPrice,
		Settings.CoatPrice,Settings.FurPrice,Settings.CharmPrice,Settings.HatPrice,
		Settings.GlovesPrice,Settings.BootsPrice,Settings.BeltPrice,Settings.PantsPrice,
		Settings.LifeRingPrice,Settings.HealRingPrice};
	return uint8(Item) < UE_ARRAY_COUNT(Prices) ? Prices[uint8(Item)] : 0;
}

bool FYardHero::Buy(EYardItem Item)
{
	const int32 Cost = Price(Item);
	if (Gold < Cost || !Add(Item)) return false;
	Gold -= Cost;
	return true;
}

int32 FYardBag::Count() const
{
	int32 N = 0;
	for (auto Item : Bag) N += Item == EYardItem::Heal;
	return N;
}

bool FYardHero::Heal(int32& Health,int32 Max,double Now,int32 Index)
{
	if (Health <= 0 || Health >= Max || Now < HealReady) return false;
	if (Index == INDEX_NONE)
	{
		for (Index=0; Index<Capacity && Bag[Index]!=EYardItem::Heal; ++Index) {}
	}
	if (Index < 0 || Index >= Capacity || Bag[Index] != EYardItem::Heal) return false;
	Remove(Index);
	Health = FMath::Min(Max,Health+Healing());
	HealReady = Now + Settings.HealSeconds;
	++Revision;
	return true;
}

int32 FYardHero::Power() const
{
	return Worn[0] == EYardItem::Maul ? Settings.MaulDamage : Worn[0] == EYardItem::Hammer ? Settings.HammerDamage : 0;
}

int32 FYardHero::Vitality() const
{
	int32 Bonus = 0;
	for (auto Item : Worn)
	{
		switch (Item)
		{
		case EYardItem::Fur: Bonus += Settings.FurHealth; break;
		case EYardItem::Coat: Bonus += Settings.CoatHealth; break;
		case EYardItem::Hat: Bonus += Settings.HatHealth; break;
		case EYardItem::Pants: Bonus += Settings.PantsHealth; break;
		case EYardItem::LifeRing: Bonus += Settings.LifeRingHealth; break;
		default: break;
		}
	}
	return Bonus;
}

int32 FYardHero::Healing() const
{
	int32 Value = Settings.HealHealth;
	for (auto Item : Worn)
	{
		if (Item == EYardItem::Belt) Value += Settings.BeltHeal;
		if (Item == EYardItem::HealRing) Value += Settings.HealRingHeal;
	}
	return Value;
}

int32 FYardHero::StrikeBonus() const
{
	return Worn[Slot(EYardItem::Gloves)] == EYardItem::Gloves ? Settings.GlovesDamage : 0;
}

float FYardHero::WalkSpeed(float Base,bool bFast,float SlowFactor) const
{
	const int32 Boots = Worn[Slot(EYardItem::Boots)] == EYardItem::Boots ? Settings.BootsPercent : 0;
	return Base * (1.f + .01f * (Boots + (bFast ? Settings.HastePercent : 0))) * SlowFactor;
}

float FYardHero::DashFactor() const
{
	return Worn[2] == EYardItem::Charm ? 1.f-Settings.CharmPercent*.01f : 1.f;
}
