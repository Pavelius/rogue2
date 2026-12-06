#include "creature.h"
#include "quest.h"

static void longer_supply() {
}

static void faster_supply() {
}

questi quests[] = {
	{SmithNeedSupply, DwarfSmith, 20, 0, 100, faster_supply, longer_supply},
	{SmithNeedWeapon, DwarfSmith, 10, 5, 300, faster_supply, longer_supply},
}; static_assert(sizeof(quests) / sizeof(quests[0]) == LastQuest + 1, "Invalid quests count");