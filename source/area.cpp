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
//  See the License for the specific language governing permissions and
//  limitations under the License.

#include "area.h"
#include "bsdata.h"
#include "creature.h"
#include "creaturea.h"
#include "direction.h"
#include "game.h"
#include "generate.h"
#include "indexa.h"
#include "math.h"
#include "rand.h"
#include "slice.h"

unsigned short current_area;

areai* area;
sitei* site;

short unsigned movement_rate[mps * mps];
static short unsigned stack[128 * 128];
static short unsigned* push_counter;
static short unsigned* pop_counter;
static const directionn orientations_7b7[49] = {
	NorthWest, NorthWest, North, North, North, NorthEast, NorthEast,
	NorthWest, NorthWest, NorthWest, North, NorthEast, NorthEast, NorthEast,
	West, West, NorthWest, North, NorthEast, East, East,
	West, West, West, North, East, East, East,
	West, West, SouthWest, South, SouthEast, East, East,
	SouthWest, SouthWest, SouthWest, South, SouthEast, SouthEast, SouthEast,
	SouthWest, SouthWest, South, South, South, SouthEast, SouthEast,
};
static directionn all_directions[] = {West, East, North, South, NorthWest, NorthEast, SouthWest, SouthEast};

template<> slice<featuren> random_group<featuren>(featuren v) {
	static featuren random_altar[] = {AltarEvil, AltarGood, AltarNeutral};
	static featuren random_trap[] = {Pit, FireTrap, AcidTrap, GasTrap, SnakeTrap};
	switch(v) {
	case RandomAltar: return random_altar;
	case RandomTrap: return random_trap;
	default: return {};
	}
}

int get_overland_move_cost(landscapen v) {
	switch(v) {
	case Mountains: return 200;
	case Hills: return 150;
	case Swamp: return 150;
	default: return 100;
	}
}

directionn lookat(point s, point d) {
	const int osize = 7;
	int dx = d.x - s.x;
	int dy = d.y - s.y;
	int st = (2 * imax(iabs(dx), iabs(dy)) + osize - 1) / osize;
	if(!st)
		return Center;
	int ax = dx / st;
	int ay = dy / st;
	return orientations_7b7[(ay + (osize / 2)) * osize + ax + (osize / 2)];
}

directionn area_look(apos s, apos d) {
	const int osize = 7;
	int dx = d.x - s.x;
	int dy = d.y - s.y;
	int st = (2 * imax(iabs(dx), iabs(dy)) + osize - 1) / osize;
	if(!st)
		return Center;
	int ax = dx / st;
	int ay = dy / st;
	return orientations_7b7[(ay + (osize / 2)) * osize + ax + (osize / 2)];
}

apos random_pos(const abox& v) {
	if(!v.w || !v.h)
		return apos(v.x, v.y);
	return apos(
		v.x + xrand(v.w),
		v.y + xrand(v.h));
}

static void addwave(short unsigned v) {
	*push_counter++ = v;
	if(push_counter >= stack + sizeof(stack) / sizeof(stack[0]))
		push_counter = stack;
}

static short unsigned getwave() {
	auto index = *pop_counter++;
	if(pop_counter >= stack + sizeof(stack) / sizeof(stack[0]))
		pop_counter = stack;
	return index;
}

bool is_wall(tilen v) {
	return v == NoTile || v >= WallCave;
}

bool is_trap(featuren v) {
	return v >= FirstTrap && v <= LastTrap;
}

bool is_area_road(short unsigned v) {
	return area->tiles[v] == Rock;
}

static bool iswall(short unsigned v) {
	if(v == Blocked)
		return true;
	auto t = area->tiles[v];
	return t == NoTile || t >= WallCave;
}

bool is_feature(short unsigned i) {
	return i != Blocked && area->features[i] != NoFeature;
}

bool is_corridor(short unsigned v) {
	if(iswall(v))
		return false;
	auto vn = to(v, North);
	auto vs = to(v, South);
	auto ve = to(v, East);
	auto vw = to(v, West);
	if(iswall(vn)) // Walls is north and south
		return iswall(vs) && !iswall(ve) && !iswall(vw);
	else // Walls is east and west
		return !iswall(vs) && iswall(ve) && iswall(vw);
}

bool is_up_wall(short unsigned v) {
	if(iswall(v))
		return false;
	auto vn = to(v, North);
	auto vs = to(v, South);
	return iswall(vn) && !iswall(vs);
}

