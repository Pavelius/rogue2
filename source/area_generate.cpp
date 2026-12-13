#include "adat.h"
#include "area.h"
#include "bsdata.h"
#include "creature.h"
#include "direction.h"
#include "draw.h"
#include "draw_object.h"
#include "item.h"
#include "game.h"
#include "generate.h"
#include "pushvalue.h"
#include "rand.h"

// #define DEBUG_SHOW_SITE

const int minimal_size = 10;

static unsigned char current_box_index;
static adat<abox> locations;
static abox crc = {0, 0, mps, mps};
static abox crcm = {0, 0, mps - 1, mps - 1};
static directionn strait_direction[] = {North, South, West, East};

struct landscapei {
	const char*		id;
	tilen			filler, wall, floor;
	char			trees, hills, mud;
	fnevent			generator;
	adat<siten, 16>	fixed; // Fixed sites present here
	siten			random;
	char			random_count;
	siten			last; // Group of random sites last of rooms.
	fnevent			prepare[8];
};
extern landscapei landscapes[];

struct detaili {
	const char*		id;
	adat<siten, 8>	fixed, random; // Fixed sites present here
};
extern detaili details[];

template<> slice<siten> random_group<siten>(siten v) {
	static siten random_house[] = {PeasantHouse, PeasantHouse, PeasantHouse, PeasantHouse, PeasantHouse, RatFilledHouse};
	static siten random_building[] = {WeaponSmith, Blacksmith, Temple, Barracs, Tavern, ArmoryShop, GeneralShop, JewellerShop};
	static siten random_wilderness[] = {HerbsPlace, PredatorsAnimals, HerdAnimals};
	static siten random_cave_sites[] = {HerbsPlace, PredatorsAnimals, MonstersLair};
	switch(v) {
	case RandomHouse: return random_house;
	case RandomBuilding: return random_building;
	case RandomWilderness: return random_wilderness;
	case RandomCaveSites: return random_cave_sites;
	default: return {};
	}
}

template<> slice<detailn> random_group<detailn>(detailn v) {
	static detailn random_detail[] = {Dark, Unholy, Cold, Massive};
	switch(v) {
	case RandomDetail: return random_detail;
	default: return {};
	}
}

monstern random_encounter(siten v) {
	return sites[v].encounter;
}

static void generate_random_npc() {
	for(auto i = xrand(2, 4); i > 0; i--)
		create_creature(RandomNPC, RandomBackground, chance(50), xrand(3, 6));
}

void sitei::wait() {
	refresh += xrand(4 * 60, 8 * 60);
}

creature* sitei::getowner() const {
	return (owner == 0xFFFF) ? 0 : bsdata<creature>::ptr(owner);
}

static abox random(abox e) {
	auto n = e.minimum();
	if(n == e.w && n == e.h)
		return e;
	else if(n == e.w) {
		e.y += (xrand(e.h - n));
		e.h = n;
	} else {
		e.x += (xrand(e.w - n));
		e.w = n;
	}
	return e;
}

static void place(featuren v, int chance) {
	area_set(crc, v, chance);
}

static void place(tilen v) {
	area_set(crc, v);
}

static void create_road(abox rc) {
	if(rc.w > rc.h) {
		if(rc.x <= 6)
			rc.x = 0;
		if(rc.x >= mps - 6)
			rc.x = mps - 1;
	} else {
		if(rc.y >= 1 && rc.y <= 6)
			rc.y = 0;
		if(rc.y >= mps - 6)
			rc.y = mps - 1;
	}
	area_set(rc, Rock);
}

static void create_overland_level(abox p1, int level = 0) {
	if(p1.maximum() < minimal_size * 2) {
		locations.add(random(p1).resize(1, 1));
		return;
	}
	auto size = p1.maximum();
	auto m = size * xrand(30, 75) / 100;
	if(m < minimal_size)
		m = minimal_size;
	if(size == p1.w) {
		auto p2 = p1;
		p2.x = p1.x + m;
		p2.w = size - m;
		p1.w = m;
		create_overland_level(p1, level + 1);
		create_overland_level(p2, level + 1);
	} else {
		auto p2 = p1;
		p2.y = p1.y + m;
		p2.h = size - m;
		p1.h = m;
		create_overland_level(p1, level + 1);
		create_overland_level(p2, level + 1);
	}
}

