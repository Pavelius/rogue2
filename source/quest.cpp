#include "creature.h"
#include "quest.h"

static void longer_supply() {
}

static void faster_supply() {
}

questi quests[] = {
	{SmithNeedSupply, DwarfSmith, 20, 0, 1000, faster_supply, longer_supply},
	{SmithNeedWeapon, DwarfSmith, 10, 5, 3000, faster_supply, longer_supply},
	{JewellerNeedStones, DwarfJeweller, 5, 5, 1500, faster_supply, longer_supply},
	{ShopKeeperNeedMeet, Trader, 10, 10, 1000, faster_supply, longer_supply, Meat},
};