bool is_overland(landscapen v) {
	switch(v) {
	case Caves:
	case Ruins:
	case Mines:
		return false;
	default:
		return true;
	}
}

void block_features(bool ignore_water) {
	for(auto i = 0; i < mps * mps; i++) {
		if(!is_free(area->features[i], ignore_water))
			movement_rate[i] = Blocked;
	}
}

void block_creatures(const creature* ignore) {
	update_creatures();
	for(auto p : creatures) {
		if(ignore == p)
			continue;
		movement_rate[p->index] = Blocked;
	}
}

void block_tiles(tilen v) {
	for(auto i = 0; i < mps * mps; i++) {
		if(area->tiles[i] == v)
			movement_rate[i] = Blocked;
	}
}

void block_tiles(bool ignore_water) {
	for(auto i = 0; i < mps * mps; i++) {
		if(!is_free(area->tiles[i], ignore_water))
			movement_rate[i] = Blocked;
	}
}

void block_zero() {
	for(auto i = 0; i < mps * mps; i++) {
		if(movement_rate[i] >= NotCalculatedMovement)
			movement_rate[i] = Blocked;
	}
}

void area_change(tilen t1, tilen t2) {
	for(auto i = 0; i < mps * mps; i++) {
		if(area->tiles[i] == t1)
			area->tiles[i] = t2;
	}
}

void area_change(featuren t1, featuren t2) {
	for(auto i = 0; i < mps * mps; i++) {
		if(area->features[i] == t1)
			area->features[i] = t2;
	}
}

void areai::clear() {
	need_update_creatures = true;
	need_update_items = true;
	memset((void*)this, 0, sizeof(*this));
	for(auto& e : params)
		e = (unsigned char)(xrand() % 256);
}

void clear_path() {
	for(auto& e : movement_rate)
		e = NotCalculatedMovement;
	push_counter = stack;
	pop_counter = stack;
}

static void make_wave() {
	while(pop_counter != push_counter) {
		auto m = getwave();
		auto cost = movement_rate[m] + 1;
		for(auto d : all_directions) {
			auto m1 = to(m, d, Blocked);
			if(m1 == Blocked)
				continue;
			auto c1 = movement_rate[m1];
			if(c1 == Blocked || c1 <= cost)
				continue;
			movement_rate[m1] = cost;
			addwave(m1);
		}
	}
}

static void make_wave_no_diagonal() {
	while(pop_counter != push_counter) {
		auto m = getwave();
		auto cost = movement_rate[m] + 1;
		for(auto d : all_around_straight) {
			auto m1 = to(m, d, Blocked);
			if(m1 == Blocked)
				continue;
			auto c1 = movement_rate[m1];
			if(c1 == Blocked || c1 <= cost)
				continue;
			movement_rate[m1] = cost;
			addwave(m1);
		}
	}
}

void make_wave(short unsigned start, short unsigned goal, bool diagonal) {
	movement_rate[start] = 0;
	movement_rate[goal] = 0;
	addwave(start);
	if(!diagonal)
		make_wave_no_diagonal();
	else
		make_wave();
	block_zero();
}

directionn move_lower(short unsigned start, short unsigned goal) {
	auto cost = 0xFFFF;
	auto result = Center;
	if(goal == start)
		return Center;
	for(auto d : all_directions) {
		auto i1 = to(start, d, Blocked);
		if(i1 == Blocked)
			continue;
		if(i1 == start)
			return d;
		auto c1 = movement_rate[i1];
		if(c1 >= cost)
			continue;
		result = d;
		cost = c1;
	}
	return result;
}

directionn move_greater(short unsigned start, short unsigned goal) {
	auto cost = 0;
	auto result = Center;
	if(goal == start)
		return Center;
	for(auto d : all_directions) {
		auto i1 = to(start, d, Blocked);
		if(i1 == Blocked)
			continue;
		if(i1 == start)
			return d;
		auto c1 = movement_rate[i1];
		if(c1 == Blocked || c1 <= cost)
			continue;
		result = d;
		cost = c1;
	}
	return result;
}

bool area_is(short unsigned i, areafn f) {
	return (area->flags[i] & (1 << f)) != 0;
}

bool area_iswall(short unsigned i) {
	return area->features[i] == DoorHidden || is_wall(area->tiles[i]);
}