static void create_city_level(const abox& rc, int level) {
	const int min_building_size = 5;
	const int max_building_size = 8;
	auto w = rc.w;
	auto h = rc.h;
	if(w <= max_building_size + 1 || h <= max_building_size + 1) {
		auto x1 = rc.x;
		auto y1 = rc.y;
		if(w > h)
			w = h;
		if(h > w)
			h = w;
		if(h > max_building_size)
			h = max_building_size;
		if(h != rc.h)
			y1 += xrand(rc.h - h);
		if(w > max_building_size)
			w = max_building_size;
		if(w != rc.w)
			x1 += xrand(rc.w - w);
		locations.add({x1 + 1, y1 + 1, w - 1, h - 1});
		// show_locations();
		return;
	}
	auto m = xrand(35, 65);
	auto r = (d100() < 50) ? 0 : 1;
	if(w > h)
		r = 0;
	else if(h > w)
		r = 1;
	auto rd = 2;
	if(level == 2)
		rd = 1;
	else if(level > 2)
		rd = 0;
	if(r == 0) {
		auto w1 = (w * m) / 100; // horizontal
		if(w1 < min_building_size)
			w1 = min_building_size;
		create_city_level({rc.x, rc.y, w1 - rd - 1, h}, level + 1);
		create_city_level({rc.x + w1, rc.y, w - w1, h}, level + 1);
		if(rd)
			create_road({rc.x + w1 - rd, rc.y, rd, h + 1});
	} else {
		auto h1 = (h * m) / 100; // vertial
		if(h1 < min_building_size)
			h1 = min_building_size;
		create_city_level({rc.x, rc.y, w, h1 - rd - 1}, level + 1);
		create_city_level({rc.x, rc.y + h1, w, h - h1}, level + 1);
		if(rd)
			create_road({rc.x, rc.y + h1 - rd, w + 1, rd});
	}
}

static int compare_location(const void* v1, const void* v2) {
	auto p1 = (abox*)v1;
	auto p2 = (abox*)v2;
	return p2->area() - p1->area();
}

static void gen_city() {
	create_city_level(crcm, 0);
	locations.sort(compare_location);
}

static void gen_overland() {
	create_overland_level(crcm, 0);
	locations.sort(compare_location);
}

static void create_dungeon_levels() {
	create_overland_level(crcm, 0);
	locations.sort(compare_location);
}

static void set_herbs(short unsigned i) {
	if(chance(50))
		area_set(i, HerbsEmpty);
	else if(chance(50))
		area_set(i, HerbsFew);
	else
		area_set(i, HerbsMany);
}

static apos side(const abox& rc, directionn dir) {
	switch(dir) {
	case North: return (rc.w < 2) ? apos() : apos(rc.x + 1 + xrand(rc.w - 2), rc.y);
	case South: return (rc.w < 2) ? apos() : apos(rc.x + 1 + xrand(rc.w - 2), rc.y + rc.h - 1);
	case West: return (rc.h < 2) ? apos() : apos(rc.x, rc.y + 1 + xrand(rc.h - 2));
	case East: return (rc.h < 2) ? apos() : apos(rc.x + rc.w - 1, rc.y + 1 + xrand(rc.h - 2));
	default: return apos();
	}
}

tilen wall_tile() {
	if(area->level == 0)
		return WallBuilding;
	return WallCave;
}

tilen floor_tile() {
	if(area->level == 0)
		return WoodenFloor;
	return Cave;
}

static void place_door(const abox& rc, directionn dir) {
	auto pt = side(rc, dir);
	if(!pt)
		return;
	area_set(pt, floor_tile());
	area_set(pt, Door);
}

static void place_house(const abox& rc) {
	auto wall = wall_tile();
	auto floor = floor_tile();
	area_set(rc, floor);
	area_hor(rc.lu(), wall, rc.w);
	area_hor(rc.ld(), wall, rc.w);
	area_ver(rc.lu().to(0, 1), wall, rc.h - 2);
	area_ver(rc.ru().to(0, 1), wall, rc.h - 2);
	place_door(rc, maprnd(strait_direction));
}

static void place_cave(const abox& rc) {
	if(rc.maximum() < 6)
		return;
	auto wall = wall_tile();
	auto floor = floor_tile();
	auto r1 = rc.resize(2, 2);
	area_set(r1, floor);
	short unsigned i = apos(r1.x + xrand() % r1.w, r1.y);
	area_set(i, ShapeCircle, maprnd(all_around_straight), floor, wall, floor);
	i = apos(r1.x + xrand() % r1.w, r1.y + r1.h - 1);
	area_set(i, ShapeCircle, maprnd(all_around_straight), floor, wall, floor);
	i = apos(r1.x, r1.y + xrand() % r1.h);
	area_set(i, ShapeCircle, maprnd(all_around_straight), floor, wall, floor);
	i = apos(r1.x + r1.w - 1, r1.y + xrand() % r1.h);
	area_set(i, ShapeCircle, maprnd(all_around_straight), floor, wall, floor);
}

