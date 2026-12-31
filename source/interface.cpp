///////////////////////////////////////////////////////////////////////////
//
//  Copyright 2026 by Pavel Chistyakov
//
//  Licensed under the Apache License, Version 2.0 (the "License");
//  you may not use this file except in compliance with the License.
//  You may obtain a copy of the License at
//
//  http ://www.apache.org/licenses/LICENSE-2.0
//
//  Unless required by applicable law or agreed to in writing, software
//  distributed under the License is distributed on an "AS IS" BASIS,
//  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//  limitations under the License.

#include "answers.h"
#include "area.h"
#include "bsdata.h"
#include "collection.h"
#include "creature.h"
#include "creaturea.h"
#include "direction.h"
#include "draw.h"
#include "draw_column.h"
#include "draw_effect.h"
#include "draw_move.h"
#include "draw_object.h"
#include "draw_floatinfo.h"
#include "game.h"
#include "indexa.h"
#include "itemlay.h"
#include "keyname.h"
#include "print.h"
#include "pushvalue.h"
#include "rand.h"
#include "screenshoot.h"
#include "stream.h"
#include "timer.h"

const int tsx = 64;
const int tsy = 48;

const int panel_width = 130;
const int window_width = 608;
const int window_height = tsy * 7;
const int stat_value_width = 58;

const int tick_time = 400;

typedef unsigned (*fnactionkey)(const void* drawable, int index);

struct tilei {
	unsigned char	priority;
	aframe			frame, decals;
	color			minimap;
};
static tilei tile_frames[] = {
	{0, {9, 3}}, // NoTile
	{0, {0, 1}, {}, color(130, 104, 86)}, // WoodenFloor
	{0, {9, 3}, {}, color(89, 97, 101)}, // Cave
	{0, {12, 8}, {14, 3}, color(89, 97, 101)}, // DungeonFloor
	{0, {1, 4}, {0, 8}, color(60, 176, 67)}, // Grass
	{0, {5, 4}, {8, 6}, color(66, 63, 48)}, // GrassCorupted
	{0, {44, 1}, {}, color(96, 71, 52)}, // Rock
	{0, {35, 4}, {}, }, // Sand
	{0, {31, 4}, {}, }, // Snow
	{0, {28, 3}, {}, }, // Lava
	{0, {40, 4}, {}, }, // Water
	{0, {45, 8}, {}, color(22, 68, 59)}, // DarkWater
	{0, {53, 8}, {}, color(29, 80, 120)}, // DeepWater
	{0, {0, 2}, {}, color(1, 1, 1)}, // WallCave
	{0, {13, 1}, {}, color(1, 1, 1)}, // WallBuilding tile(WoodenFloor)
	{0, {25, 3}, {}, color(1, 1, 1)}, // WallDungeon tile(DungeonFloor)
	{0, {39, 5}, {}, color(1, 1, 1)}, // WallFire tile(Lava)
	{0, {55, 3}, {}, color(1, 1, 1)}, // WallIce tile(Snow)
};
static_assert(lenghtof(tile_frames) == (WallIce + 1), "Invalid tile frames data count");
static tilei flag_frames[] = {
	{0}, // Explored
	{0}, // Visible
	{0}, // Hidden
	{0}, // Darkened
	{0, {4, 3}}, // Blooding
	{0, {3, 1}}, // Iced
	{0, {0, 3}}, // Webbed
};
static_assert(lenghtof(flag_frames) == (Webbed + 1), "Invalid flag frames data count");
static tilei feature_frames[] = {
	{}, // NoFeature
	{10, {7, 4}, {11, 3}, color(35, 79, 31)}, // Tree minimap(35 79 31 192)
	{10, {100, 6}, {}, color(35, 79, 31)}, // TreePalm minimap(35 79 31 192)
	{10, {45, 4}, {49, 3}, color(35, 79, 31)}, // DeadTree
	{10, {97, 3}, {}}, // ThornBush movedifficult(200)
	{5, {14, 1}, {}}, // FootMud movedifficult(300)
	{5, {15, 1}, {}, color(144, 182, 52)}, // FootHill movedifficult(200)
	{10, {16, 2}, {}}, // Grave
	{10, {43, 2}, {}}, // Statue
	{5, {18, 1}, {}}, // HiveHole
	{10, {19, 1}, {}}, // Hive
	{0, {20, 1}, {}}, // Hole
	{10, {21, 3}, {}, color(77, 111, 62)}, // Plant power(2)
	{0, {24, 1}, {}, color(77, 111, 62)}, // Herbs (none)
	{0, {25, 1}, {}, color(77, 111, 62)}, // Herbs (few)
	{0, {26, 1}, {}, color(77, 111, 62)}, // Herbs (many)
	{6, {56, 1}, {}, color(176, 167, 0)}, // AltarGood
	{6, {57, 1}, {}}, // AltarNeutral
	{6, {58, 1}, {}}, // AltarEvil
	{0, {76, 1}, {}}, // Pit
	{0, {28, 1}, {}, color(190, 15, 23)}, // AcidTrap
	{0, {32, 1}, {}, color(190, 15, 23)}, // FireTrap
	{0, {37, 1}, {}, color(190, 15, 23)}, // GasTrap
	{0, {34, 1}, {}, color(190, 15, 23)}, // SnakeTrap
	{0, {77, 15}, {}, color(189, 106, 45)}, // Pool
	{7, {39, 1}, {}, color(102, 70, 18)}, // Door
	{7, {41, 1}, {}, color(102, 70, 18)}, // OpenedDoor
	{7, {}}, // HiddenDoor
	{7, {39, 1}, {}, color(102, 70, 18)}, // LockedDoor activate_item(TinyKey) random_count(6)
	{7, {39, 1}, {}, color(102, 70, 18)}, // StuckDoor
	{4, {52, 1}}, // StairsUp
	{4, {53, 1}}, // StairsDown
	{0, {77, 1}}, // GreenPool
	{0, {78, 1}}, // RedPool
	{10, {55, 1}}, // GatePortal
	{10, {55, 1}}, // OpenedGatePortal
	{10, {71, 1}}, // Furnance
	{10, {62, 1}}, // Apparatus
	{6, {106, 1}}, // Chest
	{6, {106, 1}}, // LockedChest random_count(6)
	{0, {107, 1}}, // ChestOpen
	{0, {108, 1}}, // AlchemyTable
};
static_assert(lenghtof(feature_frames) == (LastFeature + 1), "Invalid feature frames data count");
static point next_tile[] = {
	{0, -tsy}, {tsx, 0}, {0, tsy}, {-tsx, 0},
	{tsx, -tsy}, {tsx, tsy}, {-tsx, tsy}, {-tsx, -tsy},
	{0, 0}
};
static char console_text[2048];
static point answer_end;
static unsigned long last_message_tick;

bool show_floor_rect;
drawcolumn* last_columns;

extern collection actions;

stringbuilder console(console_text);

void set_dark_theme();
void show_manual();

static void strokedown() {
	pushrect push;
	auto push_fore = fore;
	fore = push_fore.mix(colors::text, 216);
	line(caret.x, caret.y + height - 1);
	line(caret.x + width - 1, caret.y);
	fore = push_fore.mix(colors::window, 128);
	line(caret.x, caret.y - height + 1);
	line(caret.x - width + 1, caret.y);
	fore = push_fore;
}

static void strokeup() {
	pushrect push;
	auto push_fore = fore;
	fore = push_fore.mix(colors::window, 128);
	line(caret.x, caret.y + height - 1);
	line(caret.x + width - 1, caret.y);
	fore = push_fore.mix(colors::text, 216);
	line(caret.x, caret.y - height + 1);
	line(caret.x - width + 1, caret.y);
	fore = push_fore;
}

