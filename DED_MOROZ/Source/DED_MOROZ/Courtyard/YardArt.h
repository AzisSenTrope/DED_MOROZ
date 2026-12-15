#pragma once

#include "CoreMinimal.h"

// Индексы в YardAtlas, слева направо по восемь ячеек 128 × 128.
enum class EYardArt : uint8
{
	Survivor, Worker, Soldier, Santa, OrbEmpty, OrbHealth, OrbXP, Group,
	Headquarters, Generator, Barracks, Workshop, Escape, Wall, Gate, Tower,
	IceTower, Rally, Stop, Hold, Activate, Open, Close, Repair,
	Wood, Gold, Metal, Population, Fortify, Frost, Bag, Skills,
	Attack, Dash, Heavy, Nova, Haste, Ward, Siege, Heal,
	Hammer, Maul, Coat, Fur, Charm, Hat, Gloves, Boots,
	Belt, Pants, LifeRing, HealRing, Test1, Test2, Test3, Test4,
	Test5, Sort, Reset, Learn, Lock, Remove, Store, ClearRally
};
