/*
	Copyright 2026 by Pavel Chistyakov

	Licensed under the Apache License, Version 2.0 (the "License");
	you may not use this file except in compliance with the License.
	You may obtain a copy of the License at

	http://www.apache.org/licenses/LICENSE-2.0

	Unless required by applicable law or agreed to in writing, software
	distributed under the License is distributed on an "AS IS" BASIS,
	WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
	See the License for the specific language governing permissions and
	limitations under the License.
*/

#pragma once

typedef bool(*fnareais)(short unsigned i);
typedef void(*fnarea)(short unsigned i);

enum directionn : unsigned char;
enum featn : unsigned char;
enum monstern : unsigned char;
enum effectn : unsigned char;

struct creature;
struct item;

enum rendern : unsigned char {
	RenderShadow, RenderFeature, RenderWall, RenderCreature,
};
enum landscapen : unsigned char {
	Plains, Forest, DeepForest, Swamp, Hills, Mountains, Peaks, River,
	Caves, Mines, Ruins,
	Village,
	LastLandscape = Village, RandomDungeon,
	NoLandscape = 0xFF,
};
enum detailn : unsigned char {
	General, Ancient, Dark, Unholy, Cold, Massive,
	LastDetail = Massive, RandomDetail,
};
enum areafn : unsigned char {
	Explored, Visible, Hidden, Darkened, Blood, Iced, Webbed
};
enum tilen : unsigned char {
	NoTile,
	WoodenFloor, Cave, Dungeon, Grass, GrassCorupted, Rock, Sand, Snow, Lava,
	Water, DarkWater, DeepWater,
	WallCave, WallBuilding, WallDungeon, WallFire, WallIce,
	FirstWater = Water, LastWater = DeepWater
};
enum featuren : unsigned char {
	NoFeature,
	Tree, TreePalm, DeadTree,
	ThornBush, FootMud, FootHill, Grave,
	Statue, HiveHole, Hive, Hole,
	Plant, HerbsEmpty, HerbsFew, HerbsMany,
	AltarGood, AltarNeutral, AltarEvil,
	Pit, AcidTrap, FireTrap, GasTrap, SnakeTrap,
	Pool, Door, OpenedDoor, DoorHidden, DoorLocked, StuckDoor,
	StairsUp, StairsDown,
	GreenPool, RedPool,
	GatePortal, OpenedGatePortal,
	Furnance, Apparatus,
	Chest, ChestLocked, ChestOpen, AlchemyTable,
	FirstTrap = Pit, LastTrap = SnakeTrap, LastFeature = AlchemyTable,
	RandomAltar, RandomTrap,
};
enum siten : unsigned char {
	EmptyRoom, LootRoom,
	StairsUpRoom, StairsDownRoom, CaveEntrance, CaveEmpthy,
	StatueRoom,
	MonstersLair, SwarmLair, PeaceLair,
	Lake, CursedGraveyard, CursedRoom,
	EvilTemple, NeutralTemple, GoodTemple, ForgottenShrine,
	AbandonedForge, FoodStorage, WaterCistern, SpiderNest, DarkenedRoom, TreasureRoom, HerbsPlace,
	OreDiposits, GemDiposits, GateRoom, AlchemyLab, LivingStatuesRoom,
	BleedingPlace, AncientLibrary, DeadlyRoom, ChargedRoom, CrackedRoom, ManaFilledRoom,
	PoolRoom, GasRoom,
	ThornedArea, LightTreeArea, DeepTreeArea,
	Blacksmith, Temple, Barracs, Tavern,
	ArmoryShop, WeaponSmith, GeneralShop, JewellerShop,
	CharacterHouse, PeasantHouse, ElderHouse,
	RatFilled, LockedHouse,
	PredatorsAnimals, HerdAnimals,
	LastSite = HerdAnimals,
	RandomHouse, RandomBuilding, RandomWilderness, RandomCaveSites,
};
enum shapen : unsigned char {
	ShapeCave, ShapeCircle,
};
enum sitef : unsigned char {
	SiteSearched, SiteLearned, MarkMap, EncounterNPC, TradeGoods, HostileEncounter,
};
enum indexn : unsigned short {
	IndexStairsUp = 0xFF00, IndexStairsDown,
	IndexNorthSide, IndexEastSide, IndexSouthSide, IndexWestSide,
	NotCalculatedMovement = 0xFFF0, Blocked = 0xFFFF,
};
enum itemn : unsigned char;

const short mps = 64;
const int wmp_ex = 64;
const int wmp_ey = 48;