static abox camera_box() {
	auto w = (unsigned char)(getwidth() / tsx + 2);
	auto h = (unsigned char)(getheight() / tsy + 3); // Hight object must be visible
	auto x = (camera.x - tsx / 2) / tsx;
	auto y = (camera.y - tsy / 2) / tsy;
	if(x < 0)
		x = 0;
	if(y < 0)
		y = 0;
	abox r = {(unsigned char)x, (unsigned char)y, w, h};
	r.correct();
	return r;
}

point i2s(short unsigned i) {
	return point((i % mps) * tsx + tsx / 2, (i / mps) * tsy + tsy / 2);
}

static point down(point v) {
	return v + point(0, tsy);
}

static point right(point v) {
	return v + point(tsx, 0);
}

static point left(point v) {
	return v + point(-tsx, 0);
}

static point up(point v) {
	return v + point(0, -tsy);
}

static tilen get_base_tile(tilen v) {
	switch(v) {
	case WallDungeon: return Dungeon;
	case WallCave: return Cave;
	case WallFire: return Lava;
	case WallIce: return Snow;
	default: return v;
	}
}

static unsigned char get_frame(short unsigned m, areafn af) {
	unsigned char r = 0;
	unsigned char f = 1;
	if(!up_side(m) && area_is(m - mps, af))
		r |= f;
	f = f << 1;
	if(!down_side(m) && area_is(m + mps, af))
		r |= f;
	f = f << 1;
	if(!left_side(m) && area_is(m - 1, af))
		r |= f;
	f = f << 1;
	if(!right_side(m) && area_is(m + 1, af))
		r |= f;
	return r;
}

static unsigned char get_frame(short unsigned m, tilen tile) {
	auto r = 0;
	auto f = 1;
	if(!up_side(m) && get_base_tile(area->tiles[m - mps]) == tile)
		r |= f;
	f = f << 1;
	if(!down_side(m) && get_base_tile(area->tiles[m + mps]) == tile)
		r |= f;
	f = f << 1;
	if(!left_side(m) && get_base_tile(area->tiles[m - 1]) == tile)
		r |= f;
	f = f << 1;
	if(!right_side(m) && get_base_tile(area->tiles[m + 1]) == tile)
		r |= f;
	return r;
}

static unsigned char get_frame(short unsigned m, landscapen tile) {
	auto r = 0;
	auto f = 1;
	if(!up_side(m) && world_tiles[m - mps] != tile)
		r |= f;
	f <<= 1;
	if(!down_side(m) && world_tiles[m + mps] != tile)
		r |= f;
	f <<= 1;
	if(!left_side(m) && world_tiles[m - 1] != tile)
		r |= f;
	f <<= 1;
	if(!right_side(m) && world_tiles[m + 1] != tile)
		r |= f;
	return r;
}

static void paint_shadow() {
	image(gres(ResShadows), ((drawobject*)last_object)->frame, 0);
}

static void paint_feature() {
	image(gres(ResFeatures), ((drawobject*)last_object)->frame, 0);
}

static void paint_wall() {
	image(gres(ResWalls), ((drawobject*)last_object)->frame, 0);
}

static int get_avatar(monstern race, int armor) {
	return race * 3 + armor;
}

static int get_arms(itemn v) {
	switch(v) {
	case GreatAxe: return 0;
	case GreatMace: return 1;
	case WarHammer: return 3;
	case Spear: return 4;
	case Staff: return 6;
	case GreatSword: return 7;
	case Axe: return 36;
	case PickAxe: return 46;
	case ShortSword: return 56;
	case LongSword: return 59;
	case Mace: return 45;
	case Dagger: return 39;
	case Scimitar: return 48;
	case ShieldSmall: return 51;
	case ShieldMedium: return 52;
	case ShieldLarge: return 53;
	case ShieldTower: return 54;
	default: return 61;
	}
}

static int get_acc_back(itemn v) {
	switch(v) {
	case LongBow: return 5;
	case ShortBow: return 7;
	case Crossbow: return 4;
	default: return -1;
	}
}

static int get_armor(itemn v) {
	switch(v) {
	case ChainMail: case ScaleMail: case PlateMail:
		return 2;
	case LeatherArmor: case StuddedArmor: case HideArmor:
		return 1;
	default:
		return 0;
	}
}

static void paint_wear(sprite* ps, int frame, unsigned feats) {
	if(frame != -1)
		image(ps, frame, feats);
}

static void paint_creature() {
	auto p = (creature*)last_object;
	if(!p->isvisible())
		return;
	auto feats = p->ismirror() ? ImageMirrorH : 0;
	if(p->ischaracter()) {
		auto pb = gres(ResPCBody);
		auto pa = gres(ResPCArms);
		auto pc = gres(ResPCAccessories);
		// Render inventory layers
		if(p->wears[RangedWeapon])
			paint_wear(pc, get_acc_back(p->wears[RangedWeapon].type), feats);
		if(p->wears[Backward])
			paint_wear(pc, get_acc_back(p->wears[Backward].type), feats);
		// Primary arm
		if(p->wears[MeleeWeapon].is(TwoHanded))
			image(pa, 9, feats);
		else
			image(pa, get_arms(p->wears[MeleeWeapon].type), feats);
		// Torso and armor
		image(pb, get_avatar(p->type, get_armor(p->wears[Torso].type)), feats);
		// Secondanary arm
		if(p->wears[MeleeWeapon].is(TwoHanded))
			image(pa, get_arms(p->wears[MeleeWeapon].type), feats);
		else
			image(pa, get_arms(p->wears[MeleeDefence].type) - 36 + 10, feats);
	} else
		image(gres(ResMonsters), p->type - FirstMonster, feats);
}

static void paint_items() {
	update_items();
	auto pi = gres(ResItems);
	auto mb = camera_box();
	for(auto p : items) {
		if(!mb.have(i2m(p->index)))
			continue;
		if(!area_is(p->index, Explored))
			continue;
		auto f = area->features[p->index];
		if(f == ChestLocked || f==Chest)
			continue;
		point pt = i2s(p->index) - camera;
		image(pt.x, pt.y, pi, p->type, 0);
	}
}

static void link_camera() {
	if(player)
		camera_set(player->position);
}

static void paint_overlapped(short unsigned m, tilen tile, tilen t0, int border) {
	if(tile == t0)
		return;
	auto f = get_frame(m, t0);
	if(!f)
		return;
	image(gres(ResBorders), border * 15 + (f - 1), 0);
}

static bool iswall(short unsigned i, directionn d) {
	auto i1 = to(i, d, i);
	if(!area_is(i1, Explored))
		return true;
	return area_iswall(i1);
}

static void fillwalls() {
	pushrect push;
	pushfore push_fore;
	caret.x -= tsx / 2; caret.y -= tsy / 2;
	width = tsx; height = tsy;
	fore = color(39, 45, 47);
	rectf();
}

static void filllos() {
	pushrect push;
	pushfore push_fore;
	pushvalue<alpha> push_alpha(64);
	caret.x -= tsx / 2; caret.y -= tsy / 2;
	width = tsx; height = tsy;
	fore = color(0, 0, 0);
	rectf();
}

static void fillfow() {
	pushrect push;
	pushfore push_fore;
	caret.x -= tsx / 2; caret.y -= tsy / 2;
	width = tsx; height = tsy;
	fore = color(11, 12, 11);
	rectf();
}

static void floorrect() {
	pushrect push;
	caret.x -= tsx / 2 - 1;
	caret.y -= tsx / 2 - 1;
	width = tsx - 2;
	height = tsy - 2;
	rectb();
}

