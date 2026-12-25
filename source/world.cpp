#include "rand.h"
#include "slice.h"
#include "world.h"

crisisi crisis;

static void random_locations() {
}

static void create_crisis() {
	static factionn source[] = {
		KingdomFaction, DwarfFaction, DarkElfFaction, OrkFaction,
		GoblinFaction, UndeadFaction, DragonFaction,
	};
	memset(&crisis, 0, sizeof(crisis));
	crisis.owner = maprnd(source);
}

void politic_create() {
	create_crisis();
}