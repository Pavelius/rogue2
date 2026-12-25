#include "area.h"
#include "rand.h"
#include "slice.h"
#include "world.h"

crisisi crisis;

locationi location_data[] = {
	{GreenAcresVillage, m2i(32,32), KingdomFaction, Village, Plains},
};

//inline constexpr place layout[] = {
//    {32, 32, KingdomFaction, NoLandscape},    // Start (Village)
//    {39, 3, DragonFaction, Caves},          // Dragon (Mountains)
//    {3, 52, UndeadFaction, Ruins},          // Citadel (Swamp)
//    {3, 26, DarkElfFaction, Caves},          // Abyss (Mountains)
//    {13, 17, DwarfFaction, Mines},          // Iron (Mountains)
//    {60, 18, OrkFaction, Caves},          // Blood (Mountains)
//    {49, 60, GoblinFaction, Caves},          // Goblin (Hills)
//    {27, 35, NeutralFaction, Ruins},          // A - Old tower (Plains)
//    {23, 16, NeutralFaction, Caves},          // B - Forest grotto (Forest)
//    {45, 27, NeutralFaction, Mines},          // C - Abandoned mine (Hills)
//    {32, 51, NeutralFaction, Ruins},          // D - Lost temple (DeepForest)
//    {15, 36, NeutralFaction, Ruins},          // E - Flooded crypts (Swamp)
//    {32, 19, KingdomFaction, NoLandscape},    // Sosnovka (Village)
//    {46, 13, KingdomFaction, NoLandscape},    // Krasny Yar (Village)
//    {18, 32, KingdomFaction, NoLandscape},    // Zarechye (Village)
//    {39, 42, KingdomFaction, NoLandscape},    // Olkhovka (Village)
//    {20, 22, BanditFaction, Caves},          // Bandit hideout (DeepForest)
//    {54, 39, NeutralFaction, Ruins},          // Assassins guild (DeepForest)
//};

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