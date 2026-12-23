#include "rand.h"
#include "world.h"

crisisi crisis;

static void random_locations() {
}

void politic_create() {
	static factionn source[] = {
		KingdomFaction, DwarfFaction, DarkElfFaction, OrkFaction,
		GoblinFaction, UndeadFaction, DragonFaction,
	};
	crisis.owner = maprnd(source);
}