static void paint_wall(sprite* pw, point pt, unsigned short i, int bf, int bs) {
	auto pi = gres(ResWalls);
	auto bw = 0;
	auto wn = iswall(i, North);
	auto ws = iswall(i, South);
	auto we = iswall(i, East);
	auto ww = iswall(i, West);
	auto ss = false;
	auto sn = false;
	if(ws) {
		fillwalls();
		if(!ww) {
			if(iswall(i, SouthWest))
				image(pi, bs + 5, 0);
			else
				image(pi, bs + 1, 0);
		} else if(!iswall(i, SouthWest))
			image(pi, bs + 3, 0);
		if(!we) {
			if(iswall(i, SouthEast))
				image(pi, bs + 6, 0);
			else
				image(pi, bs + 2, 0);
		} else if(!iswall(i, SouthEast))
			image(pi, bs + 4, 0);
	} else {
		image(pi, bf, 0);
		if(!ww)
			image(pi, bs + 10, 0);
		if(!we)
			image(pi, bs + 9, 0);
		add_object(RenderShadow, down(pt), bw + 0, 6);
		sn = true;
	}
	auto pu = up(pt);
	if(!wn) {
		add_object(RenderWall, pu, bs + 0, 12);
		if(!we)
			add_object(RenderWall, pu, bs + 7, 13);
		if(!ww)
			add_object(RenderWall, pu, bs + 8, 13);
		add_object(RenderShadow, pu, bw + 1, 6);
		ss = true;
	}
	if(!ww) {
		add_object(RenderShadow, left(pt), bw + 2, 6);
		if(ss)
			add_object(RenderShadow, left(pu), bw + 6, 6);
		if(sn)
			add_object(RenderShadow, left(down(pt)), bw + 4, 6);
	}
	if(!we) {
		add_object(RenderShadow, right(pt), bw + 3, 6);
		if(ss)
			add_object(RenderShadow, right(pu), bw + 7, 6);
		if(sn)
			add_object(RenderShadow, right(down(pt)), bw + 5, 6);
	}
}

static bool is_between_walls(featuren v) {
	return v >= Door && v <= StuckDoor;
}

static void paint_floor() {
	pushrect push;
	auto pi = gres(ResFloor);
	auto pf = gres(ResFeatures);
	auto pd = gres(ResDecals);
	auto mb = camera_box();
	auto y2 = mb.y + mb.h;
	for(auto y = mb.y; y < y2; y++) {
		auto i2 = m2i(mb.x + mb.w, y);
		for(auto i = m2i(mb.x, y); i < i2; i++) {
			if(!area_is(i, Explored))
				continue;
			auto t = area->tiles[i];
			if(is_wall(t))
				continue;
			auto pt = i2s(i);
			caret = pt - camera;
			auto r = area->params[i];
			auto& ei = tile_frames[t];
			if(ei.frame) {
				image(pi, ei.frame.get(r), 0);
				paint_overlapped(i, t, Cave, 1);
				paint_overlapped(i, t, Dungeon, 3);
				paint_overlapped(i, t, Grass, 0);
				paint_overlapped(i, t, GrassCorupted, 2);
				if(ei.decals)
					image(pd, ei.decals.get(r >> 3), 0);
			}
			for(auto f = Blood; f <= Webbed; f = (areafn)(f + 1)) {
				if(!area_is(i, f))
					continue;
				if(flag_frames[f].frame)
					image(pf, flag_frames[f].frame.get(r), 0);
			}
			if(show_floor_rect)
				floorrect();
		}
	}
}

static void paint_features() {
	pushrect push;
	auto pw = gres(ResWalls);
	auto pf = gres(ResFeatures);
	auto mb = camera_box();
	auto y2 = mb.y + mb.h;
	auto wall = wall_tile();
	for(auto y = mb.y; y < y2; y++) {
		auto i2 = m2i(mb.x + mb.w, y);
		for(auto i = m2i(mb.x, y); i < i2; i++) {
			if(!area_is(i, Explored))
				continue;
			auto pt = i2s(i);
			caret = pt - camera;
			auto r = area->params[i];
			auto t = area->tiles[i];
			auto f = area->features[i];
			if(f==DoorHidden)
				paint_wall(pw, pt, i, tile_frames[wall].frame.get(r), tile_frames[wall].frame.next());
			else if(is_wall(t))
				paint_wall(pw, pt, i, tile_frames[t].frame.get(r), tile_frames[t].frame.next());
			else {
				if(f && !area_is(i, Hidden)) {
					auto& ei = feature_frames[f];
					if(ei.priority == 0)
						image(pf, ei.frame.get(r), 0); // Pirority 0 draw before items, right on floor
					else if(is_between_walls(f)) {
						if(iswall(i, East) && iswall(i, West))
							add_object(RenderFeature, pt, ei.frame.start, ei.priority);
						else if(iswall(i, North) && iswall(i, South))
							add_object(RenderFeature, pt, ei.frame.start + 1, ei.priority);
					} else {
						add_object(RenderFeature, pt, ei.frame.get(r), ei.priority);
						if(ei.decals)
							add_object(RenderFeature, pt, ei.decals.get(r >> 3), ei.priority + 10);
					}
				}
			}
		}
	}
}

static bool area_isb(short unsigned i, areafn v) {
	return (i == Blocked) || area_is(i, v);
}

static void paint_fow() {
	pushrect push;
	auto pi = gres(ResFow);
	auto mb = camera_box();
	auto y2 = mb.y + mb.h;
	height = tsy; width = tsx;
	for(auto y = mb.y; y < y2; y++) {
		auto i2 = m2i(mb.x + mb.w, y);
		for(auto i = m2i(mb.x, y); i < i2; i++) {
			auto pt = i2s(i);
			caret = pt - camera;
			if(!area_is(i, Explored))
				fillfow();
			else {
				auto f = get_frame(i, Explored) ^ 0x0F;
				if((f & 1) != 0)
					image(pi, 0, ImageMirrorV);
				if((f & 2) != 0)
					image(pi, 0, 0);
				if((f & 4) != 0)
					image(pi, 1, 0);
				if((f & 8) != 0)
					image(pi, 1, ImageMirrorH);
				if((f & (2 | 8)) == 0 && !area_isb(to(i, SouthEast), Explored))
					image(pi, 2, ImageMirrorH);
				if((f & (1 | 4)) == 0 && !area_isb(to(i, NorthWest), Explored))
					image(pi, 2, ImageMirrorV);
				if((f & (1 | 8)) == 0 && !area_isb(to(i, NorthEast), Explored))
					image(pi, 2, ImageMirrorV | ImageMirrorH);
				if((f & (2 | 4)) == 0 && !area_isb(to(i, SouthWest), Explored))
					image(pi, 2, 0);
			}
		}
	}
}

