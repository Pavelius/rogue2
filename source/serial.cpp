#include "area.h"
#include "archive.h"
#include "bsdata.h"
#include "creature.h"
#include "effect.h"
#include "enchant.h"
#include "game.h"
#include "itemlay.h"
#include "pushvalue.h"
#include "quest.h"
#include "rand.h"
#include "stringbuilder.h"
#include "world.h"

static unsigned long checksum() {
	unsigned long i = 1, m = 0;
	m += (i++) * sizeof(creature);
	m += (i++) * sizeof(itemlay);
	m += (i++) * sizeof(areai);
	m += (i++) * sizeof(sitei);
	m += (i++) * sizeof(enchanti);
	m += (i++) * sizeof(job);
	m += (i++) * sizeof(historyi);
	return m;
}

void game_file(char* result, const char* folder, const char* name, const char* ext, int index) {
	iofile::home(result);
	stringbuilder sb(result, result + 511); sb.setend();
#ifdef _MSC_VER
	sb.add("\\Rogue like");
#else
	sb.add("/.local/share/rogue2");
#endif
	iofile::makedir(result);
	if(folder) {
		sb.addv(FILE_SEP, 0);
		sb.addv(folder, 0);
		iofile::makedir(result);
	}
	if(name) {
		sb.addv(FILE_SEP, 0);
		sb.add(name, index);
		if(ext) {
			sb.addv(".", 0);
			sb.addv(ext, 0);
		}
	}
}

static const char* game_serial(const char* id, bool write_mode) {
	char temp[260]; game_file(temp, "games", id, "save", 0);
	iofile file(temp, write_mode ? StreamWrite : StreamRead);
	if(!file)
		return "Invalid file path";
	archive a(file, write_mode);
	if(!a.signature("SAV"))
		return "Invalid file signature";
	if(!a.checksum(checksum()))
		return "Invalid file content checksum";
	a.set(game);
	a.set(world_tiles, sizeof(world_tiles));
	a.setv(bsdata<creature>::elements, bsdata<creature>::count);
	a.setv(bsdata<itemlay>::elements, bsdata<itemlay>::count);
	a.setv(bsdata<areai>::elements, bsdata<areai>::count);
	a.setv(bsdata<sitei>::elements, bsdata<sitei>::count);
	a.setv(bsdata<enchanti>::elements, bsdata<enchanti>::count);
	a.setv(bsdata<job>::elements, bsdata<job>::count);
	a.setv(bsdata<historyi>::elements, bsdata<historyi>::count);
	a.set(player);
	a.set(human);
	a.set(current_area);
	area = bsdata<areai>::elements + current_area;
	location = find_location(game.world_index);
	need_update_items = true;
	need_update_creatures = true;
	return 0;
}

void game_autosave() {
	game_serial("autosave", true);
}

void game_autoload() {
	game_serial("autosave", false);
}