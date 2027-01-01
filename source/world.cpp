#include "area.h"
#include "creature.h"
#include "game.h"
#include "rand.h"
#include "slice.h"
#include "world.h"

crisisi crisis;
locationi* location;

locationi location_data[] = {
	// Human kindom
	{GreenAcresVillage, PeasantMale, m2i(32, 32), 4, Village, Plains, Ruins},
	{LightWoodVillage, PeasantMale, m2i(32, 19), 0, Village, Forest},
	{DeppWoodVillage, PeasantMale, m2i(39, 42), 0, Village, DeepForest},
	{RiverSwampVillage, PeasantMale, m2i(18, 32), 0, Village, Swamp},
	{RedHillsVillage, PeasantMale, m2i(46, 13), 0, Village, Hills},
	// Other factions
	{DwarvenKindom, DwarfSmith, m2i(13, 17), 40, Mountains, Mountains, Ruins},
	{OrkBloodPeaks, OrkWild, m2i(60, 18), 40, Mountains, Mountains, Caves},
	{DarkElfAbbys, OrkWild, m2i(3, 26), 60, Mountains, Mountains, Caves},
	{GoblinEndlessDungeon, Goblin, m2i(49, 60), 100, Mountains, Hills, Caves},
	{UndeadDarkCitadel, Skeleton, m2i(3, 52), 30, Swamp, Swamp, Caves},
	{DragonLair, Kobold, m2i(39, 3), 25, Mountains, Mountains, Mines},
	// Random dungeons
	{OldTower, Goblin, m2i(27, 35), 4, Plains, Plains},
	{ActientTemple, Goblin, m2i(32, 51), 8, DeepForest, DeepForest},
	{FloodedBurrows, Goblin, m2i(15, 36), 5, Swamp, Swamp},
	{ForgottenMine, Goblin, m2i(45, 27), 20, Hills, Hills},
	{ForestGrove, Goblin, m2i(23, 16), 10, Forest, Forest},
	// Secret dungeons
	{BanditLair, Goblin, m2i(20, 22), 3, DeepForest, DeepForest},
	{AssassinsGuild, Goblin, m2i(54, 39), 5, DeepForest, DeepForest},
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
	static locationn source[] = {
		GreenAcresVillage, DwarvenKindom, DarkElfAbbys, OrkBloodPeaks,
		GoblinEndlessDungeon, UndeadDarkCitadel, DragonLair,
	};
	memset(&crisis, 0, sizeof(crisis));
	crisis.owner = maprnd(source);
}

void politic_create() {
	create_world();
	create_crisis();
}