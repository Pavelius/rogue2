#include "bsdata.h"
#include "creature.h"
#include "quest.h"

static void longer_supply() {
}

static void faster_supply() {
}

BSDATA(questi) = {
	{SmithNeedSupply, DwarfSmith, 20, 0, 100, faster_supply, longer_supply},
	{SmithNeedWeapon, DwarfSmith, 10, 5, 300, faster_supply, longer_supply},
};
BSDATAF(questi)
BSDATATC(questi, LastQuest+1)