static void paint_los() {
	pushrect push;
	auto pi = gres(ResLos);
	auto mb = camera_box();
	auto y2 = mb.y + mb.h;
	height = tsy; width = tsx;
	for(auto y = mb.y; y < y2; y++) {
		auto i2 = m2i(mb.x + mb.w, y);
		for(auto i = m2i(mb.x, y); i < i2; i++) {
			if(!area_is(i, Explored))
				continue;
			auto pt = i2s(i);
			caret = pt - camera;
			if(!area_is(i, Visible))
				filllos();
			else {
				auto f = get_frame(i, Visible) ^ 0x0F;
				auto e = get_frame(i, Explored) ^ 0x0F;
				if(f != e) {
					// 1 - North, 2 - South, 4 - West, 8 - East
					switch(f) {
					case 1: image(pi, 0, ImageMirrorV); break;
					case 2: image(pi, 0, 0); break;
					case 1 + 2: image(pi, 0, ImageMirrorV); image(pi, 0, 0); break;
					case 4: image(pi, 1, 0); break;
					case 1 + 4: image(pi, 3, ImageMirrorV); break;
					case 2 + 4: image(pi, 3, 0); break;
					case 1 + 2 + 4: image(pi, 3, 0); image(pi, 0, ImageMirrorV); break;
					case 8: image(pi, 1, ImageMirrorH); break;
					case 1 + 8: image(pi, 3, ImageMirrorV | ImageMirrorH); break;
					case 2 + 8: image(pi, 3, ImageMirrorH); break;
					case 1 + 2 + 8: image(pi, 0, ImageMirrorV); image(pi, 3, ImageMirrorH); break;
					case 4 + 8: image(pi, 1, 0); image(pi, 1, ImageMirrorH); break;
					case 1 + 4 + 8: image(pi, 3, ImageMirrorV); image(pi, 1, ImageMirrorH); break;
					case 2 + 4 + 8: image(pi, 3, 0); image(pi, 1, ImageMirrorH); break;
					default: break;
					}
				}
				if((f & (2 | 8)) == 0 && !area_isb(to(i, SouthEast), Visible))
					image(pi, 2, ImageMirrorH);
				if((f & (1 | 4)) == 0 && !area_isb(to(i, NorthWest), Visible))
					image(pi, 2, ImageMirrorV);
				if((f & (1 | 8)) == 0 && !area_isb(to(i, NorthEast), Visible))
					image(pi, 2, ImageMirrorV | ImageMirrorH);
				if((f & (2 | 4)) == 0 && !area_isb(to(i, SouthWest), Visible))
					image(pi, 2, 0);
			}
		}
	}
}

static void filldark() {
	pushfore push;
	fore = fore.mix(colors::form, 64);
	rectf();
}

static void fillbar(int value) {
	pushrect push;
	if(value > 0) {
		auto push_width = width;
		width = value;
		rectf();
		width = push_width - value;
		caret.x += value;
	}
	filldark();
}

static void bar(int value, int maximum, color m) {
	if(!maximum)
		return;
	pushfore push_fore(m);
	fillbar(value * width / maximum);
	strokeborder();
}

static void fillbarnd(int value) {
	pushrect push;
	if(value > 0) {
		setoffset(1, 1);
		auto push_width = width;
		width = value;
		rectf();
		width = push_width - value;
		caret.x += value;
	}
}

static void bar_shade(int value, int maximum, color m) {
	if(!maximum || !value)
		return;
	if(value > maximum)
		value = maximum;
	auto push_fore = fore;
	fore = m;
	fore.a = 128;
	fillbarnd(value * width / maximum);
	fore = push_fore;
}

static point get_head(monstern type) {
	point result = {0, 0};
	if(type >= FirstMonster) {
		auto ps = gres(ResMonsters);
		auto& fr = ps->get(type - FirstMonster);
		result.y -= fr.oy + 4 * 2;
	} else {
		auto ps = gres(ResPCBody);
		auto index = get_avatar(type, 0);
		auto& fr = ps->get(index);
		result.y -= fr.oy + 4 * 2;
	}
	return result;
}

static void paint_status(sprite* ps, int frame, bool present) {
	if(!present)
		return;
	image(ps, frame, 0);
	caret.x += 8;
}

static void paint_statuses(const creature* player) {
	pushrect push;
	auto ps = gres(ResStatus);
	caret.x += 4;
	caret.y += 4;
	paint_status(ps, 32, player->is(Stunning));
	paint_status(ps, 2, player->is(Blooding));
	paint_status(ps, 23, player->is(Paralized));
	paint_status(ps, 24, player->is(Corrosion));
	paint_status(ps, 26, player->is(Illness));
}

static void paint_bars(const creature* player) {
	const int dy = 4;
	pushrect push;
	caret.y += get_head(player->type).y;
	caret.x -= tsx / 4;
	width = tsx / 2; height = 4;
	bar(player->hits, player->hits_maximum, colors::red);
	bar_shade(player->get(Poison), player->hits_maximum, colors::green);
	caret.y += dy - 1;
	bar(player->mana, player->mana_maximum, colors::blue);
	caret.y += dy - 1;
	paint_statuses(player);
}

static void paint_health_bar() {
	if(last_object->render == RenderCreature) {
		auto p = (creature*)last_object;
		if(!area_is(p->index, Visible))
			return;
		if((human == p) || human->isenemy(p))
			paint_bars(p);
	}
}

static void paint_button(const char* format, bool pressed) {
	pushvalue<caret> push_caret;
	height = texth() + 1;
	if(width == -1)
		width = textw(format) + 6;
	auto push_fore = fore;
	fore = colors::button;
	caret.y += 1;
	rectf();
	if(pressed)
		strokedown();
	else
		strokeup();
	caret.y -= 1;
	fore = push_fore;
	caret.x += (width - textw(format) + 1) / 2;
	if(pressed)
		caret.y += 1;
	pushstroke push_stroke(colors::button.mix(colors::form));
	text(format, -1, TextBold);
}

void button(const char* title, unsigned key, int format_width) {
	if(format_width == -1)
		format_width = textw(title) + metrics::padding * 2;
	pushvalue<width> push(format_width);
	button_check(key, false);
	paint_button(title, button_pressed);
	caret.x += format_width + metrics::padding;
}

static void button(unsigned key, int format_width) {
	if(!key)
		return;
	char temp[32]; stringbuilder sb(temp);
	key2str(sb, key);
	button(temp, key, format_width);
}

static void paint_message(const char* format) {
	if(!format || !format[0])
		return;
	pushrect push;
	width = 400;
	textfs(format);
	caret.y = metrics::padding * 2; height += 2;
	caret.x = (getwidth() - width - panel_width) / 2;
	strokeout(fillwindow, metrics::padding);
	strokeout(strokeborder, metrics::padding);
	textf(format);
}

static unsigned answer_key(int index) {
	switch(index) {
	case 0: case 1: case 2:
	case 3: case 4: case 5:
	case 6: case 7: case 8:
		return '1' + index;
	case 9: return '0';
	default: return 'A' + (index - 10);
	}
}

void creature::fixact(directionn d) {
	look(d);
	auto s2 = position;
	auto s1 = s2 + (next_tile[d] / 3);
	if(isvisible()) {
		fixmove(s1, tick_time / 3);
		fixmove(s2, tick_time / 3);
	}
}

void creature::fixact(visualn v) {
	if(!area_is(index, Visible))
		return;
	add_effect(position + point(0, -32), v);
}

void creature::fixmsg(const char* format, int param, glown color) {
	if(!isvisible())
		return;
	add_floatinfo(position - point(0, 64), format, param, color);
}

color get_color(glown v) {
	switch(v) {
	case GlowRed: return colors::red;
	case GlowGreen: return colors::green;
	case GlowBlue: return colors::blue;
	default: return colors::text;
	}
}

void set_disabled_fore() {
	fore = fore.mix(colors::form);
}

static void answer_paint_cell_small(int index, long value, const char* format, fnevent proc) {
	pushfore push_fore;
	auto push_caret = caret;
	auto push_width = width;
	button(answer_key(index), 24);
	width -= caret.x - push_caret.x;
	if(last_columns) {
		auto push_origin = caret;
		for(auto p = last_columns; *p; p++) {
			fore = push_fore.fore;
			caret = push_origin;
			width = p->width;
			auto pn = p->proc(index, value, format);
			if(pn)
				texta(pn, p->flags);
			push_origin.x += p->width;
		}
	} else
		textf(format);
	if(button_executed)
		execute(proc, value, index, format);
	caret = push_caret;
	caret.y += texth() + 2;
	width = push_width;
}

