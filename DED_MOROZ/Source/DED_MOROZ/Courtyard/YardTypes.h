#pragma once

#include "CoreMinimal.h"

enum class EYardCommand : uint8 { None, Move, Attack, Repair, Gather, Deliver, Build };

enum class EYardScreen { None, Bag, Shop, Skills };

enum class EYardMove : uint8
{
	Point, Follow, Enter
};

enum class EYardKind : uint8
{
	None, Wall, Gate, Tower, IceTower, Repair, Speaker, Barrier, Santa, Survivor, Headquarters, Generator, Barracks, Workshop, Escape, Tree, Scrap, Festival, Loot, Store, Totem
};

inline bool IsYardFortification(EYardKind Kind)
{
	return Kind >= EYardKind::Wall && Kind <= EYardKind::IceTower;
}

inline bool IsYardBuilding(EYardKind Kind)
{
	return IsYardFortification(Kind) || (Kind >= EYardKind::Headquarters && Kind <= EYardKind::Escape);
}
