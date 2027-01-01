#include "adat.h"
#include "area.h"
#include "bsdata.h"
#include "creature.h"
#include "direction.h"
#include "draw.h"
#include "draw_object.h"
#include "indexa.h"
#include "item.h"
#include "game.h"
#include "generate.h"
#include "pushvalue.h"
#include "rand.h"
#include "world.h"

// #define DEBUG_SHOW_SITE

typedef void(*fnroom)(const abox& rc);
typedef bool(*fncondition)();

const int minimal_size = 10;
const int dungeon_max_rooms = 32;

static unsigned char dungeon_groups[dungeon_max_rooms];
static unsigned char dungeon_connections[dungeon_max_rooms];

static unsigned char current_box_index;
static adat<abox> locations;
static abox crc = {0, 0, mps, mps};
static abox crcm = {0, 0, mps - 1, mps - 1};
static abox crcn = {8, 8, 48, 48};
static directionn strait_direction[] = {North, South, West, East};

struct dungeonparams {
	unsigned char count_min, count_max;
	unsigned char width_min, width_max;
	unsigned char height_min, height_max;
	unsigned char links;
};
static const dungeonparams dungeon_types[] = {
	{11, 17, 4, 10, 3, 7, 4}, // Classic
	{10, 14, 3, 7, 3, 6, 1}, // Crypt
	{13, 19, 5, 10, 4, 7, 5}, // Fortress
	{10, 15, 4, 9, 4, 7, 3}, // Temple
	{12, 18, 3, 10, 3, 8, 4}, // Orc lair
	{14, 18, 3, 7, 3, 5, 2}, // Catacombs
	{15, 22, 3, 5, 3, 5, 1}, // Prison
	{17, 26, 5, 10, 4, 7, 8}, // Underground city
};

struct dungeonlink {
	unsigned char	i1, i2;
	short			distance;
	bool			connected;
};
static adat<dungeonlink, dungeon_max_rooms* (dungeon_max_rooms - 1) / 2> dungeon_links;

struct landscapei {
	const char*		id;
	tilen			filler, wall, floor;
	detailn			detail;
	char			trees, hills, mud;
	fncondition		generator;
	fnroom			rooms;
	char			levels;
	adat<siten, 8>	fixed; // Fixed sites present here
	siten			random;
	char			random_count;
	siten			last; // Group of random sites last of rooms.
	fnevent			prepare[4];
	monstern        dweller; // This is main dweller of area.
};
extern landscapei landscapes[];

struct detaili {
	const char*		id;
	adat<siten, 8>	fixed, random; // Fixed sites present here
	fnroom			rooms;
	fnevent			prepare;
};
extern detaili details[];

template<> slice<siten> random_group<siten>(siten v) {
	static siten random_house[] = {
		PeasantHouse, PeasantHouse, PeasantHouse, PeasantHouse, PeasantHouse, RatFilled
	};
	static siten random_building[] = {
		WeaponSmith, Blacksmith, Temple, Barracs, Tavern, ArmoryShop, GeneralShop, JewellerShop
	};
	static siten random_wilderness[] = {
		EmptyRoom, EmptyRoom, EmptyRoom, EmptyRoom, EmptyRoom, EmptyRoom,
		CaveEntrance, HerbsPlace, PredatorsAnimals, HerdAnimals, LightTreeArea, DeepTreeArea, Lake, CursedGraveyard,
	};
	static siten random_cave_sites[] = {
		EmptyRoom, EmptyRoom, EmptyRoom, LootRoom, LootRoom,
		RatFilled, MonstersLair, MonstersLair, SwarmLair, PeaceLair, SpiderNest,
		WaterCistern, StatueRoom, HerbsPlace,
		FoodStorage, AbandonedForge, OreDiposits, GemDiposits,
		EvilTemple, NeutralTemple, GoodTemple, ForgottenShrine,
		GateRoom, AlchemyLab, LivingStatuesRoom,
		BleedingPlace, AncientLibrary, DeadlyRoom, ChargedRoom, CrackedRoom,
		ManaFilledRoom, GasRoom
	};
	switch(v) {
	case RandomHouse: return random_house;
	case RandomBuilding: return random_building;
	case RandomWilderness: return random_wilderness;
	case RandomCaveSites: return random_cave_sites;
	default: return {};
	}
}

template<> slice<detailn> random_group<detailn>(detailn v) {
	static detailn random_detail[] = {Ancient, Dark, Unholy, Cold, Massive};
	switch(v) {
	case RandomDetail: return random_detail;
	default: return {};
	}
}

template<> slice<landscapen> random_group<landscapen>(landscapen v) {
	static landscapen random_dungeon[] = {Mines, Ruins, Caves};
	switch(v) {
	case RandomDungeon: return random_dungeon;
	default: return {};
	}
}

static monstern get_dweller() {
	auto p = find_location(area->index);
	if(p)
		return p->dweller;
	return landscapes[area->type].dweller;
}

monstern random_encounter(siten v) {
	auto r = sites[v].encounter;
	if(r == CurrentDweller)
		return get_dweller();
	return r;
}