void area_set(short unsigned m, tilen v) {
	area->tiles[m] = v;
	area->features[m] = NoFeature;
}

void area_set(short unsigned i, featuren v) {
	area->features[i] = random(v);
}

void area_set(const abox& m, featuren v) {
	area->features[random_pos(m)] = v;
}

void indexa::select(const abox& m, fnareais allow, bool keep) {
	auto x2 = m.x + m.w;
	auto y2 = m.y + m.h;
	for(auto y = m.y; y < y2; y++) {
		for(auto x = m.x; x < x2; x++) {
			short unsigned i = apos(x, y);
			if(!is_free(area->tiles[i], false))
				continue;
			if(!is_free(area->features[i], false))
				continue;
			if(allow && allow(i) != keep)
				continue;
			add(i);
		}
	}
}

void area_set(const abox& m, fnarea proc, int count) {
	indexa source;
	source.select(m, 0, false);
	source.shuffle();
	if(source.count < unsigned(count))
		count = source.count;
	for(auto i = 0; i < count; i++)
		proc(source.data[i]);
}

void area_set(const abox& m, tilen v) {
	auto y2 = m.y + m.h;
	for(auto y = m.y; y < y2; y++) {
		auto i2 = m2i(m.x + m.w, y);
		for(auto i = m2i(m.x, y); i < i2; i++)
			area_set(i, v);
	}
}

void area_set(const abox& m, tilen v, int chance) {
	auto y2 = m.y + m.h;
	for(auto y = m.y; y < y2; y++) {
		auto i2 = m2i(m.x + m.w, y);
		for(auto i = m2i(m.x, y); i < i2; i++) {
			if(d100() < chance)
				area_set(i, v);
		}
	}
}

void area_hor(short unsigned i, tilen v, short unsigned count) {
	count += i;
	while(i < count)
		area_set(i++, v);
}

void area_ver(short unsigned i, tilen v, short unsigned count) {
	count = i + count * mps;
	while(i < count) {
		area_set(i, v);
		i += mps;
	}
}

void area_set(const abox& m, areafn v) {
	auto y2 = m.y + m.h;
	for(auto y = m.y; y < y2; y++) {
		auto i2 = m2i(m.x + m.w, y);
		for(auto i = m2i(m.x, y); i < i2; i++)
			area_set(i, v);
	}
}

void area_set(short unsigned i, fnarea proc, int radius) {
	auto x0 = i % mps;
	auto y0 = i / mps;
	auto y2 = y0 + radius;
	auto x2 = x0 + radius;
	for(auto y = y0 - radius; y < y2; y++) {
		for(auto x = x0 - radius; x < x2; x++) {
			if(x < 0 || x >= mps || y < 0 || y >= mps)
				continue;
			proc(apos(x, y));
		}
	}
}

void area_set(const abox& m, areafn v, int chance) {
	auto y2 = m.y + m.h;
	for(auto y = m.y; y < y2; y++) {
		auto i2 = m2i(m.x + m.w, y);
		for(auto i = m2i(m.x, y); i < i2; i++) {
			if(d100() < chance)
				area_set(i, v);
		}
	}
}

void area_set(const abox& m, featuren v, int chance) {
	if(!chance)
		return;
	auto y2 = m.y + m.h;
	for(auto y = m.y; y < y2; y++) {
		auto i2 = m2i(m.x + m.w, y);
		for(auto i = m2i(m.x, y); i < i2; i++) {
			if(d100() < chance)
				area_set(i, v);
		}
	}
}

void area_set(short unsigned i, areafn v) {
	area->flags[i] |= 1 << v;
}

void area_remove(short unsigned i, areafn v) {
	area->flags[i] &= ~(1 << v);
}

void area_block(short unsigned m, unsigned short v) {
	movement_rate[m] = v;
}

int area_range(short unsigned i1, short unsigned i2) {
	auto x1 = i1 % mps;
	auto y1 = i1 / mps;
	auto x2 = i2 % mps;
	auto y2 = i2 / mps;
	return imax(iabs(x1 - x2), iabs(y1 - y2));
}

