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

struct areasitei {
	typedef void(*fnsite)(const abox& rc);
	siten		index;
	featuren	feature; // Feature located in center of this site 
	monstern	owner, encounter; // Encounter monsters
	sitefc		flags; // Any specific flags
	itemn		items; // Search item reveal or search items
	fnsite		additional[4];
};
extern areasitei sites[];
struct landscapei {
	landscapen		index;
	adat<siten, 16>	fixed; // Fixed sites present here
	siten			random; // Group of random sites.
};
static landscapei landscapes[] = {
	{Plains},
	{Forest},
	{DeepForest},
	{Swamp},
	{Hills},
	{Mountains},
	{Peaks},
	{Village, {ElderHouse, GeneralShop}},
};

static void generate_random_npc() {
	for(auto i = xrand(2, 4); i > 0; i--)
		create_creature(RandomNPC, RandomBackground, chance(50), xrand(3, 6));
}

bool sitei::ismarkable() const {
	switch(type) {
	case RandomHouse:
	case PeasantHouse:
	case RatFilledHouse:
		return false;
	default:
		return true;
	}
}

void sitei::wait() {
	refresh += xrand(4 * 60, 8 * 60);
}

creature* sitei::getowner() const {
	return (owner == 0xFFFF) ? 0 : bsdata<creature>::ptr(owner);
}