static void generate_random_npc() {
	for(auto i = xrand(2, 4); i > 0; i--)
		create_creature(RandomNPC, RandomBackground, xrand(3, 6));
}

static abox dungeon_bounds() {
	return area->is(Massive) ? crc : crcn;
}

static int compare_dungeon_link(const void* v1, const void* v2) {
	auto p1 = (const dungeonlink*)v1;
	auto p2 = (const dungeonlink*)v2;
	return p1->distance - p2->distance;
}

void sitei::wait() {
	refresh += xrand(4 * 60, 8 * 60);
}

creature* sitei::getowner() const {
	return (owner == 0xFFFF) ? 0 : bsdata<creature>::ptr(owner);
}

static void place(const abox& rc, fnarea proc, fnareais ifproc, int count) {
	indexa source;
	source.select(rc, ifproc, true);
	source.match(is_feature, false);
	if(!source)
		return;
	source.shuffle();
	source.top(count);
	for(auto v : source)
		proc(v);
}

static void place_traps_in_corridors(int count, featuren traps, bool hidden) {
	if(!count)
		return;
	indexa source;
	source.select(is_corridor, true);
	source.match(is_feature, false);
	if(!source)
		return;
	source.shuffle();
	source.top(count);
	for(auto v : source) {
		area_set(v, random(traps));
		if(hidden)
			area_set(v, Hidden);
	}
}

static item create_item(itemn type, int bonus = 0, sitei* site = 0) {
	if(!type)
		type = RandomTreasure;
	type = random(type);
	auto chance_blessed = imin(60, 5 + area->level * 5);
	auto chance_power = imin(80, 10 + area->level * 3 + bonus);
	auto chance_cursed = 5;
	switch(area->detail) {
	case Unholy: chance_cursed += 10; break;
	case Ancient: chance_power += 10; break;
	}
	if(site) {
		switch(site->type) {
		case TreasureRoom:
			chance_blessed += 5;
			chance_power += 10;
			break;
		case CursedGraveyard:
			chance_cursed += 45;
			break;
		case CursedRoom:
			chance_cursed += 35;
			break;
		case EvilTemple:
			chance_cursed += 20;
			break;
		case GoodTemple:
			chance_blessed += 20;
			break;
		}
	}
	item it(type);
	it.loot();
	it.create(chance_blessed, chance_cursed, chance_power);
	return it;
}

static void drop_item(short unsigned i, itemn type, int bonus = 0) {
	auto ps = find_site(i);
	auto it = create_item(type, bonus, ps);
	add_item(current_area, i, it);
}

static void drop_items(const abox& m, itemn type, int count, int power_bonus = 0) {
	auto center = m.center();
	auto ps = find_site(m.center());
	if(count == 1) {
		// One item appear right in central part
		if(is_free(area->tiles[center], false) && !area->features[center]) {
			auto it = create_item(type, power_bonus, ps);
			add_item(current_area, center, it);
			return;
		}
	}
	indexa source;
	source.select(m, is_feature, false);
	source.shuffle();
	if(source.count < unsigned(count))
		count = source.count;
	for(auto i = 0; i < count; i++) {
		auto it = create_item(type, power_bonus, ps);
		add_item(current_area, source.data[i], it);
	}
}

static void drop_tiles(const abox& m, tilen type, int count) {
	indexa source;
	source.select(m, is_feature, false);
	source.shuffle();
	if(source.count < unsigned(count))
		count = source.count;
	for(auto i = 0; i < count; i++)
		area_set(source.data[i], type);
}

static void set_herbs(short unsigned i) {
	if(chance(50))
		area_set(i, HerbsEmpty);
	else if(chance(50))
		area_set(i, HerbsFew);
	else
		area_set(i, HerbsMany);
}

static void some_herbs(const abox& rc) {
	area_set(rc, set_herbs, xrand(3, 6));
}

static void some_thorns(const abox& rc) {
	area_set(rc, ThornBush, 15);
}

static void some_treasures(const abox& rc) {
	drop_items(rc, RandomTreasure, xrand(3, 8));
}

static void set_gas_trap(short unsigned index) {
	area_set(index, GasTrap);
	area_set(index, Hidden);
}

static void gas_room_traps(const abox& rc) {
	place(rc, set_gas_trap, 0, rc.w * rc.h);
}

static void few_ignot(const abox& rc) {
	drop_items(rc, RandomIgnot, xrand(1, 2));
}

static void area_chest(short unsigned i) {
	if(chance(60)) {
		area_set(i, Chest);
		if(chance(70)) {
			// Not all chest is fulled with items
			drop_item(i, RandomLoot, 10);
			if(chance(30))
				drop_item(i, RandomLoot, 20);
		} else {
			// Maybe mimic chest?
		}
	} else {
		area_set(i, ChestLocked);
		drop_item(i, RandomLoot, 20);
		if(chance(50))
			drop_item(i, RandomLoot, 20);
		if(chance(20))
			drop_item(i, RandomLoot, 20);
	}
}

