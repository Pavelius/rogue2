#include "answers.h"
#include "area.h"
#include "bsdata.h"
#include "creature.h"
#include "creaturea.h"
#include "draw.h"
#include "game.h"
#include "print.h"
#include "rand.h"
#include "world.h"

static bool show_grid = true;

static void toggle(bool& value, unsigned key) {
	if(hkey == key)
		value = !value;
}

static void show_images(sprite* ps, point size, int pos_y = -1000) {
	if(!ps)
		return;
	pushrect push;
	pushfore push_fore(colors::gray);
	int origin = 0, current = 0, maximum = ps->count;
	auto per_line = (canvas->width - 8) / size.x;
	auto per_page = (canvas->height - 8) / size.y;
	while(ismodal()) {
		if(current >= maximum)
			current = maximum - 1;
		if(current < 0)
			current = 0;
		if(current >= origin + per_page * per_line)
			origin = (current / per_line - (per_page - 1)) * per_line;
		if(current < origin)
			origin = (current / per_line) * per_line;
		fillform();
		for(auto y = 0; y < per_page; y++) {
			for(auto x = 0; x < per_line; x++) {
				auto index = origin + y * per_line + x;
				if(index >= maximum)
					break;
				caret.x = 4 + x * size.x + 1;
				caret.y = 4 + y * size.y + 1;
				width = size.x - 2;
				height = size.y - 2;
				if(show_grid)
					rectb();
				auto px = caret.x + width / 2;
				auto py = caret.y + height / 2;
				if(pos_y != -1000)
					py = caret.y + pos_y;
				image(px, py, ps, index, 0);
				if(index == current) {
					pushfore push(colors::white);
					setoffset(1, 1);
					rectb();
				}
			}
		}
		caret = {4, canvas->height - texth() - 4};
		text(str("%1i of %2i", current, maximum));
		domodal();
		toggle(show_grid, 'G');
		switch(hkey) {
		case KeyEscape: breakmodal(0); break;
		case KeyRight: current++; break;
		case KeyLeft: current--; break;
		case KeyUp: current -= per_line; break;
		case KeyDown: current += per_line; break;
		default: break;
		}
	}
}

static void choose_images() {
	an.add(ResFeatures, "Features");
	an.add(ResItems, "Items");
	an.add(ResMonsters, "Monsters");
	an.add(ResDecals, "Decals");
	auto n = (resid)choose_menu(getnm(Cancel), 0, 140, 100);
	switch(n) {
	case 0: break;
	case ResMonsters: show_images(gres(n), {64, 96}, 80); break;
	default: show_images(gres(n), {64, 48}); break;
	}
}

static int get_total_alive() {
	auto result = 0;
	for(auto& e : bsdata<creature>()) {
		if(e)
			result++;
	}
	return result;
}

static void debug_information() {
	println("Creatures %1i of %2i", get_total_alive(), bsdata<creature>::count);
}

static void debug_possession() {
	update_creatures();
	for(auto p : creatures) {
		if(p == human)
			continue;
		if(area_range(human->index, p->index)>=6)
			continue;
		an.add((long)p, p->name());
	}
	auto p = (creature*)choose_menu(getnm(Cancel), 0, 140, 200);
	if(!p)
		return;
	human = p;
}

/*
static void paint_world_map() {
	const int wmp_ex = 64;
	const int wmp_ey = 49;
	fillform();
	pushrect push; 
	for(auto y = 0; y < 7; y++) {
		for(auto x = 0; x < 10; x++) {
			caret.x = 32 + x * wmp_ex;
			caret.y = 24 + y * wmp_ey;
			auto frame = (((x + y) % 5) == 0) ? 1 : 0;
			image(caret.x, caret.y, gres(ResWmpPlains), frame, 0);
		}
	}
}

static void debug_world() {
	world_set(wm2i(0, 0), Peaks, wms, 1);
	world_set(wm2i(0, 0), Peaks, 1, wms);
	scene(paint_world_map);
}*/

static void place_shape() {
	area_set(player->index, ShapeCircle, player->sight, Cave, WallCave, Cave);
}

void debug_keys() {
	switch(hkey) {
	case Ctrl + 'I': execute(choose_images); break;
	case Ctrl + 'D': execute(debug_information); break;
	case Ctrl + 'P': execute(debug_possession); break;
	// case Ctrl + 'W': execute(debug_world); break;
	case Ctrl + 'E': execute(explore_all_area); break;
	case Ctrl + 'W': execute(place_shape); break;
	default: break;
	}
}