extern const char* site_look[];
extern unsigned short current_area;
extern unsigned short movement_rate[mps * mps];
extern landscapen world_tiles[mps * mps];

constexpr inline short unsigned m2i(unsigned char x, unsigned char y) { return y * mps + x; }

inline bool left_side(short unsigned i) { return (i % mps) == 0; }
inline bool right_side(short unsigned i) { return (i % mps) == (mps - 1); }
inline bool up_side(short unsigned i) { return (i / mps) == 0; }
inline bool down_side(short unsigned i) { return (i / mps) == (mps - 1); }

struct sitefc {
	unsigned data = 0;
	sitefc() = default;
	template<typename... Ts> constexpr sitefc(Ts... args) { (set(args), ...); }
	constexpr void clear() { data = 0; }
	constexpr bool is(sitef v) const { return (data & (1 << v)) != 0; }
	constexpr void set(sitef v) { data |= (1 << v); }
};

struct apos {
	unsigned char x, y;
	constexpr apos() : x(0xFF), y(0xFF) {}
	constexpr apos(int x, int y) : x((unsigned char)x), y((unsigned char)y) {}
	constexpr apos(short unsigned v) : x(v % mps), y(v / mps) {}
	constexpr explicit operator bool() const { return x < mps && y < mps; }
	constexpr operator unsigned short() const { return y * mps + x; }
	constexpr bool operator==(apos v) const { return y == v.y && x == v.x; }
	constexpr bool operator!=(apos v) const { return y != v.y || x != v.x; }
	constexpr apos to(unsigned char dx, unsigned char dy) { return {x + dx, y + dy}; }
};

struct aframe {
	unsigned char start, count;
	constexpr explicit operator bool() const { return count > 0; }
	short unsigned get(unsigned char r) const { return start + r % count; }
	short unsigned next() const { return start + count; }
};

struct abox : apos {
	unsigned char w, h;
	constexpr abox() : apos(), w(0), h(0) {}
	constexpr abox(int x, int y, int w, int h) : apos(x, y), w((unsigned char)w), h((unsigned char)h) {}
	constexpr bool have(apos v) const { return v.x >= x && v.x < (x + w) && v.y >= y && v.y < (y + h); }
	constexpr void correct() { if((x + w) > mps) x = mps - w; if((y + h) > mps) y = mps - h; }
	constexpr void clip() { if((x + w) > mps) w = mps - x; if((y + h) > mps) h = mps - y; }
	constexpr apos center() const { return apos(x + w / 2, y + h / 2); }
	constexpr apos ru() const { return apos(x + w - 1, y); }
	constexpr apos rd() const { return apos(x + w - 1, y + h - 1); }
	constexpr apos lu() const { return apos(x, y); }
	constexpr apos ld() const { return apos(x, y + h - 1); }
	constexpr int area() const { return h * w; }
	constexpr bool intersect(const abox& b) const { return x < b.x + b.w && x + w > b.x && y < b.y + b.h && y + h > b.y; }
	constexpr int maximum() const { return (w > h) ? w : h; }
	constexpr int minimum() const { return (w < h) ? w : h; }
	constexpr abox resize(int dx, int dy) const { return abox(x + dx, y + dy, w - dx * 2, h - dy * 2); }
	constexpr void set(const abox& v) { x = v.x; y = v.y; h = v.h;  w = v.w; }
};

struct createsitei {
	typedef void(*fnsite)(const abox& rc);
	siten			id;
	char			chance; // Chance to appear. 0 - is always appear when rolled to generate.
	featuren		feature; // Feature located in center of this site 
	monstern		owner, encounter; // Encounter monsters
	sitefc			flags; // Any specific flags
	itemn			items; // Search item reveal or search items
	fnsite			additional[4]; // Additional site initialization
	bool			is(sitef v) const { return flags.is(v); }
};
extern createsitei sites[];

struct sitei : abox {
	siten			type;
	short unsigned	area_index;
	short unsigned	owner; // Creature owner
	unsigned		refresh; // Wait to this time until next spam
	sitefc			flags;
	unsigned char	killed; // Fresh body. If have one, random encounter banned. Each hour is 50% that body elliminated.
	bool			apply(effectn spell, bool run);
	void			applyfail(effectn spell);
	creature*		getowner() const;
	bool			is(sitef v) const { return flags.is(v); }
	bool			ispresent() const { return area_index == current_area; }
	bool			ismarkable() const { return flags.is(MarkMap); }
	void			set(sitef v) { flags.set(v); }
	void			set(const abox& v) { abox::set(v); }
	void			update();
	void			wait();
};
extern sitei* site;