static void change(const abox& rc, featuren from, featuren to) {
	auto x2 = rc.x + rc.w;
	auto y2 = rc.y + rc.h;
	for(auto y = rc.y; y < y2; y++) {
		for(auto x = rc.x; x < x2; x++) {
			auto i = m2i(x, y);
			if(area->features[i] == from) {
				area->features[i] = to;
				if(to == DoorHidden)
					area_set(i, Hidden);
			}
		}
	}
}

static void lock_doors(const abox& rc) {
	change(rc, Door, DoorLocked);
}

static void hidden_doors(const abox& rc) {
	change(rc, Door, DoorHidden);
}

static void shape_cave_entrance(const abox& rc) {
	area_set(rc.center(), ShapeCave, maprnd(all_around_straight), Cave, WallCave, Cave, DeepWater);
}

static void one_chest(const abox& rc) {
	place(rc, area_chest, is_up_wall, 1);
}

static void some_chest(const abox& rc) {
	place(rc, area_chest, is_up_wall, xrand(1, 3));
}

static void water_area(const abox& rc) {
	area_set(rc.resize(1, 1), DeepWater);
}

static void some_blood(const abox& rc) {
	area_set(rc, Blood, 5);
}

static void unnatural_dark(const abox& rc) {
	area_set(rc, Darkened);
}

static void some_bones(const abox& rc) {
	drop_items(rc, Bones, xrand(1, 3));
}

static void some_ice(const abox& rc) {
	area_set(rc, Iced, 20);
}

static void one_item(const abox& rc) {
	drop_items(rc, sites[site->type].items, 1);
}

static void chance_treasure(const abox& rc) {
	if(chance(30))
		drop_items(rc, RandomTreasure, xrand(1, 3));
}

static void one_treasure(const abox& rc) {
	drop_items(rc, RandomTreasure, xrand(1, 3));
}

static void one_wall(const abox& rc) {
	drop_tiles(rc, wall_tile(), 1);
}

static void many_web(const abox& rc) {
	area_set(rc, Webbed, 30);
}

static void many_blood(const abox& rc) {
	area_set(rc, Blood, 80);
}

static void some_web(const abox& rc) {
	area_set(rc, Webbed, 5);
}

static void some_trees(const abox& rc) {
	area_set(rc, Tree, 10);
}

static void many_trees(const abox& rc) {
	area_set(rc, Tree, 20);
}

static void many_treasures(const abox& rc) {
	drop_items(rc, RandomTreasure, xrand(12, 18));
}

static void some_items(const abox& rc) {
	drop_items(rc, sites[site->type].items, xrand(2, 4));
}

static void place_usual_traps() {
	place_traps_in_corridors(xrand(4, 10), RandomTrap, true);
}

