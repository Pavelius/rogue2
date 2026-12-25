#include "area.h"
#include "game.h"
#include "rand.h"
#include "slice.h"
#include "world.h"

crisisi crisis;
locationi* location;

static leveli village_levels[] = {
	{Ruins, 4},
	{}};
locationi location_data[] = {
	// Human kindom
	{GreenAcresVillage, m2i(32, 32), KingdomFaction, Village, Plains, village_levels},
	{LightWoodVillage, m2i(32, 19), KingdomFaction, Village, Forest},
	{DeppWoodVillage, m2i(39, 42), KingdomFaction, Village, DeepForest},
	{RiverSwampVillage, m2i(18, 32), KingdomFaction, Village, Swamp},
	{RedHillsVillage, m2i(46, 13), KingdomFaction, Village, Hills},
	// Other factions
	{DwarvenKindom, m2i(13, 17), DwarfFaction, Mines, Mountains},
	{OrkBloodPeaks, m2i(60, 18), OrkFaction, Caves, Mountains},
	{DarkElfAbbys, m2i(3, 26), DarkElfFaction, Caves, Mountains},
	{GoblinEndlessDungeon, m2i(49, 60), GoblinFaction, Caves, Hills},
	{UndeadDarkCitadel, m2i(3, 52), UndeadFaction, Ruins, Swamp},
	{DragonLair, m2i(39, 3), DragonFaction, Caves, Mountains},
	// Random dungeons
	{OldTower, m2i(27, 35), NeutralFaction, Ruins, Plains},
	{ActientTemple, m2i(32, 51), NeutralFaction, Ruins, DeepForest},
	{FloodedBurrows, m2i(15, 36), NeutralFaction, Ruins, Swamp},
	{ForgottenMine, m2i(45, 27), NeutralFaction, Mines, Hills},
	{ForestGrove, m2i(23, 16), NeutralFaction, Caves, Forest},
	// Secret dungeons
	{BanditLair, m2i(20, 22), BanditFaction, Caves, DeepForest},
	{AssassinsGuild, m2i(54, 39), NeutralFaction, Ruins, DeepForest},
};
static_assert(lenghtof(location_data) == LastLocation + 1, "Invalid locations count");

static landscapen decode(char c) {
	switch(c) {
	case 'p': return Plains;
	case 'f': return Forest;
	case 'd': return DeepForest;
	case 's': return Swamp;
	case 'h': return Hills;
	case 'M': return Mountains;
	case '^': return Peaks;
	case '~': return River;
	case 'V': return Village;
	default: return NoLandscape;
	}
}

locationi* find_location(short unsigned index) {
	for(auto& e : location_data) {
		if(e.index == index)
			return &e;
	}
	return 0;
}

locationi* find_location(short unsigned index, int range) {
	for(auto& e : location_data) {
		if(area_range(e.index, index)<=range)
			return &e;
	}
	return 0;
}