static void get_total_height(const answers& source) {
	auto total_height = 0;
	width = window_width - 60;
	textfs(console_text);
	total_height += height;
	auto minimal_width = width;
	auto minimal_height = texth() + 1;
	if(source)
		total_height += metrics::padding;
	for(auto& e : source) {
		width = window_width - 24 - metrics::padding;
		textfs(e.text);
		width += 24 + metrics::padding;
		if(minimal_width < width)
			minimal_width = width;
		if(height < minimal_height)
			height = minimal_height;
		total_height += height;
	}
	width = minimal_width;
	height = total_height;
}

static void paint_answers() {
	auto index = 0;
	auto push_height = height;
	height = texth() + 2;
	for(auto& e : an)
		answer_paint_cell_small(index++, e.value, e.text, buttonparam);
}

static void paint_answers(int columns, int column_width) {
	if(!columns)
		columns = 1;
	auto push_caret = caret;
	auto index = 0;
	auto per_column = (an.getcount() + columns - 1) / columns;
	if(!per_column)
		per_column = an.getcount();
	for(auto& e : an) {
		answer_paint_cell_small(index++, e.value, e.text, buttonparam);
		if((index % per_column) == 0) {
			caret.y = push_caret.y;
			caret.x += column_width;
		}
	}
}

static void paint_message_answers(int window_width) {
	if(!console_text[0])
		return;
	pushrect push;
	width = window_width;
	caret.y = metrics::padding * 2;
	caret.x = (getwidth() - window_width - panel_width) / 2;
	textf(console_text);
	caret.y += metrics::padding;
	auto index = 0;
	for(auto& e : an)
		answer_paint_cell_small(index++, e.value, e.text, buttonparam);
}

static void paint_dialog_message(int window_width) {
	caret.y = metrics::padding * 2;
	caret.x = (getwidth() - window_width - panel_width) / 2;
	strokeout(fillwindow, metrics::padding);
	strokeout(strokeborder, metrics::padding);
	paint_message_answers(window_width);
}

static void paint_header(const char* header) {
	if(!header)
		return;
	pushfont push(gres(Font2));
	pushfore push_fore(colors::header);
	texta(header, AlignCenter);
	caret.y += texth() + metrics::padding;
}

static void paint_window(const char* header, int window_width, int window_height) {
	caret.y = 32;
	caret.x = (getwidth() - window_width - panel_width) / 2;
	width = window_width; height = window_height;
	strokeout(fillwindow, metrics::padding, 192);
	strokeout(strokeborder, metrics::padding);
	answer_end = caret;
	answer_end.y = caret.y + height - texth() - metrics::padding;
	paint_header(header);
}

long choose_answers() {
	pushrect push;
	screenshoot screen;
	while(ismodal()) {
		screen.restore();
		get_total_height(an);
		paint_dialog_message(width);
		domodal();
	}
	screen.restore();
	console.clear();
	an.clear();
	return getresult();
}

void console_clear() {
	console.clear();
}

static void paint_answer_footer(const char* footer, const char* cancel, long cancel_value) {
	auto push_caret = caret;
	caret.x += 2; width -= 2;
	caret.y += 2; height -= 2;
	if(footer)
		textf(footer);
	caret = answer_end;
	auto push_width = width; width = -1;
	if(cancel) {
		button(cancel, KeyEscape, -1);
		fire(buttonparam, cancel_value);
	}
	width = push_width;
	caret = push_caret;
}

static void set_minimap_caret(point origin, short unsigned i) {
	caret.x = origin.x + (i % mps) * width;
	caret.y = origin.y + (i / mps) * height;
}

static void paint_area(point origin, int z) {
	pushrect push;
	pushfore push_fore;
	height = width = z;
	for(short unsigned i = 0; i < mps * mps; i++) {
		auto t = area->tiles[i];
		if(!t || !area_is(i, Explored))
			continue;
		set_minimap_caret(origin, i);
		fore = tile_frames[t].minimap;
		if(fore.u)
			rectf();
		if(area_is(i, Hidden))
			continue;
		auto f = area->features[i];
		fore = feature_frames[f].minimap;
		if(fore.u) {
			auto push_alpha = alpha; alpha = 128;
			rectf();
			alpha = push_alpha;
		}
	}
}

static void paint_area_screen(point origin, int z) {
	if(!player)
		return;
	auto s1 = point(camera.x / tsx, camera.y / tsy);
	pushrect push;
	pushfore push_fore;
	caret.x = origin.x + s1.x * z;
	caret.y = origin.y + s1.y * z;
	width = ((getwidth() - panel_width) / tsx + 2) * z;
	height = (getheight() / tsy + 1) * z;
	fore = colors::white;
	rectb();
}

static void paint_minimap_items(point origin, int z) {
	pushrect push;
	pushfore push_fore(color(255, 255, 0));
	height = width = z;
	update_items();
	for(auto p : items) {
		auto i = p->index;
		if(!area_is(i, Explored))
			continue;
		set_minimap_caret(origin, i);
		rectf();
	}
}

static void paint_minimap_creatures(point origin, int z, bool use_hearing) {
	pushrect push;
	pushfore push_fore;
	height = width = z;
	if(!player)
		return;
	update_creatures();
	for(auto p : creatures) {
		auto i = p->index;
		if(use_hearing) {
			if(player && !player->canhear(p->index))
				continue;
		} else if(!area_is(i, Explored))
			continue;
		set_minimap_caret(origin, i);
		if(player->isenemy(p))
			fore = color(255, 0, 0);
		else
			fore = color(255, 255, 255);
		rectf();
	}
}

static void paint_minimap() {
	const auto z = 2;
	paint_area(caret, z);
	paint_minimap_items(caret, z);
	paint_minimap_creatures(caret, z, true);
	paint_area_screen(caret, z);
}

static void paint_title(const char* header) {
	pushfore push(fore.mix(colors::form, 128));
	text(header, -1, 0);
}

static void paint_field(const char* header, const char* value) {
	auto ox = caret.x;
	paint_title(header);
	caret.x = caret.x + width - stat_value_width;
	text(value);
	caret.x = ox;
	caret.y += texth();
}

static void paint_field(const char* value) {
	text(value);
	caret.y += texth();
}

static void paint_grayed(const char* value, const char* grayed) {
	auto push_caret = caret;
	text(value);
	caret.x = text_next.x + textw(' ');
	pushfore push(fore.mix(colors::form, 128));
	text(grayed);
	caret.x = push_caret.x;
	caret.y += texth();
}

const char* getnm(const rangei& v) {
	static char temp[32]; stringbuilder sb(temp);
	if(v.count == 0)
		sb.add("%1i", v.start);
	else
		sb.add("%1i-%2i", v.start, v.start + v.count - 1);
	return temp;
}

static void paint_field(abilityn v) {
	switch(v) {
	case WeaponSkill:
		paint_field(getnm(v), str("%1i%%(%2)", player->abilities[v], getnm(player->damage(player->wears[MeleeWeapon], 0))));
		break;
	case BalisticSkill:
		if(player->wears[RangedWeapon])
			paint_field(getnm(v), str("%1i%%(%2)", player->abilities[v], getnm(player->damage(player->wears[RangedWeapon], 0))));
		else
			paint_field(getnm(v), str("%1i%%", player->abilities[v]));
		break;
	case Parry:
		paint_field(getnm(v), str("%1i%%", player->abilities[v]));
		break;
	case Hits:
		paint_field(getnm(v), str("%1i/%2i", player->hits, player->hits_maximum));
		break;
	case Mana:
		paint_field(getnm(v), str("%1i/%2i", player->mana, player->mana_maximum));
		break;
	case Experience:
		paint_field(getnm(v), str("%1i", player->experience));
		break;
	case Armor:
		if(player->abilities[Block])
			paint_field(getnm(v), str("%1i-%2i", player->abilities[Armor], player->abilities[Armor] + player->abilities[Block]));
		else
			paint_field(getnm(v), str("%1i", player->abilities[v]));
		break;
	default:
		paint_field(getnm(v), str("%1i", player->abilities[v]));
		break;
	}
}