static void chance_loot(const abox& rc) {
	if(chance(30))
		drop_items(rc, RandomLoot, 1);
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

static void dig_dungeon_rooms() {
	for(auto& e : locations)
		landscapes[area->type].rooms(e);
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

static bool can_place_room(const abox& rc) {
	auto r1 = rc.resize(-1, -1);
	for(auto& e : locations) {
		if(r1.intersect(e))
			return false;
	}
	return true;
}

static bool add_dungeon_room(const abox& bounds, int w, int h) {
	if(w + 4 > bounds.w || h + 4 > bounds.h)
		return false;
	for(int attempt = 0; attempt < 200; attempt++) {
		abox rc = {
			bounds.x + xrand(2, bounds.w - w - 2),
			bounds.y + xrand(2, bounds.h - h - 2),
			w, h
		};
		if(!can_place_room(rc))
			continue;
		locations.add(rc);
		return true;
	}
	return false;
}

static bool place_dungeon_rooms(const abox& bounds, const dungeonparams& e) {
	for(int i = 0; i < area->stats.rooms; i++) {
		auto w = xrand(e.width_min, e.width_max);
		auto h = xrand(e.height_min, e.height_max);
		if(!add_dungeon_room(bounds, w, h))
			return false;
	}
	return true;
}

static bool place_secret_rooms(const abox& bounds) {
	for(int i = 0; i < area->stats.secrets; i++) {
		auto w = xrand(3, 5);
		auto h = xrand(3, 5);
		if(!add_dungeon_room(bounds, w, h))
			return false;
	}
	return true;
}

static int box_distance(const abox& a, const abox& b) {
	int dx = 0, dy = 0;
	if(a.x + a.w <= b.x)
		dx = b.x - a.x - a.w + 1;
	else if(b.x + b.w <= a.x)
		dx = a.x - b.x - b.w + 1;
	if(a.y + a.h <= b.y)
		dy = b.y - a.y - a.h + 1;
	else if(b.y + b.h <= a.y)
		dy = a.y - b.y - b.h + 1;
	return dx + dy;
}

static void create_dungeon_links() {
	dungeon_links.clear();
	for(int i = 0; i < area->stats.rooms; i++) {
		for(int j = i + 1; j < area->stats.rooms; j++) {
			auto d = box_distance(
				locations.data[i],
				locations.data[j]
			);
			dungeon_links.add({
				(unsigned char)i,
				(unsigned char)j,
				(short)(d + xrand(0, 2))
				});
		}
	}
	dungeon_links.sort(compare_dungeon_link);
}

static void prepare_dungeon_groups() {
	for(int i = 0; i < area->stats.rooms; i++) {
		dungeon_groups[i] = i;
		dungeon_connections[i] = 0;
	}
}

static void merge_dungeon_groups(int i1, int i2) {
	auto g1 = dungeon_groups[i1];
	auto g2 = dungeon_groups[i2];
	for(int i = 0; i < area->stats.rooms; i++) {
		if(dungeon_groups[i] == g2)
			dungeon_groups[i] = g1;
	}
}

static void block_box(const abox& rc) {
	for(int y = rc.y; y < rc.y + rc.h; y++) {
		for(int x = rc.x; x < rc.x + rc.w; x++)
			movement_rate[m2i(x, y)] = Blocked;
	}
}

static void prepare_corridor_wave(const abox& bounds, bool extra) {
	clear_path();
	auto inner = bounds.resize(1, 1);
	for(int i = 0; i < mps * mps; i++) {
		if(!inner.have(apos((unsigned short)i)))
			movement_rate[i] = Blocked;
		else if(extra && !area_iswall(i))
			movement_rate[i] = Blocked;
	}
	for(auto& e : locations)
		block_box(e.resize(-1, -1));
}

static bool wallwe(short unsigned n, directionn d) {
	auto dw = round(d, West);
	if(dw != Blocked && !area_iswall(to(n, dw)))
		return false;
	auto de = round(d, East);
	if(de != Blocked && !area_iswall(to(n, de)))
		return false;
	return true;
}

static unsigned short corridor_port(const abox& rc) {
	auto d = maprnd(strait_direction);
	auto n = side(rc, d);
	if(!n)
		return Blocked;
	n = to(n, d, Blocked);
	if(!wallwe(n, d))
		return Blocked;
	return n;
}

static unsigned short corridor_next(unsigned short i) {
	auto cost = movement_rate[i];
	auto result = (unsigned short)Blocked;
	for(auto d : strait_direction) {
		auto i1 = to(i, d, Blocked);
		if(i1 == Blocked)
			continue;
		if(movement_rate[i1] >= cost)
			continue;
		cost = movement_rate[i1];
		result = i1;
	}
	return result;
}

static bool find_corridor(const abox& bounds, unsigned short i1, unsigned short i2, bool extra) {
	if(i1 == Blocked || i2 == Blocked)
		return false;
	auto inner = bounds.resize(1, 1);
	if(!inner.have(apos(i1)) || !inner.have(apos(i2)))
		return false;
	prepare_corridor_wave(bounds, extra);
	// Doors is valid
	movement_rate[i1] = NotCalculatedMovement;
	movement_rate[i2] = NotCalculatedMovement;
	// Wave in one point
	make_wave(i1, i1, false);
	return movement_rate[i2] != Blocked;
}

static bool dig_corridor(unsigned short i1, unsigned short i2, featuren door) {
	if(movement_rate[i2] == Blocked)
		return false;
	auto floor = floor_tile();
	auto i = i2;
	while(i != i1) {
		auto next = corridor_next(i);
		if(next == Blocked)
			return false;
		if(area_iswall(i))
			area_set(i, floor);
		i = next;
	}
	if(area_iswall(i1))
		area_set(i1, floor);
	if(door) {
		area_set(i1, door);
		area_set(i2, door);
	}
	return true;
}

static bool create_corridor(int n1, int n2, bool extra, featuren door) {
	const int max_attempts = 24;
	const int max_length = 20;
	auto bounds = dungeon_bounds();
	auto& r1 = locations.data[n1];
	auto& r2 = locations.data[n2];
	unsigned short best1 = Blocked;
	unsigned short best2 = Blocked;
	unsigned short best_cost = Blocked;
	for(int attempt = 0; attempt < max_attempts; attempt++) {
		auto i1 = corridor_port(r1);
		auto i2 = corridor_port(r2);
		if(i1 == Blocked || i2 == Blocked)
			continue;
		// Do not going into other rooms border wall
		bool blocked = false;
		for(size_t n = 0; n < locations.count; n++) {
			if(n != n1 && locations.data[n].resize(-1, -1).have(apos(i1)))
				blocked = true;
			if(n != n2 && locations.data[n].resize(-1, -1).have(apos(i2)))
				blocked = true;
		}
		if(blocked)
			continue;
		if(extra && (!area_iswall(i1) || !area_iswall(i2)))
			continue;
		auto p1 = apos(i1);
		auto p2 = apos(i2);
		auto distance = iabs(p1.x - p2.x) + iabs(p1.y - p2.y);
		if(distance + 1 > max_length)
			continue;
		if(distance >= best_cost)
			continue;
		if(!find_corridor(bounds, i1, i2, extra))
			continue;
		auto cost = movement_rate[i2];
		if(cost + 1 > max_length || cost >= best_cost)
			continue;
		best_cost = cost;
		best1 = i1;
		best2 = i2;
		if(cost <= 2)
			break;
	}
	if(best1 == Blocked)
		return false;
	// Reset wave for next best variant
	if(!find_corridor(bounds, best1, best2, extra))
		return false;
	return dig_corridor(best1, best2, door);
}

static bool connect_dungeon_rooms(featuren door) {
	prepare_dungeon_groups();
	int count = 0;
	for(auto& e : dungeon_links) {
		if(dungeon_groups[e.i1] == dungeon_groups[e.i2])
			continue;
		if(!create_corridor(e.i1, e.i2, false, door))
			continue;
		e.connected = true;
		merge_dungeon_groups(e.i1, e.i2);
		dungeon_connections[e.i1]++;
		dungeon_connections[e.i2]++;
		if(++count == area->stats.rooms - 1)
			return true;
	}
	return false;
}

static void connect_dungeon_extra(int count, featuren door) {
	for(auto& e : dungeon_links) {
		if(count <= 0)
			break;
		if(e.connected)
			continue;
		if(e.distance > 12)
			continue;
		if(dungeon_connections[e.i1] >= 4)
			continue;
		if(dungeon_connections[e.i2] >= 4)
			continue;
		if(!create_corridor(e.i1, e.i2, true, door))
			continue;
		e.connected = true;
		dungeon_connections[e.i1]++;
		dungeon_connections[e.i2]++;
		count--;
	}
}

static bool validate_dungeon() {
	if(!area->stats.rooms)
		return false;
	auto start = locations.data[0].center();
	if(area_iswall(start))
		return false;
	clear_path();
	block_tiles(false);
	block_features(true);
	make_wave(start, start, true);
	for(unsigned n = 0; n < locations.count; n++) {
		auto& rc = locations.data[n];
		auto secret = (n >= area->stats.rooms);
		bool has_floor = false;
		for(int y = rc.y; y < rc.y + rc.h; y++) {
			for(int x = rc.x; x < rc.x + rc.w; x++) {
				auto i = m2i(x, y);
				if(area_iswall(i))
					continue;
				has_floor = true;
				auto reachable = movement_rate[i] != Blocked;
				if(reachable == secret)
					return false;
			}
		}
		if(!has_floor)
			return false;
	}
	return true;
}
static void create_room_locations(int minimum, int maximum) {
	locations.sort(compare_location);
	area->stats.rooms = xrand(minimum, maximum);
	if(area->stats.rooms > locations.count)
		area->stats.rooms = (unsigned char)locations.count;
	locations.count = area->stats.rooms;
}

static bool gen_city() {
	create_city_level(crcm, 0);
	create_room_locations(16, 22);
	dig_dungeon_rooms();
	return true;
}

static bool gen_overland() {
	create_overland_level(crcm, 0);
	locations.sort(compare_location);
	size_t maximum_count = xrand(8, 12);
	if(locations.count > maximum_count)
		locations.count = maximum_count;
	area->stats.rooms = (unsigned char)locations.count;
	dig_dungeon_rooms();
	return true;
}

static void resize_rooms(int size) {
	for(auto& e : locations) {
		auto n = imin(size, (e.minimum() - 3) / 2);
		if(n > 0)
			e = e.resize(n, n);
	}
}

static bool gen_cave() {
	auto bounds = dungeon_bounds();
	create_overland_level(bounds, 0);
	resize_rooms(2);
	create_room_locations(8, 14);
	dig_dungeon_rooms();
	create_dungeon_links();
	if(!connect_dungeon_rooms(NoFeature))
		return false;
	connect_dungeon_extra(3, NoFeature);
	return true;
}

tilen wall_tile() {
	return landscapes[area->type].wall;
}

tilen floor_tile() {
	return landscapes[area->type].floor;
}

static void place_none(const abox& rc) {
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

static void place_floor(const abox& rc) {
	area_set(rc, floor_tile());
}

static void place_cave(const abox& rc) {
	if(rc.maximum() < 5) {
		place_floor(rc);
		return;
	}
	auto wall = wall_tile();
	auto floor = floor_tile();
	area_set(rc, floor);
	short unsigned i = apos(rc.x + xrand() % rc.w, rc.y);
	area_set(i, ShapeCircle, maprnd(all_around_straight), floor, floor, floor, wall);
	i = apos(rc.x + xrand() % rc.w, rc.y + rc.h - 1);
	area_set(i, ShapeCircle, maprnd(all_around_straight), floor, floor, floor, wall);
	i = apos(rc.x, rc.y + xrand() % rc.h);
	area_set(i, ShapeCircle, maprnd(all_around_straight), floor, floor, floor, wall);
	i = apos(rc.x + rc.w - 1, rc.y + xrand() % rc.h);
	area_set(i, ShapeCircle, maprnd(all_around_straight), floor, floor, floor, wall);
	if(rc.maximum() >= 6) {
		auto count = xrand(1, 3);
		drop_tiles(rc, wall_tile(), count);
	}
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
		area_set(i, ShapeCircle, maprnd(all_around_straight), DeepWater, DeepWater, DeepWater, DeepWater);
	}
}

static void create_site(siten type) {
	if(current_box_index >= locations.count)
		return; // Overflow locations.
	site = bsdata<sitei>::add();
	if(!site)
		return; // Memory overflow. Not create site.
	type = random(type); auto& e = sites[type];
	site->set(locations.data[current_box_index++]);
	site->type = type;
	site->area_index = current_area;
	site->owner = 0xFFFF;
	site->flags = e.flags;
	for(auto proc : e.additional) {
		if(!proc)
			break;
		proc(*site);
	}
	if(details[area->detail].rooms)
		details[area->detail].rooms(*site);
	if(site->is(TradeGoods))
		drop_items(*site, e.items, xrand(3, 8));
	auto center = site->center();
	if(e.owner) {
		create_creature(center, e.owner);
		set_owner();
	}
	if(e.feature) {
		// area_set(center, floor_tile());
		area_set(center, e.feature);
	}
	site->update();
	site->wait();
#ifdef DEBUG_SHOW_SITE
	explore_all_area();
	show_area_map();
#endif
}

static void create_site(siten type, int count) {
	for(int i = 0; i < count; i++)
		create_site(type);
}

static bool gen_dungeon() {
	auto& e = maprnd(dungeon_types);
	auto bounds = dungeon_bounds();
	auto count = xrand(e.count_min, e.count_max);
	if(area->is(Massive))
		count += 6;
	if(count > dungeon_max_rooms)
		count = dungeon_max_rooms;
	// Secret rooms must be rare.
	// Chance is 20% for one room on level and another 20% for second.
	area->stats.secrets = 0;
	auto chance_secrets = 20;
	if(area->detail == Ancient)
		chance_secrets += 40;
	if(chance(chance_secrets)) {
		area->stats.secrets++;
		if(chance(20))
			area->stats.secrets++;
	}
	area->stats.rooms = count - area->stats.secrets;
	if(!place_dungeon_rooms(bounds, e))
		return false;
	if(!place_secret_rooms(bounds))
		return false;
	dig_dungeon_rooms();
	create_dungeon_links();
	if(!connect_dungeon_rooms(Door))
		return false;
	connect_dungeon_extra(e.links, Door);
	return validate_dungeon();
}

static void area_random_sites(int count, siten group) {
	if(count <= 0)
		return;
	adat<siten> source;
	for(auto v : details[area->detail].random)
		source.add(v);
	auto ps = random_group(group);
	if(ps) {
		for(auto v : random_group(group)) {
			if(sites[v].chance && !chance(sites[v].chance))
				continue;
			source.add(v);
		}
	} else
		source.add(group);
	zshuffle(source.data, source.count);
	if(source.count) {
		for(int i = 0; i < count; i++)
			create_site(source.data[i % source.count]);
	}
}

static void area_generate_sites(const landscapei& e) {
	if(e.levels) {
		// Stairs up automatic generated, when is underground
		if(area->level > 0)
			create_site(StairsUpRoom);
		auto pn = find_location(area->index);
		if(pn) {
			if(area->level <= pn->levels)
				create_site(StairsDownRoom);
		} else {
			// Stairs down generated when dungeon is not enough deep
			if(area->level <= e.levels || chance(40))
				create_site(StairsDownRoom);
		}
	}
	// Generate fixed sites by detail
	for(auto v : details[area->detail].fixed)
		create_site(v);
	// Generate fixed sites by landscape
	for(auto v : e.fixed)
		create_site(v);
	// Generate random sites
	if(e.random_count)
		area_random_sites(xrand(e.random_count / 2, e.random_count), e.random);
	if(area->stats.rooms > current_box_index) {
		auto site = e.last;
		if(!site)
			site = e.random;
		if(site)
			area_random_sites(area->stats.rooms - current_box_index, site);
	}
}

static void area_generate_treasure_rooms(const landscapei& e) {
	pushvalue<current_box_index> push(area->stats.rooms);
	for(auto i = 0; i < area->stats.secrets; i++)
		create_site(TreasureRoom);
}

static void area_generate_finale(const landscapei& e) {
	if(details[area->detail].prepare)
		details[area->detail].prepare();
	for(auto proc : e.prepare) {
		if(proc)
			proc();
	}
	area_correct_tiles();
}

static void area_generate_start(landscapen type, short unsigned index, unsigned char level, const landscapei& e) {
	area->clear();
	area->type = type;
	area->index = index;
	area->level = level;
	area->detail = random(e.detail);
	locations.clear();
	current_box_index = 0;
	// Basic landscape
	place(e.filler);
	place(FootHill, e.hills);
	place(FootMud, e.mud);
	place(Tree, e.trees);
}

void area_generate(landscapen type, short unsigned index, unsigned char level) {
	auto& e = landscapes[type];
	area = bsdata<areai>::add();
	if(!area)
		return;
	current_area = getbsi(area);
	for(int attemp = 0; attemp < 20; attemp++) {
		area_generate_start(type, index, level, e);
		if(!e.generator())
			continue;
		area_generate_sites(e);
		area_generate_treasure_rooms(e);
		area_generate_finale(e);
		return; // All correct
	}
	// Incorrect generated area. Generate just like overland
	area_generate_start(type, index, level, e);
	gen_overland();
	area_generate_sites(e);
	area_generate_treasure_rooms(e);
	area_generate_finale(e);
}

detaili details[] = {
	{"General"},
	{"Ancient", {EmptyRoom}, {}, some_web},
	{"Dark", {EmptyRoom, DarkenedRoom}},
	{"Unholy", {EmptyRoom, EvilTemple}, {CursedGraveyard, CursedRoom}},
	{"Cold", {EmptyRoom}, {}, some_ice},
	{"Massive", {EmptyRoom}, {EmptyRoom, LootRoom}},
}; static_assert(lenghtof(details) == LastDetail + 1);
landscapei landscapes[] = {
	{"Plains", Grass, WallBuilding, WoodenFloor, General, 2, 3, 2, gen_overland, place_none, 0, {CaveEntrance, CaveEmpthy, HerdAnimals}, RandomWilderness, 3},
	{"Forest", Grass, WallBuilding, WoodenFloor, General, 10, 2, 0, gen_overland, place_none, 0, {HerbsPlace}, RandomWilderness, 6},
	{"DeepForest", Grass, WallBuilding, WoodenFloor, General, 20, 2, 0, gen_overland, place_none, 0, {HerbsPlace, PredatorsAnimals}, RandomWilderness, 4},
	{"Swamp", Grass, WallBuilding, WoodenFloor, General, 3, 2, 20, gen_overland, place_none, 0},
	{"Hills", Grass, WallBuilding, WoodenFloor, General, 4, 20, 1, gen_overland, place_none, 0},
	{"Mountains", Grass, WallBuilding, WoodenFloor, General, 3, 30, 1, gen_overland, place_none, 0},
	{"Peaks", Grass, WallBuilding, WoodenFloor, General, 2, 3, 2, gen_overland, place_none, 0},
	{"River", Grass, WallBuilding, WoodenFloor, General, 2, 3, 2, gen_overland, place_none, 0},
	{"Caves", WallCave, WallCave, Cave, RandomDetail, 0, 0, 0, gen_dungeon, place_floor, 2, {}, RandomCaveSites, 0, RandomCaveSites, {place_usual_traps}},
	{"Mines", WallCave, WallCave, Cave, RandomDetail, 0, 0, 0, gen_cave, place_cave, 2, {}, RandomCaveSites},
	{"Ruins", WallDungeon, WallDungeon, Dungeon, RandomDetail, 0, 0, 0, gen_dungeon, place_floor, 3, {}, RandomCaveSites, 0, RandomCaveSites, {place_usual_traps}},
	{"Village", Grass, WallBuilding, WoodenFloor, General, 4, 4, 4, gen_city, place_house, 0, {CharacterHouse, ElderHouse, AlchemyLab}, RandomBuilding, 8, PeasantHouse, {generate_random_npc}},
}; static_assert(lenghtof(landscapes) == Village + 1);
createsitei sites[] = {
	{EmptyRoom, 0, NoFeature, {}, Human, {EncounterNPC}, NoItem, {}},
	{LootRoom, 0, NoFeature, {}, Human, {EncounterNPC}, RandomLoot, {chance_loot}},
	{StairsUpRoom, 0, StairsUp, {}, Human, {MarkMap}},
	{StairsDownRoom, 0, StairsDown, {}, Human, {MarkMap}},
	{CaveEntrance, 0, StairsDown, {}, Human, {MarkMap}, NoItem, {shape_cave_entrance}},
	{CaveEmpthy, 0, NoFeature, {}, Human, {}, NoItem, {shape_cave_entrance}},
	{StatueRoom, 20, Statue, {}, Human, {MarkMap}, RandomLoot},
	{MonstersLair, 0, NoFeature, {}, CurrentDweller, {HostileEncounter}, RandomLoot, {some_blood, one_chest}},
	{SwarmLair, 0, NoFeature, {}, RandomSwarm, {HostileEncounter}, RandomLoot, {some_bones, one_treasure}},
	{PeaceLair, 0, NoFeature, {}, CurrentDweller, {}, RandomLoot, {}},
	{Lake, 0, NoFeature, {}, {}, {}, NoItem, {gen_lake}},
	{CursedGraveyard, 0, Grave, {}, RandomUndeadLow, {MarkMap, HostileEncounter}, RandomLoot, {one_chest}},
	{CursedRoom, 0, NoFeature, {}, RandomUndeadLow, {MarkMap, HostileEncounter}, RandomLoot, {some_blood}},
	{EvilTemple, 0, AltarEvil, {}, RandomUndeadLow, {MarkMap, HostileEncounter}, RandomLoot, {some_blood}},
	{NeutralTemple, 0, AltarNeutral, {}, CurrentDweller, {MarkMap, HostileEncounter}, RandomLoot, {}},
	{GoodTemple, 0, AltarGood, {}, Human, {MarkMap}, RandomLoot, {}},
	{ForgottenShrine, 0, RandomAltar, {}, Human, {MarkMap}, RandomLoot, {some_treasures}},
	{AbandonedForge, 40, Furnance, {}, Human, {MarkMap}, RandomIgnot, {few_ignot, one_chest}},
	{FoodStorage, 0, NoFeature, {}, Rat, {MarkMap, HostileEncounter}, RandomFood, {some_web, some_items}},
	{WaterCistern, 0, NoFeature, {}, Human, {MarkMap}, RandomLoot, {water_area}},
	{SpiderNest, 0, NoFeature, {}, LargeSpider, {MarkMap, HostileEncounter}, RandomLoot, {many_web}},
	{DarkenedRoom, 0, NoFeature, {}, RandomUndeadLow, {MarkMap, HostileEncounter}, NoItem, {unnatural_dark, some_blood, chance_loot}},
	{TreasureRoom, 0, NoFeature, {}, {}, {MarkMap}, RandomTreasure, {many_treasures, many_web, some_chest}},
	{HerbsPlace, 0, NoFeature, {}, {}, {MarkMap}, NoItem, {some_herbs}},
	{OreDiposits, 0, NoFeature, {}, {}, {MarkMap}, RandomOre, {some_items}},
	{GemDiposits, 0, NoFeature, {}, {}, {MarkMap}, RandomGem, {some_items}},
	{GateRoom, 10, GatePortal, {}, {}, {MarkMap}, RandomLoot, {}},
	{AlchemyLab, 15, AlchemyTable, {}, {}, {MarkMap}, RandomPotion, {}},
	{LivingStatuesRoom, 20, NoFeature, {}, {}, {}, RandomLoot, {}},
	{BleedingPlace, 0, NoFeature, {}, Goblin, {HostileEncounter}, NoItem, {many_blood}},
	{AncientLibrary, 40, NoFeature, {}, {}, {}, RandomTome, {some_web}},
	{DeadlyRoom, 0, NoFeature, {}, Goblin, {HostileEncounter}, NoItem, {some_blood}},
	{ChargedRoom, 0, NoFeature, {}, {}, {}, RandomRod, {}},
	{CrackedRoom, 0, NoFeature, {}, {}, {}, RandomOre, {}},
	{ManaFilledRoom, 0, NoFeature, {}, {}, {}, NoItem, {}},
	{PoolRoom, 10, Pool, {}, {}, {}, RandomLoot, {}},
	{GasRoom, 0, NoFeature, {}, {}, {}, RandomLoot, {one_chest, gas_room_traps}},
	{ThornedArea, 0, NoFeature, {}, {}, {MarkMap}, NoItem, {some_thorns}},
	{LightTreeArea, 0, NoFeature, {}, {}, {MarkMap}, NoItem, {some_trees}},
	{DeepTreeArea, 0, NoFeature, {}, {}, {MarkMap}, NoItem, {many_trees}},
	{Blacksmith, 0, Furnance, {}, {}, {MarkMap}, RandomWeapon},
	{Temple, 0, AltarGood, PriestOfGod, {}, {MarkMap, EncounterNPC}, RandomTreasure},
	{Barracs, 0, NoFeature, MilitaLeader, Milita, {MarkMap, TradeGoods}, RandomWeapon},
	{Tavern, 0, NoFeature, DwarfBartender, {}, {MarkMap, EncounterNPC}, NoItem},
	{ArmoryShop, 0, NoFeature, DwarfSmith, {}, {MarkMap, TradeGoods}, RandomArmorOrShield},
	{WeaponSmith, 0, NoFeature, DwarfSmith, {}, {MarkMap, EncounterNPC, TradeGoods}, RandomWeapon},
	{GeneralShop, 0, NoFeature, Trader, {}, {MarkMap, TradeGoods}, RandomFood},
	{JewellerShop, 0, NoFeature, DwarfJeweller, {}, {MarkMap, TradeGoods}, RandomJewelry},
	{CharacterHouse, 0, StairsDown, {}, {}, {MarkMap}, RandomLoot, {}},
	{PeasantHouse, 0, NoFeature, {}, RandomFamily, {}},
	{ElderHouse, 0, NoFeature, Elder, RandomPeasant, {MarkMap}, RandomTreasure},
	{RatFilled, 0, NoFeature, {}, Rat, {HostileEncounter}, RandomTreasure, {some_blood}},
	{LockedHouse, 0, ChestLocked, {}, {}, {MarkMap}, RandomTreasure, {lock_doors}},
	{PredatorsAnimals, 0, NoFeature, {}, RandomPredators, {HostileEncounter}, RandomTreasure, {some_blood}},
	{HerdAnimals, 0, NoFeature, RandomHerdAnimals, {}, {MarkMap}},
}; static_assert(lenghtof(sites) == LastSite + 1);