static void create_world_map() {
	static const char rows[][mps + 1] = {
		"^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^", // 0
		"^hMMhMMMhhhhMhhhhhhhMMMMMMMMMMMMMMMMMMMMhhhhhMhMhhhhMMhhhhhhhhh^", // 1
		"^hppphphphhhhhhhpphMMMMMMMMMMMMMMMMMMMMMMhhhhhhhhphhphhhhphphhh^", // 2
		"^hhppppppphhhhhhhhhMMMMMMMMMMMMMMMMMMMMMMhMMMMMhpppppppppppppph^", // 3
		"^hhpppphhhhMMMMhMhhMMMMMMMMMMMMMMMMMMMMMMMMhMMMhhhpppppppppppph^", // 4
		"^hpppphhhMMMMMMhMhhMMMMMMhhhhhMMMMMMMMMMMMhMMhhhhpppppppppppphM^", // 5
		"^hhphhMMMMMMMMMMMhhMMMMMMhpfhhhMMMMMMMMMMMhhhhhhhhhphpppppppphM^", // 6
		"^hhhhhMMMMMMMMMMMMhhhhMhhhhfhhhhhhhhhMMMMMMhhhhhhhhhhhpphphhphM^", // 7
		"^hphhhMMMMMMMMMhhMhhhhhh~ppfdfhhffhhhMMMMMMMhhhhhhhhhhhhhhhhhhM^", // 8
		"^hhhhhhMMMMMMMMMMhhhhhhh~pffddddffffhhMMMMMMhhhhhhhhhhhhhhhhhhM^", // 9
		"^hphhhhMMMMMMMMMhhhhfhhh~~ffdddddddfdhMMMMMMphhhhhhhhMMMhhhMhhh^", // 10
		"^hhhhhhhMMMMMMMMhhhhfhhhh~fffddddddddhhMMMMMhhphhhhhhMMMhMMhMhh^", // 11
		"^hhhMhhMhhhMMMMhhhhfffffh~~ffdddddfdddhhhhhhhhhpphhhMMMMMMMhMhh^", // 12
		"^hhhhhMMMhhhMMMMhhffddfffp~ffddddddddddhhhppppVphphhMMMhMMMMMhh^", // 13
		"^hhMMMMMMhhhMMMMhpfddfffpp~ffdfdfddddddfpppppppppphhhMMMMMMMMMh^", // 14
		"^hhMMMMMhMhhMMMMMhfffdffff~~fffffffdddffppppppppppphMMMMMMMMMMh^", // 15
		"^MMMMMMMMMMhMMMMMhpffffffpf~fffffdfdddfffpppppppppphMMMMMMMMMMh^", // 16
		"^MMMMMMMMMMMMMMMMhffffffff~~ffffffffffffffppppfppphhMMMMMMMMMhh^", // 17
		"^MMMMMMMMMMMMMhMMhffffdfff~pfffffffffpfffffpppfffhhhMMMMMMMMMMh^", // 18
		"^MMMMMMMMMMMMMMMMMhffddffp~pffffVfffppfddfffhhffhhhMMMMMMMMMMhh^", // 19
		"^MMMMMMMMMMMMMMMMhffddfpp~~ppffffffpppfffffphhhhfhhMMMMMMMMMMMh^", // 20
		"^MMMMMMMMMMMMMMMhhddddffp~pppffffhhppppfffpphhhhhhhMMMMMMMMMMMM^", // 21
		"^MMMMMMMMMMMMMMMhhdddffpf~~pppppphhppppfffffhhhhhhhhhMMMMMMMMMM^", // 22
		"^MMMMMMMMMM~~~~hhdddffffff~ppppppphppppffffhhhhhhhhhhhhMMMMMhMM^", // 23
		"^hMMMMMMMMMhMh~~~dddffpf~~~fpppppphppppppffhhhhhhhpffhhhMMhhMMM^", // 24
		"^hhMMMMMMMMMMhdf~~~dfpp~~fffpfpppphppppppffppphhhhpffffhhMhhMMM^", // 25
		"^hhMMMMMhMhMhhffff~~~pp~ffffffppppppppppppppphpphhpffffhhhhMMMM^", // 26
		"^hhhMMMMhhhMMhffffff~~~~pppffpppppppppppppfphhhphhfpfffffhhhMMM^", // 27
		"^hhhMMMhhhhhhhfffffffpp~~pfffpppppppppppppppphppppfffffd~~~MMMM^", // 28
		"^hhhhMMhhhhhhfffdffffppp~pfffpppppppppppppppppppppffdfdd~fhMMMM^", // 29
		"^hpphMMhhhhhfffffffdfp~~~ffffppppppppppppppppppppppdffd~~hhMMMM^", // 30
		"^hpphhhhhhhhffffppffff~ppffffpppppppppppfffpppppppfd~~~~ddhMMMM^", // 31
		"^hhffhhhhfffffpsssVppf~ppffffpppVpppppfffffsspppppfd~dddddhMMMM^", // 32
		"^hhfhhhfddfffpsssspppp~pppffppppppppppfffpsssspppp~~~dfddhhMMhh^", // 33
		"^hfdhhhddfffssssssppff~~pppppppppppppppfsssssf~~~~~ffdfddhhhhhh^", // 34
		"^hhhhhhhdfffssssssspppp~pppppppppppppppssfsf~~~sspffffddfdhhhhh^", // 35
		"^hffhhhhdfffssssssssssp~pppppppppppppppsp~~~~dfppppfffdddddddhh^", // 36
		"^hfhhhhhfffffsssssssss~~pppppfpppppp~~~~~~ffddffpppfddddfddddfh^", // 37
		"^hhhhhhhffffffssssssss~ssppppppppp~~~pppffffddffpppfdddddddddfh^", // 38
		"^hhhhhhppffffssssssss~~~~s~~~~ff~~~ppppfffffddffppfddddddddddfp^", // 39
		"^Mhpphhphfffssssssssp~ss~~~pp~~~~fppffpffffffffffffddfdddddddfh^", // 40
		"^hhpphpphfffsssssss~~~sssspppffffffppffppfffffffffdffffdddddfph^", // 41
		"^Mhpppphpfhsssssss~~pfffssppfffffffphhpVpffffffffddddffffffdffh^", // 42
		"^Mhppppppfffsssss~~ppffffffpfffdfffffhhffffffffhffffffffdddfdfh^", // 43
		"^hhpppppffffsssss~ssfffffpffffddfffffddffpffffhhhhhhhfhfdddddfh^", // 44
		"^hhpppppfssssssss~~sffffffffddddfdfddddfffppphhhhhhhhhhhfffddfh^", // 45
		"^hhpppppssssdsssss~sspfffffddfffdddddddfffpphhMMhhhhMhhhhpffffh^", // 46
		"^Mhppppsssssssssss~~sspfffdddddfddddddffffpphhMMhhhMMhMhhhhppph^", // 47
		"^Mhpppsssssssssssss~ssffffddddddddddddffffppphhhhhMMMhhhhhhppph^", // 48
		"^hhssssssssssssssss~ssfffdddddddddddddfffffppphhhhMMMMMhhhhhhhh^", // 49
		"^hhssssssssssssssss~~pfffdddddddddddddffddffppphhhhMMMMhhhhhhhh^", // 50
		"^hssssssssssssssssss~sffddddddddddfffffffddfpppphhhMMMMMMMMMMhh^", // 51
		"^hssssssssssssssssss~sssddddddddddfffffffddfpppphMMMMMMMMMMMMMh^", // 52
		"^hssssssssssssssssss~~~ssddddddddffffffffdfffppphhMMMMMMMMMMMMM^", // 53
		"^hhsssssssssssssssssss~~sddddddddfdfffffffffffpphhMMMMMMMMMMMMM^", // 54
		"^hhMhhhhhhsssssssssssss~sdsddddddddddfffffffffpphhhMMMMMMMMMMMM^", // 55
		"^hhMMMMhMhhshssssssssss~~fssdddddddfffffffffffhhhhhMMMMMMMMMMMM^", // 56
		"^hhMMMMMMhhhhsssssssssss~~ssdfffffddddffffffffphhhMMMMMMMMMMMMh^", // 57
		"^hhMMMMMMMhhhhhhhpppsssss~fhhdffffffffffffddffphhhMMMMMMMMMMMMh^", // 58
		"^hhMMMMMMMMMhhhhpppppppps~hhhdfffffhhhffdddhhhhhhhMMMMMMMMMMhhh^", // 59
		"^hMMMMMMMMMMhhhpppppppppfffhhhffffhhhhhhhhMMMMMMhhhhMMMMMMMhhhM^", // 60
		"^hhMMhhhhMhhhhhhhphhhhhhhhhhhhhpphhhhhhhhMMMMMMMhhhhMMMhhMhhhhM^", // 61
		"^hMhhhhhhhhhhMMhhhMMMMMMhhhhhhhhhhhhhhhMhMMMMMMMMMhhhhhhhhhhMMh^", // 62
		"^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^", // 63
	}; static_assert(sizeof(rows) / sizeof(rows[0]) == mps);
	for(unsigned short y = 0; y < mps; ++y) {
		for(unsigned short x = 0; x < mps; ++x)
			world_tiles[y * mps + x] = decode(rows[y][x]);
	}
}

static void world_set(short unsigned index, landscapen v, int radius) {
	auto y2 = index + mps * radius - radius;
	for(auto y1 = index - mps * radius - radius; y1 <= y2; y1 += mps) {
		auto i2 = y1 + radius * 2 + 1;
		for(auto i = y1; i < i2; i++)
			world_set(i, v);
	}
}

static void create_world() {
	create_world_map();
	// Start location area
	for(auto& e : location_data) {
		// world_set(e.index, e.around, 1);
		world_set(e.index, e.ground);
	}
	// Starting position
	game.start_area = location_data[0].index;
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