struct areastati {
	unsigned char	rooms; // Count of rooms/buildings in area.
	unsigned char	secrets; // Count of secret (hidden from sigh) rooms/buildings.
};

struct areai {
	short unsigned	index; // Position on world map
	detailn			detail; // Detail modifier for area
	landscapen		type; // Original landscape type of area
	unsigned char	level; // Current level of dungeon. 0 is overland.
	unsigned char	params[mps * mps];
	tilen			tiles[mps * mps];
	featuren		features[mps * mps];
	unsigned char	flags[mps * mps];
	areastati		stats;
	constexpr explicit operator bool() const { return index != 0xFFFF; }
	int darkness() const;
	void clear();
	bool is(short unsigned i, featuren v) const { return features[i] == v; }
	bool is(detailn v) const { return detail == v; }
	bool isoverland() const { return level == 0; }
};
extern areai* area;

tilen floor_tile();
tilen wall_tile();

directionn move_lower(short unsigned start, short unsigned goal);
directionn move_greater(short unsigned start, short unsigned goal);
directionn area_look(apos s, apos d);

monstern random_encounter(siten v);

inline apos i2m(short unsigned v) { return {(unsigned char)(v % mps), (unsigned char)(v / mps)}; }
inline short unsigned p2i(const void* v) { return (tilen*)v - area->tiles; }
inline char unsigned* i2p(unsigned short v) { return (char unsigned*)area->tiles + v; }

short unsigned area_border(short unsigned index, directionn d);
short unsigned area_find(featuren v);
short unsigned area_free(short unsigned index, fnareais test_free, int max_radius = 5);
short unsigned area_nearest(short unsigned center, featuren v, int max_radius = 1);

apos random_pos(const abox& v);

const char* test_shapes();

int area_get_monsters(short unsigned i1, int radius);
int area_range(short unsigned i1, short unsigned i2);
int get_move_cost(featuren v);
int get_overland_move_cost(landscapen v);

directionn area_border(apos v);

sitei* find_site(apos m);

void area_change(tilen t1, tilen t2);
void area_change(featuren t1, featuren t2);
void area_correct_tiles();
void area_damage(const abox& m, int value, featn type);
void area_enter(short unsigned index, unsigned char level, short unsigned start, short unsigned travel_hours = 8);
void area_generate(landscapen type, short unsigned index, unsigned char level);
bool area_is(short unsigned i, areafn f);
bool area_iswall(short unsigned i);
bool area_have_monsters(short unsigned i1, int radius);
bool area_have_npc(short unsigned i1, int radius);
void area_los(short unsigned i, int r, fnareais test);
void area_hor(short unsigned i, tilen v, short unsigned count);
void area_remove(short unsigned i, areafn f);
void area_set(short unsigned i, areafn f);
void area_set(short unsigned i, fnarea f, int radius);
void area_set(short unsigned i, tilen v);
void area_set(short unsigned i, featuren v);
void area_set(const abox& m, areafn v);
void area_set(const abox& m, areafn v, int chance);
void area_set(const abox& m, featuren v);
void area_set(const abox& m, fnarea v, int count);
void area_set(const abox& m, tilen v);
void area_set(const abox& m, tilen v, int chance);
void area_set(const abox& m, featuren v, int chance);
void area_set(short unsigned i, shapen e, directionn d, tilen floor, tilen wall, tilen door, tilen center);
void area_set(short unsigned i, shapen e, directionn d, char symbol, tilen value);
void area_set(short unsigned i, shapen e, directionn d, char symbol, featuren value);
void area_ver(short unsigned i, tilen v, short unsigned count);
void block_creatures(const creature* ignore);
void block_features(bool ignore_doors);
void block_tiles(bool ignore_water);
void block_tiles(tilen v);
void block_zero();
void clear_path();
void explore_all_area();
bool is_area_road(short unsigned i);
bool is_corridor(short unsigned i);
bool is_feature(short unsigned i);
bool is_overland(landscapen v);
bool is_trap(featuren v);
bool is_free(featuren v, bool ignore_doors);
bool is_free(tilen v, bool water_free);
bool is_free_light(short unsigned i);
bool is_up_wall(short unsigned v);
bool is_wall(tilen v);
bool line_los(int x0, int y0, int x1, int y1, fnareais test);
void make_wave(short unsigned start, short unsigned goal, bool diagonal = true);
void update_los();
void world_set(short unsigned index, landscapen v);
void world_set(short unsigned index, landscapen v, int sx, int sy);