template<> slice<siten> random_group<siten>(siten v) {
	static siten random_house[] = {PeasantHouse, PeasantHouse, PeasantHouse, PeasantHouse, PeasantHouse, RatFilledHouse};
	static siten random_building[] = {WeaponSmith, Blacksmith, Temple, Barracs, Tavern, ArmoryShop, GeneralShop, JewellerShop};
	switch(v) {
	case RandomHouse: return random_house;
	case RandomBuilding: return random_building;
	default: return {};
	}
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

static void place(tilen v, int chance) {
	area_set(crc, v, chance);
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

static void place_door(const abox& rc, directionn dir) {
	auto pt = side(rc, dir);
	if(!pt)
		return;
	area_set(pt, WoodenFloor);
	area_set(pt, Door);
}

static void place_house(const abox& rc) {
	area_set(rc, WoodenFloor);
	area_hor(rc.lu(), WallBuilding, rc.w);
	area_hor(rc.ld(), WallBuilding, rc.w);
	area_ver(rc.lu().to(0, 1), WallBuilding, rc.h - 2);
	area_ver(rc.ru().to(0, 1), WallBuilding, rc.h - 2);
	place_door(rc, maprnd(strait_direction));
}

static void set_owner() {
	site->owner = getbsi(player);
	player->set(PlaceOwner);
	random_name();
}

static void some_herbs(const abox& rc) {
	area_set(rc, set_herbs, xrand(2, 4));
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

static void trade_goods(const abox& rc) {
	area_set(rc, sites[site->type].items, xrand(3, 8));
}

static void create_content(const abox& rc, siten v) {
	auto center = rc.center();
	switch(v) {
	case MonstersLair:
		area_set(center, Statue);
		break;
	case HerbsPlace:
		area_set(rc, set_herbs, xrand(2, 4));
		break;
	case TreasureRoom:
		area_set(rc, RandomTreasure, xrand(3, 8));
		break;
	case ThornedArea:
		area_set(rc, ThornBush, 15);
		break;
	case DeepTreeArea:
		area_set(rc, Tree, 20);
		break;
	case LightTreeArea:
		area_set(rc, Tree, 10);
		break;
	case ArmoryShop:
		place_house(rc);
		area_set(rc, RandomArmorOrShield, xrand(3, 8));
		break;
	case WeaponSmith:
		place_house(rc);
		area_set(rc, RandomWeapon, xrand(3, 8));
		create_creature(center, DwarfSmith);
		set_owner();
		break;
	case Tavern:
		place_house(rc);
		create_creature(center, DwarfBartender);
		set_owner();
		break;
	case GeneralShop:
		place_house(rc);
		area_set(rc.resize(1, 1), RandomFood, xrand(3, 12));
		create_creature(center, Trader);
		set_owner();
		break;
	case JewellerShop:
		place_house(rc);
		area_set(rc.resize(1, 1), RandomJewelry, xrand(3, 18));
		create_creature(center, DwarfJeweller);
		set_owner();
		break;
	case Barracs:
		place_house(rc);
		area_set(rc.resize(1, 1), RandomWeapon, xrand(2, 4));
		create_creature(center, MilitiaLeader);
		set_owner();
		break;
	case Temple:
		place_house(rc);
		if(chance(70))
			area_set(center, AltarGood);
		else
			area_set(center, Statue);
		create_creature(center, PriestOfGod);
		set_owner();
		break;
	case Blacksmith:
		place_house(rc);
		area_set(center, Furnance);
		create_creature(center, DwarfSmith);
		set_owner();
		break;
	case PeasantHouse:
		place_house(rc);
		break;
	case RatFilledHouse:
		place_house(rc);
		area_set(rc.resize(1, 1), Webbed, 20);
		break;
	case ElderHouse:
		place_house(rc);
		create_creature(center, Elder);
		set_owner();
		break;
	case CharacterHouse:
		place_house(rc);
		break;
	case LockedHouse:
		place_house(rc);
		// Lock doors. Get one item in center. Book or armor.
		break;
	case PredatorsAnimals:
		area_set(rc.resize(1, 1), Blood, 3);
		break;
	default:
		break;
	}
}

static void area_landscape(landscapen type) {
	switch(type) {
	case Plains:
		place(Grass);
		place(FootHill, 3);
		place(FootMud, 2);
		place(Tree, 2);
		create_overland_level(crcm, 0);
		locations.sort(compare_location);
		create_site(HerbsPlace, xrand(1, 3));
		create_site(HerdAnimals);
		create_site(PredatorsAnimals);
		if(chance(50))
			create_site(DeepTreeArea);
		break;
	case Forest:
		place(Grass);
		place(FootHill, 3);
		place(Tree, 10);
		create_overland_level(crcm, 0);
		break;
	case DeepForest:
		place(Grass);
		place(FootHill, 3);
		place(Tree, 20);
		create_overland_level(crcm, 0);
		break;
	case Village:
		place(Grass);
		place(FootHill, 3);
		place(FootMud, 2);
		place(Tree, 2);
		create_city_level(crcm, 0);
		locations.sort(compare_location);
		create_site(CharacterHouse);
		create_site(ElderHouse);
		create_site(RandomBuilding, xrand(4, 8));
		create_site(RandomHouse, 25);
		generate_random_npc();
		break;
	default:
		break;
	}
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
	create_content(*site, site->type);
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

void area_generate(landscapen type, short unsigned index, unsigned char level) {
	area = bsdata<areai>::add();
	if(!area)
		return;
	area->clear();
	area->type = type;
	area->index = index;
	area->level = level;
	current_area = getbsi(area);
	locations.clear();
	current_box_index = 0;
	area_landscape(type);
	update_every_serveral_days();
}

areasitei sites[] = {
	{EmptyRoom},
	{MonstersLair, NoFeature, {}, RandomPredators, {}},
	{CursedGraveyard, NoFeature, {}, RandomUndeadLow, {MarkMap, EncounterNPC}, NoItem},
	{DarkenedRoom, NoFeature, {}, RandomUndeadLow, {MarkMap}, NoItem},
	{TreasureRoom, NoFeature, {}, {}, {MarkMap}, NoItem},
	{HerbsPlace, NoFeature, {}, {}, {MarkMap}, NoItem},
	{ThornedArea, NoFeature, {}, {}, {MarkMap}, NoItem},
	{LightTreeArea, NoFeature, {}, {}, {MarkMap}, NoItem, {some_trees}},
	{DeepTreeArea, NoFeature, {}, {}, {MarkMap}, NoItem, {many_trees}},
	{Blacksmith, Furnance, {}, {}, {MarkMap}, RandomWeapon, {place_house}},
	{Temple, AltarGood, PriestOfGod, {}, {MarkMap, EncounterNPC}, RandomTreasure, {place_house}},
	{Barracs, NoFeature, {}, {}, {MarkMap}, RandomWeapon, {place_house}},
	{Tavern, NoFeature, {}, {}, {MarkMap}, NoItem, {place_house}},
	{ArmoryShop, NoFeature, {}, {}, {MarkMap}, RandomArmorOrShield, {place_house}},
	{WeaponSmith, NoFeature, DwarfSmith, {}, {MarkMap, EncounterNPC}, RandomWeapon, {place_house}},
	{GeneralShop, NoFeature, {}, {}, {MarkMap}, RandomFood, {place_house, trade_goods}},
	{JewellerShop, NoFeature, {}, {}, {MarkMap}, RandomJewelry, {place_house, trade_goods}},
	{CharacterHouse, NoFeature, {}, {}, {MarkMap}, NoItem, {place_house}},
	{PeasantHouse, NoFeature, {}, RandomFamily, {}, NoItem, {place_house}},
	{ElderHouse, NoFeature, {}, {}, {MarkMap}, RandomTreasure, {place_house}},
	{RatFilledHouse, NoFeature, {}, Rat, {MarkMap}, RandomTreasure, {place_house}},
	{LockedHouse, NoFeature, {}, {}, {MarkMap}, RandomTreasure, {place_house}},
	{PredatorsAnimals, NoFeature, {}, {}, {MarkMap}, RandomTreasure, {place_house}},
	{HerdAnimals, NoFeature, {}, {}, {MarkMap}, NoItem, {place_house}},
}; static_assert(sizeof(sites) / sizeof(sites[0]) == LastSite + 1);