short unsigned to(short unsigned m, directionn d, short unsigned me) {
	switch(d) {
	case North: return up_side(m) ? me : (m - mps);
	case NorthWest: return (up_side(m) || left_side(m)) ? me : (m - mps - 1);
	case NorthEast: return (up_side(m) || right_side(m)) ? me : (m - mps + 1);
	case West: return left_side(m) ? me : (m - 1);
	case East: return right_side(m) ? me : (m + 1);
	case South: return down_side(m) ? me : (m + mps);
	case SouthWest: return (down_side(m) || left_side(m)) ? me : (m + mps - 1);
	case SouthEast: return (down_side(m) || right_side(m)) ? me : (m + mps + 1);
	default: return me;
	}
}

bool line_los(int x0, int y0, int x1, int y1, fnareais test) {
	int dx = iabs(x1 - x0), sx = x0 < x1 ? 1 : -1;
	int dy = iabs(y1 - y0), sy = y0 < y1 ? 1 : -1;
	int err = (dx > dy ? dx : -dy) / 2, e2;
	for(;;) {
		if(x0 >= 0 && x0 < mps && y0 >= 0 && y0 < mps) {
			if(!test(m2i(x0, y0)))
				return false;
		}
		if(x0 == x1 && y0 == y1)
			return true;
		e2 = err;
		if(e2 > -dx) {
			err -= dy;
			x0 += sx;
		}
		if(e2 < dy) {
			err += dx;
			y0 += sy;
		}
	}
}

void area_los(short unsigned i, int r, fnareais test) {
	point m(i % mps, i / mps);
	for(auto x = m.x - r; x <= m.x + r; x++) {
		line_los(m.x, m.y, x, m.y - r, test);
		line_los(m.x, m.y, x, m.y + r, test);
	}
	for(auto y = m.y - r; y <= m.y + r; y++) {
		line_los(m.x, m.y, m.x - r, y, test);
		line_los(m.x, m.y, m.x + r, y, test);
	}
}

bool is_free(tilen v, bool ignore_water) {
	switch(v) {
	case Water:
	case DeepWater:
	case DarkWater:
		if(ignore_water)
			break;
		return false;
	case WallBuilding:
	case WallCave:
	case WallDungeon:
	case WallFire:
	case WallIce:
		return false;
	case NoTile:
		return false;
	default:
		break;
	}
	return true;
}

bool is_free(featuren v, bool ignore_doors) {
	switch(v) {
	case TreePalm: case Tree: case DeadTree:
	case Grave:
	case Statue:
	case Furnance:
	case Chest: case ChestLocked:
		return false;
	case Door: case DoorLocked: case StuckDoor:
		if(ignore_doors)
			break;
		return false;
	case StairsUp: case StairsDown:
		return false;
	default:
		break;
	}
	return true;
}

int get_move_cost(featuren v) {
	switch(v) {
	case FootHill: return 150;
	case FootMud: return 200;
	default: return 100;
	}
}

int area_get_monsters(short unsigned i1, int radius) {
	update_creatures();
	auto result = 0;
	for(auto p : creatures) {
		if(!(*p) || !p->is(Local))
			continue;
		if(area_range(i1, p->index) > radius)
			continue;
		result++;
	}
	return result;
}

bool area_have_monsters(short unsigned i1, int radius) {
	update_creatures();
	for(auto p : creatures) {
		if(!(*p) || !p->is(Local))
			continue;
		if(area_range(i1, p->index) > radius)
			continue;
		return true;
	}
	return false;
}

bool area_have_npc(short unsigned i1, int radius) {
	update_creatures();
	for(auto p : creatures) {
		if(!(*p) || p->is(Local) || p->isowner())
			continue;
		if(area_range(i1, p->index) > radius)
			continue;
		return true;
	}
	return false;
}

static short unsigned area_free_horz(short unsigned index, int count, fnareais test_free) {
	if(count <= 0)
		return 0xFFFF;
	for(auto index_end = index + count; index < index_end; index++) {
		if(test_free(index))
			return index;
	}
	return 0xFFFF;
}

static short unsigned area_free_vert(short unsigned index, int count, fnareais test_free) {
	if(count <= 0)
		return 0xFFFF;
	for(auto index_end = index + count; index < index_end; index += mps) {
		if(test_free(index))
			return index;
	}
	return 0xFFFF;
}

short unsigned area_find(featuren v) {
	for(auto i = 0; i < mps * mps; i++) {
		if(area->features[i] == v)
			return i;
	}
	return Blocked;
}