static void place_room(const abox& rc) {
	auto wall = wall_tile();
	auto floor = floor_tile();
	area_set(rc, floor);
	area_hor(rc.lu(), wall, rc.w);
	area_hor(rc.ld(), wall, rc.w);
	area_ver(rc.lu().to(0, 1), wall, rc.h - 2);
	area_ver(rc.ru().to(0, 1), wall, rc.h - 2);
	place_door(rc, maprnd(strait_direction));
}

static void set_owner() {
	site->owner = getbsi(player);
	random_name();
}

static void gen_lake(const abox& rc) {
	auto center = rc.center();
	for(auto n = xrand(2, 4); n > 0; n--) {
		auto x = center.x - 2 + xrand() % 4;
		auto y = center.y - 2 + xrand() % 4;
		auto i = apos(x, y).operator unsigned short();
		if(i == Blocked)
			continue;
		area_set(i, ShapeCircle, maprnd(all_around_straight), DeepWater, DeepWater, DeepWater);
	}
}

static void some_herbs(const abox& rc) {
	area_set(rc, set_herbs, xrand(2, 4));
}

static void some_thorns(const abox& rc) {
	area_set(rc, ThornBush, 15);
}

static void some_treasures(const abox& rc) {
	area_set(rc, RandomTreasure, xrand(3, 8));
}

static void some_blood(const abox& rc) {
	area_set(rc, Blood, 5);
}

static void many_web(const abox& rc) {
	area_set(rc, Webbed, 20);
}

static void some_trees(const abox& rc) {
	area_set(rc, Tree, 10);
}

static void many_trees(const abox& rc) {
	area_set(rc, Tree, 20);
}

void create_site(siten type) {
	if(current_box_index >= locations.count)
		return; // Overflow locations.
	site = bsdata<sitei>::add();
	if(!site)
		return; // Memory overflow. Not create site.
	site->set(locations.data[current_box_index++]);
	site->area_index = current_area;
	site->type = random(type);
	site->owner = 0xFFFF;
	auto& e = sites[site->type];
	site->flags = e.flags;
	switch(area->type) {
	case Caves:
		place_cave(*site);
		break;
	default:
		if(site->is(Room))
			place_house(*site);
		break;
	}
	for(auto proc : e.additional) {
		if(!proc)
			break;
		proc(*site);
	}
	if(site->is(TradeGoods))
		area_set(*site, sites[site->type].items, xrand(3, 8));
	auto center = site->center();
	if(e.owner) {
		create_creature(center, e.owner);
		set_owner();
	}
	if(e.feature)
		area_set(center, e.feature);
	site->update();
	site->wait();
#ifdef DEBUG_SHOW_SITE
	explore_all_area();
	show_area_map();
#endif
}

void create_site(siten type, int count) {
	for(int i = 0; i < count; i++)
		create_site(type);
}

static void place_stairs_down(landscapen type, int level_normals, int chance_stop) {
	if(area->type != type)
		return;
	if(area->level >= level_normals) {
		if(chance(chance_stop))
			return;
	}
	create_site(StairsDownRoom);
}

void area_generate(landscapen type, short unsigned index, unsigned char level) {
	area = bsdata<areai>::add();
	if(!area)
		return;
	area->clear();
	area->type = type;
	area->index = index;
	area->level = level;
	if(area->type == Caves)
		area->detail = random(RandomDetail);
	current_area = getbsi(area);
	locations.clear();
	current_box_index = 0;
	auto& e = landscapes[area->type];
	// Basic landscape
	place(e.filler);
	place(FootHill, e.hills);
	place(FootMud, e.mud);
	place(Tree, e.trees);
	// Initialize generation and location graph
	if(e.generator)
		e.generator();
	// Generate random location on maps
	if(area->level > 0)
		create_site(StairsUpRoom);
	place_stairs_down(Caves, 4, 25);
	for(auto v : details[area->detail].fixed)
		create_site(v);
	for(auto v : e.fixed)
		create_site(v);
	if(details[area->detail].random)
		create_site(details[area->detail].random.random());
	for(auto i = xrand(e.random_count / 2, e.random_count); i > 0; i--)
		create_site(e.random);
	if(e.last)
		create_site(e.last, 25);
	// Finish touching
	for(auto proc : e.prepare) {
		if(proc)
			proc();
	}
	area_correct_tiles();
}