static void paint_separator() {
	pushfore fore(colors::border);
	auto push = caret;
	caret.y += 3;
	caret.x -= metrics::padding + 1;
	line(caret.x + width + metrics::padding * 2 + 1, caret.y);
	caret.x = push.x;
	caret.y += 2;
}

static void paint_player_status() {
	if(!player)
		return;
	paint_field(player->name());
	paint_field(getnm(player->type));
	paint_grayed(getnm(player->background), str("%-1 %2i", getnm(Level), player->abilities[Level]));
	paint_separator();
	paint_field(Strenght);
	paint_field(Dexterity);
	paint_field(Wits);
	paint_separator();
	paint_field(WeaponSkill);
	paint_field(BalisticSkill);
	paint_field(Parry);
	paint_field(Armor);
	paint_separator();
	paint_field(Hits);
	paint_field(Mana);
	paint_separator();
	paint_field(Experience);
	paint_field(getnm(Coins), str("%1i", player->money));
	paint_field(getnm(Time), str("%Time"));
}

static void paint_status() {
	auto push_caret = caret;
	auto push_height = height;
	auto push_width = width;
	caret.x = getwidth() - panel_width;
	caret.y = 0;
	width = panel_width;
	height = getheight();
	fillform();
	strokeborder();
	setoffset(metrics::border, metrics::border);
	paint_player_status();
	caret.x = getwidth() - panel_width + 1;
	caret.y = getheight() - 128 - 1;
	paint_minimap();
	caret = push_caret;
	height = push_height;
	width = push_width - panel_width;
}

static bool can_clear_console(unsigned long current_tick) {
	return !last_message_tick || (current_tick - last_message_tick) > 4000;
}

static void update_message() {
	if(!console_text[0])
		return;
	auto current_tick = getcputime();
	if(can_clear_console(current_tick) || (hkey == KeyEscape)) {
		last_message_tick = 0;
		console.clear();
		if(hkey == KeyEscape)
			hkey = 0;
	}
}

static void set_ld_position() {
	caret.y = getheight() - height - metrics::padding * 2;
	caret.x = metrics::padding * 2;
	if(!player)
		return;
	auto x = player->position.x - camera.x;
	auto y = player->position.y - camera.y;
	if(y >= caret.y && x >= caret.x && x <= caret.x)
		caret.x = getwidth() - width - metrics::padding * 4 - panel_width;
}

void show_scene(fnevent proc, const char* header, const char* cancel) {
	pushrect push;
	pushfore push_fore;
	while(ismodal()) {
		fore = colors::form; rectf();
		setoffset(metrics::padding, metrics::padding);
		if(header) {
			pushfont push(metrics::h1);
			fore = colors::header;
			texta(header, AlignCenter);
			caret.y += texth();
			height -= texth();
		}
		fore = push_fore.fore;
		proc();
		setpos(metrics::padding, getheight() - texth() - 4);
		if(cancel) {
			button(cancel, KeyEscape, -1); fire(buttoncancel);
		}
		domodal();
	}
}

static void paint_text(const char* format, sprite* text_font, color text_fore, unsigned flags) {
	if(!format)
		return;
	pushfont push(text_font);
	pushfore push_fore(text_fore);
	texta(format, flags);
	caret.y += texth() + metrics::padding;
	height -= texth() + metrics::padding;
}

static void paint_scroll_text(const char* format, int& format_height) {
	static const char* cashe_string;
	static int cashe_origin;
	if(!format)
		return;
	if(format_height == -1) {
		pushrect push;
		textfs(format);
		format_height = height;
		cashe_string = 0;
		cashe_origin = 0;
	}
	auto push_clip = clipping; setclipall();
	if(cashe_string) {
		caret.y -= cashe_origin;
		textf(cashe_string);
	} else
		textf(format, cashe_string, cashe_origin);
	clipping = push_clip;
}

static int get_default_columns() {
	auto n = an.getcount();
	if(n < 5)
		return 1;
	else if(n < 10)
		return 2;
	return 3;
}

void show_message(const char* header, const char* subheader, const char* message, const char* cancel) {
	pushrect push;
	pushfore push_fore(colors::text);
	int maximum = -1;
	while(ismodal()) {
		fore = colors::form; rectf(); fore = push_fore.fore;
		setoffset(metrics::padding * 2, metrics::padding * 2);
		paint_text(header, metrics::h3, colors::header, AlignCenter);
		paint_text(subheader, metrics::h1, colors::header, AlignCenter);
		paint_scroll_text(message, maximum);
		setoffset(metrics::border * 2, 0);
		if(an) {
			caret.y += metrics::border;
			paint_answers(get_default_columns(), 180);
		}
		setpos(metrics::padding, getheight() - texth() - 4);
		if(cancel) {
			button(cancel, KeyEscape, -1);
			fire(buttoncancel);
		}
		domodal();
	}
}

static void execute_action() {
	use_action((effectn)hparam);
}

static void paint_element(unsigned char data, int index, const char* name, unsigned key) {
	auto push_caret = caret;
	button(key, 32);
	text(name);
	fire(execute_action, data, 0, 0);
	caret = push_caret;
}

static int get_actions_width() {
	auto result = 0;
	for(auto n : actions.records<effectn>()) {
		auto w = textw(getnm(n));
		if(result < w)
			result = w;
	}
	return result;
}

static void paint_actions() {
	if(!actions)
		return;
	const int dy = texth() + 1;
	pushrect push;
	width = metrics::padding + get_actions_width() + 32;
	height = actions.lenght() * dy;
	set_ld_position();
	strokeout(fillwindow, metrics::padding, 192);
	strokeout(strokeborder, metrics::padding);
	auto index = 0;
	for(auto n : actions.records<effectn>()) {
		paint_element(n, index, getnm(n), answer_key(index));
		caret.y += dy;
		index++;
	}
}

static void paint_legends(point origin, int z) {
	pushvalue<caret> push;
	pushfore push_fore;
	pushfont push_font;
	font = metrics::font;
	auto index = 1;
	for(auto& e : bsdata<sitei>()) {
		if(!e.ispresent())
			continue;
		if(!area_is(e.center(), Explored))
			continue;
		if(!e.ismarkable())
			continue;
		caret.x = origin.x + e.center().x * z + z / 2;
		caret.y = origin.y + e.center().y * z + z / 2;
		fore = colors::white;
		circlef(8);
		fore = colors::black;
		circle(8);
		char temp[260]; stringbuilder sb(temp);
		sb.add("%1i", index);
		caret.x -= textw(temp) / 2;
		caret.y -= texth() / 2;
		text(temp);
		index++;
	}
}

static void paint_legends_text(point origin) {
	pushvalue<caret> push;
	pushfore push_fore;
	pushfont push_font;
	font = metrics::font;
	caret = origin;
	auto index = 1;
	char temp[260]; stringbuilder sb(temp);
	for(auto& e : bsdata<sitei>()) {
		if(!e.ispresent())
			continue;
		if(!area_is(e.center(), Explored))
			continue;
		if(!e.ismarkable())
			continue;
		caret.x = origin.x;
		sb.clear(); sb.add("%1i.", index);
		text(temp);
		caret.x += 18;
		text(getnm(e.type));
		caret.y += texth();
		index++;
	}
}