short unsigned area_free(short unsigned index, fnareais test_free, int max_radius) {
	if(index >= mps * mps)
		return Blocked;
	if(test_free(index))
		return index;
	apos m = index;
	for(auto radius = 1; radius <= max_radius; radius++) {
		auto x1 = m.x - radius;
		if(x1 < 0)
			x1 = 0;
		auto x2 = m.x + radius;
		if(x2 >= mps)
			x2 = mps - 1;
		auto y1 = m.y - radius;
		if(y1 < 0)
			y1 = 0;
		auto y2 = m.y + radius;
		if(y2 >= mps)
			y2 = mps - 1;
		if((xrand() % 2) != 0) {
			auto n = area_free_horz(apos(x1, y1), x2 - x1 + 1, test_free);
			if(n != 0xFFFF)
				return n;
			n = area_free_horz(apos(x1, y2), x2 - x1 + 1, test_free);
			if(n != 0xFFFF)
				return n;
		} else {
			auto n = area_free_horz(apos(x1, y2), x2 - x1 + 1, test_free);
			if(n != 0xFFFF)
				return n;
			n = area_free_horz(apos(x1, y1), x2 - x1 + 1, test_free);
			if(n != 0xFFFF)
				return n;
		}
		if((xrand() % 2) != 0) {
			auto n = area_free_vert(apos(x1, y1 + 1), y2 - y1 - 2 + 1, test_free);
			if(n != 0xFFFF)
				return n;
			n = area_free_vert(apos(x2, y1 + 1), y2 - y1 - 2 + 1, test_free);
			if(n != 0xFFFF)
				return n;
		} else {
			auto n = area_free_vert(apos(x2, y1 + 1), y2 - y1 - 2 + 1, test_free);
			if(n != 0xFFFF)
				return n;
			n = area_free_vert(apos(x1, y1 + 1), y2 - y1 - 2 + 1, test_free);
			if(n != 0xFFFF)
				return n;
		}
	}
	return 0xFFFF;
}

static featuren compare_feature;

static bool is_compare_feature(short unsigned i) {
	return area->features[i] == compare_feature;
}

short unsigned area_nearest(short unsigned center, featuren v, int max_radius) {
	compare_feature = v;
	return area_free(center, is_compare_feature, 1);
}

directionn area_border(apos v) {
	if(v.x == 0)
		return West;
	else if(v.x == mps - 1)
		return East;
	else if(v.y == 0)
		return North;
	else if(v.y == mps - 1)
		return South;
	return Center;
}

short unsigned area_border(short unsigned index, directionn d) {
	if(index == Blocked)
		return index;
	switch(d) {
	case North: return m2i(index % mps, 0);
	case South: return m2i(index % mps, mps - 1);
	case East: return m2i(mps - 1, index / mps);
	case West: return m2i(0, index / mps);
	default: return index;
	}
}

static void check_diagonal_floor(short unsigned i, short unsigned iv, short unsigned ih, directionn dw, tilen floor, tilen wall) {
	if(iv == Blocked || ih == Blocked)
		return;
	if(area->tiles[i] != wall)
		return;
	auto i1 = to(iv, dw);
	if(i1 == Blocked)
		return;
	if(area->tiles[i1] == wall && area->tiles[ih] == floor && area->tiles[iv] == floor)
		area->tiles[i1] = floor;
}

void area_correct_tiles() {
	auto wall = wall_tile();
	auto floor = floor_tile();
	for(short unsigned i = 0; i < mps * mps; i++) {
		auto in = to(i, North);
		auto iw = to(i, West);
		auto ie = to(i, East);
		check_diagonal_floor(i, in, iw, West, floor, wall);
		check_diagonal_floor(i, in, ie, East, floor, wall);
		auto is = to(i, South);
		check_diagonal_floor(i, is, iw, West, floor, wall);
		check_diagonal_floor(i, is, ie, East, floor, wall);
	}
}

int areai::darkness() const {
	int result = 0;
	if(is_overland(area->type)) {
		if(is_darktime())
			result++;
		if(is_night())
			result++;
	} else {
		result = 3;
		if(area->is(Dark))
			result++;
	}
	return result;
}

void area_damage(const abox& m, int value, featn type) {
	update_creatures();
	for(auto p : creatures) {
		if(m.have(p->index))
			p->damage(xrand(1, value), type);
	}
}