detaili details[] = {
	{"General"},
	{"Dark"},
	{"Unholy"},
	{"Cold"},
	{"Massive"},
}; static_assert(lenghtof(details) == LastDetail + 1);
landscapei landscapes[] = {
	{"Plains", Grass, WallBuilding, WoodenFloor, 2, 3, 2, gen_overland, {HerdAnimals}, RandomWilderness, 3},
	{"Forest", Grass, WallBuilding, WoodenFloor, 10, 2, 0, gen_overland, {HerbsPlace}, RandomWilderness, 6},
	{"DeepForest", Grass, WallBuilding, WoodenFloor, 20, 2, 0, gen_overland, {HerbsPlace, PredatorsAnimals}, RandomWilderness, 4},
	{"Swamp", Grass, WallBuilding, WoodenFloor, 3, 2, 20, gen_overland},
	{"Hills", Grass, WallBuilding, WoodenFloor, 4, 20, 1, gen_overland},
	{"Mountains", Grass, WallBuilding, WoodenFloor, 3, 30, 1, gen_overland},
	{"Peaks", Grass, WallBuilding, WoodenFloor, 2, 3, 2, gen_overland},
	{"River", Grass, WallBuilding, WoodenFloor, 2, 3, 2, gen_overland},
	{"Caves", WallCave, WallBuilding, WoodenFloor, 0, 0, 0, gen_overland, {}, RandomCaveSites, 8, RandomCaveSites},
	{"Ruins", Grass, WallBuilding, WoodenFloor, 0, 0, 0, gen_overland, {}, RandomBuilding},
	{"Village", Grass, WallBuilding, WoodenFloor, 0, 0, 0, gen_city, {CharacterHouse, ElderHouse, Lake}, RandomBuilding, 8, PeasantHouse, {generate_random_npc}},
}; static_assert(lenghtof(landscapes) == Village + 1);
createsitei sites[] = {
	{"EmptyRoom"},
	{"StairsUpRoom", StairsUp, {}, {}, {Room, MarkMap}},
	{"StairsDownRoom", StairsDown, {}, {}, {Room, MarkMap}},
	{"MonstersLair", NoFeature, {}, RandomPredators, {HostileEncounter}},
	{"Lake", NoFeature, {}, {}, {}, NoItem, {gen_lake}},
	{"CursedGraveyard", NoFeature, {}, RandomUndeadLow, {MarkMap, EncounterNPC}, NoItem},
	{"DarkenedRoom", NoFeature, {}, RandomUndeadLow, {MarkMap}, NoItem},
	{"TreasureRoom", NoFeature, {}, {}, {MarkMap}, NoItem},
	{"HerbsPlace", NoFeature, {}, {}, {MarkMap}, NoItem, {some_herbs}},
	{"ThornedArea", NoFeature, {}, {}, {MarkMap}, NoItem, {some_thorns}},
	{"LightTreeArea", NoFeature, {}, {}, {MarkMap}, NoItem, {some_trees}},
	{"DeepTreeArea", NoFeature, {}, {}, {MarkMap}, NoItem, {many_trees}},
	{"Blacksmith", Furnance, {}, {}, {MarkMap, Room}, RandomWeapon},
	{"Temple", AltarGood, PriestOfGod, {}, {MarkMap, EncounterNPC, Room}, RandomTreasure},
	{"Barracs", NoFeature, MilitiaLeader, Milita, {MarkMap, TradeGoods, Room}, RandomWeapon},
	{"Tavern", NoFeature, DwarfBartender, {}, {MarkMap, EncounterNPC, Room}, NoItem},
	{"ArmoryShop", NoFeature, DwarfSmith, {}, {MarkMap, TradeGoods, Room}, RandomArmorOrShield},
	{"WeaponSmith", NoFeature, DwarfSmith, {}, {MarkMap, EncounterNPC, TradeGoods, Room}, RandomWeapon},
	{"GeneralShop", NoFeature, Trader, {}, {MarkMap, TradeGoods, Room}, RandomFood},
	{"JewellerShop", NoFeature, DwarfJeweller, {}, {MarkMap, TradeGoods, Room}, RandomJewelry},
	{"CharacterHouse", StairsDown, {}, {}, {MarkMap, Room}},
	{"PeasantHouse", NoFeature, {}, RandomFamily, {Room}},
	{"ElderHouse", NoFeature, Elder, RandomPeasant, {MarkMap, Room}, RandomTreasure},
	{"RatFilledHouse", NoFeature, {}, Rat, {Room, HostileEncounter}, RandomTreasure, {some_blood}},
	{"LockedHouse", NoFeature, {}, {}, {MarkMap, Room}, RandomTreasure},
	{"PredatorsAnimals", NoFeature, {}, RandomPredators, {MarkMap, HostileEncounter}, RandomTreasure, {some_blood}},
	{"HerdAnimals", NoFeature, {}, {}, {MarkMap}},
}; static_assert(lenghtof(sites) == LastSite + 1);