static void press_key_exit() {
	if(hkey == KeyEscape)
		execute(buttoncancel);
}

static void paint_area_map() {
	if(area->level)
		paint_header(str("%1 (%-3 %2i)", getnm(area->type), area->level, getnm(Level)));
	else
		paint_header(getnm(area->type));
	// small_header(str(getnm("GlobalMapPosition"), game.position.x, game.position.y));
	const int z = 4;
	point origin;
	origin.x = 32;
	origin.y = (height - mps * z) / 2;
	paint_area(origin, z);
	paint_minimap_creatures(origin, z, true);
	paint_minimap_items(origin, z);
	paint_legends(origin, z);
	paint_legends_text({(short)(32 + mps * z + 16), origin.y});
	paint_area_screen(origin, z);
	press_key_exit();
}

static void pause_keys() {
	if(hkey == KeySpace || hkey == KeyEscape)
		execute(buttoncancel);
}

static void add_creatures() {
	update_creatures();
	for(auto p : creatures) {
		if(p->onscreen())
			add_object(p);
	}
}

static void paint_night_effect() {
	unsigned char ap = get_night_filter();
	if(!ap)
		return;
	pushfore push(color(0, 0, 64));
	auto pb = (unsigned char*)canvas->ptr(caret.x, caret.y);
	auto pe = pb + width * sizeof(color);
	auto h = height;
	while(h > 0) {
		for(auto p = pb; p < pe; p += sizeof(color)) {
			p[0] = (((int)p[0] * (255 - ap)) + ((fore.b) * (ap))) >> 8;
			p[1] = (((int)p[1] * (255 - ap)) + ((fore.g) * (ap))) >> 8;
			p[2] = (((int)p[2] * (255 - ap)) + ((fore.r) * (ap))) >> 8;
		}
		pb += canvas->scanline;
		pe += canvas->scanline;
		h--;
	}
}

static void paint_area_noclip() {
	set_srceen_area();
	clear_drawobjects();
	clear_objects();
	add_creatures();
	paint_floor();
	paint_features();
	paint_items();
	sort_objects();
	paint_objects();
	paint_effects();
	paint_move_effects();
	paint_night_effect();
	paint_los();
	paint_fow();
	for_each_object(paint_health_bar);
	paint_floatinfo();
}

static void paint_area() {
	pushrect push;
	auto push_clip = clipping; setclipall();
	paint_area_noclip();
	clipping = push_clip;
}

static void paint_area_cursor(short unsigned i) {
	pushrect push;
	auto push_clip = clipping; setclipall();
	paint_area_noclip();
	auto m = i2s(i) - camera;
	image(m.x, m.y, gres(ResCursors), 2, 0);
	clipping = push_clip;
}

static void paint_skills_block() {
	pushvalue<width> push(panel_width + 32);
	for(auto v = FirstSkill; v <= LastSkill; v = abilityn(v + 1)) {
		if(!player->istrain(v))
			continue;
		paint_field(getnm(v), str("%1i%%", player->get(v)));
	}
}

static void paint_spells_block() {
	pushvalue<width> push(panel_width + 32);
	for(auto v = FirstSpell; v <= LastSpell; v = effectn(v + 1)) {
		if(!player->known.is(v))
			continue;
		paint_field(getnm(v));
	}
}

static void paint_story_block() {
	pushvalue<width> push(width - caret.x);
	char temp[4096]; stringbuilder sb(temp);
	sb.add(story_backrgound[player->story[0]]);
	sb.adds(story_backrgound[player->story[1]]);
	sb.addn(story_backrgound[player->story[2]]);
	sb.adds(story_backrgound[player->story[3]]);
	textf(temp);
}

static void paint_skills() {
	paint_header(getnm(Skills));
	pushvalue<caret> push;
	caret.x += metrics::padding;
	paint_skills_block();
	paint_spells_block();
	caret = push.value; caret.x += panel_width + 32 + metrics::padding * 2; paint_story_block();
	press_key_exit();
}

static void check_end_turn() {
	if(need_end_turn) {
		need_end_turn = false;
		breakmodal(1);
	}
	if(have_orders() || have_floatinfo())
		breakmodal(1);
}

static void player_move_cmd() {
	player_move((directionn)hparam);
}

void set_item_color(const item& it) {
	if(it.countable())
		return;
	if(!it.identified_cba)
		fore = fore.mix(colors::form, 196);
	else if(it.is(Cursed))
		fore = fore.mix(colors::red, 128);
	else if(it.is(Blessed))
		fore = fore.mix(colors::green, 128);
	else if(it.is(Artifact))
		fore = fore.mix(colors::yellow, 128);
}

static void turn_player() {
	player->is(Mirrorred) ? player->remove(Mirrorred) : player->set(Mirrorred);
}

static void direction_keys(fnevent proc) {
	switch(hkey) {
	case KeyUp: execute(proc, North); break;
	case KeyPageUp: execute(proc, NorthEast); break;
	case KeyHome: execute(proc, NorthWest); break;
	case KeyDown: execute(proc, South); break;
	case KeyLeft: execute(proc, West); break;
	case KeyRight: execute(proc, East); break;
	case KeyPageDown: execute(proc, SouthEast); break;
	case KeyEnd: execute(proc, SouthWest); break;
	default: break;
	}
}

static void update_creature_orders() {
	update_creatures();
	for(auto p : creatures) {
		auto m = i2s(p->index);
		if(p->position != m)
			p->fixmove(m, tick_time);
	}
}

static void play_game_animate() {
	update_time();
	update_floatinfo();
	update_effects();
	update_move_effects();
	update_object_orders();
	paint_status();
	link_camera();
	paint_area();
	paint_actions();
	paint_message(console_text);
}

void wait_all() {
	clear_last_tick();
	sync_scene(play_game_animate, have_orders);
	sync_scene(play_game_animate, have_floatinfo);
	sync_scene(play_game_animate, have_effects);
	sync_scene(play_game_animate, have_move_effects);
}

void explore_all_area() {
	area_set({0, 0, mps, mps}, Explored);
}

static void show_game(fnevent proc) {
	while(ismodal()) {
		paint_status();
		fillform();
		proc();
		domodal();
	}
}

static void show_game_no_status(fnevent proc) {
	while(ismodal()) {
		fillform();
		proc();
		domodal();
	}
}

void show_area_map() {
	show_game_no_status(paint_area_map);
}

static void show_skills() {
	show_game(paint_skills);
}

static void standart_keys() {
	switch(hkey) {
	case 'Q': execute(player_shoot); break;
	case 'P': execute(open_ground); break;
	case 'D': execute(open_drop_item); break;
	case 'I': execute(open_inventory); break;
	case 'U': execute(open_backpack); break;
	case 'M': execute(show_area_map); break;
	case 'X': execute(show_skills); break;
	case 'S': execute(cast_last_spell); break;
	case Ctrl + 'Q': execute(game_autosave); break;
	case Ctrl + 'S': execute(cast_spell); break;
	case Ctrl + 'M': execute(open_manual); break;
	default:
#ifdef _DEBUG
		debug_keys();
#endif
		break;
	}
}

static void paint_tile(resid res, short unsigned i, landscapen t) {
	auto f = get_frame(i, t);
	image(gres(res), f, 0);
}

