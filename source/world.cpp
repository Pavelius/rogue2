#include "area.h"
#include "rand.h"
#include "slice.h"
#include "world.h"

crisisi crisis;

locationi location_data[] = {
	{GreenAcresVillage, m2i(32, 32), KingdomFaction, Village, Plains},
	{LightWoodVillage, m2i(32, 19), KingdomFaction, Village, Forest},
	{DeppWoodVillage, m2i(39, 42), KingdomFaction, Village, DeepForest},
	{RiverSwampVillage, m2i(18, 32), KingdomFaction, Village, Swamp},
	{RedHillsVillage, m2i(46, 13), KingdomFaction, Village, Hills},

	{DwarvenKindom, m2i(13, 17), DwarfFaction, Mines, Mountains},
	{OrkBloodPeaks, m2i(60, 18), OrkFaction, Caves, Mountains},
	{DarkElfAbbys, m2i(3, 26), DarkElfFaction, Caves, Mountains},
	{GoblinEndlessDungeon, m2i(49, 60), GoblinFaction, Caves, Hills},
	{UndeadDarkCitadel, m2i(3, 52), UndeadFaction, Ruins, Swamp},
	{DragonLair, m2i(39, 3), DragonFaction, Caves, Mountains},

	{OldTower, m2i(27, 35), NeutralFaction, Ruins, Plains},
	{ActientTemple, m2i(32, 51), NeutralFaction, Ruins, DeepForest},
	{FloodedBurrows, m2i(15, 36), NeutralFaction, Ruins, Swamp},
	{ForgottenMine, m2i(45, 27), NeutralFaction, Mines, Hills},
	{ForestGrove, m2i(23, 16), NeutralFaction, Caves, Forest},

	{BanditLair, m2i(20, 22), BanditFaction, Caves, DeepForest},
	{AssassinsGuild, m2i(54, 39), NeutralFaction, Ruins, DeepForest},
};
static_assert(lenghtof(location_data) == LastLocation + 1, "Invalid locations count");

static void random_locations() {
}

static void create_world() {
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
	create_world();
	create_crisis();
}