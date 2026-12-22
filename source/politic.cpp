#include "rand.h"
#include "politic.h"

crisisi crisis;

void politic_create() {
	static factionn source[] = {
		KingdomFaction, DwarfFaction, DarkElfFaction, OrkFaction,
		GoblinFaction, UndeadFaction, DragonFaction,
	};
	crisis.owner = maprnd(source);
}