static void paint_cornered(resid res, short unsigned i, landscapen t) {
	auto p = gres(res);
	auto f = get_frame(i, t);
	image(p, f, 0);
	// Corner NW
	if((f == 0 || f == 1 || f == 8 || f == 9) && !left_side(i) && !down_side(i) && world_tiles[i + mps - 1] != t)
		image(p, 19, 0);
	if((f == 0 || f == 1 || f == 4 || f == 5) && !right_side(i) && !down_side(i) && world_tiles[i + mps + 1] != t)
		image(p, 18, 0);
	if((f == 0 || f == 2 || f == 4 || f == 6) && !right_side(i) && !up_side(i) && world_tiles[i - mps + 1] != t)
		image(p, 16, 0);
}

static void paint_plains(int r) {
	image(caret.x, caret.y, gres(ResWmpPlains), ((r % 5) == 0) ? 1 : 0, 0);
}

static void paint_world_low() {
	pushvalue<caret> push;
	for(auto y = 0; y < 7; y++) {
		for(auto x = 0; x < 10; x++) {
			caret.x = x * wmp_ex + wmp_ex / 2;
			caret.y = y * wmp_ey + wmp_ey / 2;
			auto i = m2i(x, y);
			auto r = (x + y);
			auto t = world_tiles[y * mps + x];
			switch(t) {
			case River:
				paint_cornered(ResWmpRiver, i, t);
				break;
			case Hills:
				paint_plains(r);
				break;
			default:
				paint_plains(r);
				break;
			}
		}
	}
}

static void paint_world_high() {
	pushvalue<caret> push;
	for(auto y = 0; y < 7; y++) {
		for(auto x = 0; x < 10; x++) {
			caret.x = x * wmp_ex + wmp_ex / 2;
			caret.y = y * wmp_ey + wmp_ey / 2;
			auto i = m2i(x, y);
			auto r = (x + y);
			auto t = world_tiles[y * mps + x];
			switch(t) {
			case Peaks:
				paint_tile(ResWmpPeaks, i, t);
				break;
			default:
				break;
			}
		}
	}
}

static void paint_world_avatar() {
	pushrect push;
	pushvalue<last_object> push_player(human);
	surface bm(84, 112, 32);
	auto pos = i2m(game.world_index);
	auto xs = pos.x * wmp_ex + wmp_ex / 2 - 21;
	auto ys = pos.y * wmp_ey + wmp_ey / 2 - 48;
	blit(bm, 0, 0, 84, 112, 0, *canvas, xs, ys, 84 / 2, 112 / 2);
	if(true) {
		pushvalue<canvas> push(&bm);
		caret.x = 42;
		caret.y = 96;
		paint_creature();
	}
	blit(*canvas, xs, ys, 84 / 2, 112 / 2, 0, bm, 0, 0, bm.width, bm.height);
}

static void player_move_world_cmd() {
	player_move_world((directionn)hparam);
}

void choose_player_world_move() {
	while(ismodal()) {
		update_player();
		fillform();
		paint_world_low();
		paint_world_high();
		paint_world_avatar();
		paint_message(console_text);
		direction_keys(player_move_world_cmd);
		standart_keys();
		domodal();
		update_message();
		check_end_turn();
	}
}

void choose_player_move() {
	link_camera();
	update_creature_orders();
	wait_all();
	update_los();
	while(ismodal()) {
		paint_status();
		paint_area();
		paint_actions();
		paint_message(console_text);
		direction_keys(player_move_cmd);
		standart_keys();
		domodal();
		update_message();
		check_end_turn();
	}
}

long choose_menu(const char* cancel, const char* footer, int menu_width, int menu_height, bool auto_choose, long cancel_value) {
	if(auto_choose) {
		if(!an)
			return 0;
		else if(an.getcount() == 1) {
			auto result = an.elements[0].value;
			an.clear();
			return result;
		}
	}
	if(menu_height == -1) {
		menu_height = an.elements.count * (texth() + 2) + metrics::padding;
		if(cancel)
			menu_height += texth() + metrics::padding;
		if(answers::header)
			menu_height += gres(Font2)->height + metrics::padding;
	}
	if(menu_width == -1) {
		menu_width = 0;
		for(auto& e : an) {
			auto w = textw(e.text) + 24 + metrics::padding * 2;
			if(menu_width < w)
				menu_width = w;
		}
		if(answers::header) {
			pushfont push(gres(Font2));
			auto w = textw(answers::header) + metrics::padding * 2;
			if(menu_width < w)
				menu_width = w;
		}
	}
	pushrect push;
	while(ismodal()) {
		paint_status();
		paint_area();
		paint_window(answers::header, menu_width, menu_height);
		paint_answers();
		paint_answer_footer(footer, cancel, cancel_value);
		paint_message(console_text);
		domodal();
		update_message();
	}
	an.clear();
	return getresult();
}

short unsigned choose_indecies(const char* header, bool can_cancel) {
	if(!indecies)
		return 0xFFFF;
	auto n = 0;
	while(ismodal()) {
		paint_status();
		paint_area_cursor(indecies.data[n]);
		paint_message(header);
		domodal();
		switch(hkey) {
		case KeyLeft: if(!n) n = indecies.count - 1; else n--; break;
		case KeyRight: if(++n == indecies.count) n = 0; break;
		case KeyEnter: breakmodal(indecies.data[n]); break;
		case KeyEscape: if(can_cancel) breakmodal(-1); break;
		default: break;
		}
	}
	return (short unsigned)getresult();
}

static void button_vertical(const char* title, unsigned key) {
	button_check(key, false);
	paint_button(title, button_pressed);
}

static void paint_main_menu() {
	pushrect push;
	auto button_width = 200;
	auto button_height = texth() + metrics::padding;
	auto index = 0;
	setpos((getwidth() - button_width) / 2, getheight() - button_height * (an.elements.count + 1), button_width, button_height);
	for(auto& e : an) {
		button_vertical(e.text, answer_key(index++));
		caret.y += button_height;
		fire(buttonparam, e.value);
	}
}

long choose_main_menu() {
	show_game_no_status(paint_main_menu);
	an.clear();
	return getresult();
}

void choose_next_scene() {
	auto proc = (fnevent)choose_main_menu();
	if(proc)
		proc();
}

bool confirm(const char* format) {
	println(format);
	an.add(1, getnm(Yes));
	an.add(0, getnm(No));
	return choose_answers();
}

static void camera_initialize() {
	camera_maximum.x = mps * tsx;
	camera_maximum.y = mps * tsy;
}

static void console_print(char symbol, const char* format, const char* format_param) {
	auto current_tick = getcputime();
	if(can_clear_console(current_tick))
		console.clear();
	const char* p0 = 0;
	if(console)
		p0 = console.get() - 1;
	if(symbol)
		console.addsep(symbol);
	auto p = console.get();
	console.addv(format, format_param);
	last_message_tick = getcputime();
	auto need_upper = false;
	if(symbol == '\n' || !p0)
		need_upper = true;
	else if(p0)
		need_upper = (*p0 == '.' || *p0 == '?' || *p0 == '!');
	if(need_upper)
		p[0] = upper_symbol(p[0]);
}

void initialize_gui() {
	set_dark_theme();
	print_proc = console_print;
	font = metrics::font;
	fore = colors::text;
	metrics::padding = 4;
	camera_initialize();
	sys_create_window(window_width, window_height);
#ifdef _DEBUG
	sys_caption(str("%1 seed %2i", getnm(ApplicationTitle), xrand_origin_seed));
#else
	sys_caption(getnm(ApplicationTitle));
#endif // _DEBUG
	camera_set_screen(478, 376);
}

BSDATA(drawrender) = {
	{paint_shadow},
	{paint_feature},
	{paint_wall},
	{paint_creature},
};
BSDATAF(drawrender)
static_assert(lenghtof(bsdata<drawrender>::elements) == (RenderCreature + 1), "Invalid render types count");