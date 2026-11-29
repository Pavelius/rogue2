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

#include "action.h"
#include "answers.h"
#include "area.h"
#include "bsdata.h"
#include "creature.h"
#include "creaturea.h"
#include "draw.h"
#include "draw_column.h"
#include "enchant.h"
#include "game.h"
#include "itemlay.h"
#include "indexa.h"
#include "print.h"
#include "pushvalue.h"
#include "rand.h"
#include "stringbuilder.h"
#include "stringvar.h"
#include "timer.h"
#include "variant.h"

BSDATAC(areai, 512)
BSDATAC(creature, 1024)
BSDATAC(enchanti, 512)
BSDATAC(itemlay, 8192)
BSDATAC(sitei, 2048)

collectionv<actioni> actions;

gamei game;
static wearn last_wear;

static void all(fnevent proc) {
	pushvalue push(player);
	update_creatures();
	for(auto p : creatures) {
		player = p;
		proc();
	}
}

static void all_next(fnevent proc) {
	pushvalue push(player);
	update_creatures();
	for(auto p : creatures) {
		player = p;
		proc();
		if(!running_scene())
			break;
	}
}

static monstern random_encounter(siten v) {
	switch(v) {
	case PeasantHouse: return RandomPeasant;
	default: return (monstern)0;
	}
}

static monstern random_road_encounter(landscapen v) {
	switch(v) {
	case Village: return RandomVillager;
	default: return (monstern)0;
	}
}

static bool is_hostile(monstern v) {
	switch(v) {
	case RandomPeasant:
	case RandomVillager:
		return false;
	default: return v < FirstNpc;
	}
}

static void check_monster_encounters() {
	for(auto& e : bsdata<sitei>()) {
		if(!e.ispresent())
			continue;
		auto center = e.center();
		auto range = area_range(human->index, center);
		if(range != locale_remove_range - 2)
			continue;
		auto monster = random_encounter(e.type);
		if(!monster)
			continue;
		if(area_have_monsters(center, 3))
			continue; // If any monster present - not spawn any creatures
		auto count = xrand(2, 4);
		for(auto i = 0; i < count; i++)
			create_monster(center, monster, is_hostile(monster));
	}
}

static bool is_area_human_hear(short unsigned v) {
	return human->canhear(v);
}

static bool match_sight(point p1, point p2, directionn d) {
	if(d == Center)
		return true;
	return lookat(p1, p2) == d;
}

static bool is_area_human_sight(short unsigned v) {
	return match_sight(i2s(human->index), i2s(v), game.sight);
}

static void check_road_encounter() {
	if(!human)
		return;
	auto monster = random_road_encounter(area->type);
	if(!monster)
		return;
	indecies.clear();
	indecies.selectbox(human->index, locale_appear_range);
	indecies.match(is_area_road, true);
	indecies.match(is_area_human_hear, false);
	indecies.match(is_area_human_sight, true);
	if(!indecies)
		return;
	auto center = indecies.random();
	if(area_have_monsters(center, 2))
		return; // If any monster present - not spawn any creatures
	create_monster(center, monster, false);
}

void check_human_turn() {
	if(!human || !player->ishuman())
		return;
	check_monster_encounters();
}

static void monsters_spawning() {
}

static void update_need() {
}

static void update_every_serveral_days() {
}

static void creature_every_day_part() {
}

static void remove_flags(areafn f, int chance) {
	for(short unsigned i = 0; i < mps * mps; i++) {
		if(!area_is(i, f))
			continue;
		if(d100() >= chance)
			continue;
		area_remove(i, f);
	}
}

static void apply_temperature() {
	remove_flags(Iced, 20);
}

static void auto_activate_features() {
}

static const char* inventory_wear_name(int index, long value, const char* format) {
	auto w = (wearn)((item*)value - player->wears);
	return str("%1:", getnm(w));
}

static const char* str_weight(long n, const char* zero = "-") {
	if(!n)
		return zero;
	return str("%1i.%2i", n / 100, n % 100);
}

static const char* inventory_item_weight(int index, long value, const char* format) {
	return str_weight(((item*)value)->weight());
}

static const char* inventory_item(int index, long value, const char* format) {
	pushfore push;
	auto p = (item*)value;
	set_item_color(*p);
	if(*p) {
		text(p->name());
		caret.x = text_next.x + 4;
		auto p = (item*)value;
		fore = colors::gray;
		text(p->description());
	} else
		text("-");
	return 0;
}

static const char* levelup_name(int index, long value, const char* format) {
	return getnm((abilityn)value);
}

static const char* levelup_current(int index, long value, const char* format) {
	return str("%1i%%", player->abilities[value]);
}

static const char* levelup_add(int index, long value, const char* format) {
	fore = colors::green;
	if(!levelup_skills[value])
		return 0;
	return str("+%1i%%", levelup_skills[value]);
}

static drawcolumn backpack_columns[] = {
	{inventory_item, 352, 0},
	{inventory_item_weight, 30, AlignCenter},
	{}};
static drawcolumn inventory_columns[] = {
	{inventory_wear_name, 72, 0},
	{inventory_item, 280, 0},
	{inventory_item_weight, 30, AlignCenter},
	{}};

item* choose_inventory() {
	pushvalue push(answers::header, getnm(Inventory));
	pushvalue push_columns(last_columns, inventory_columns);
	an.clear();
	for(auto v = MeleeWeapon; v < Backpack; v = (wearn)(v + 1))
		an.add((long)(player->wears + v), getnm(v));
	char footer[260]; stringbuilder sb(footer); sb.clear();
	sb.add(getnm(ItemWearTotal), str_weight(player->totalweight(), "0"));
	return (item*)choose_menu(getnm(Cancel), footer);
}

abilityn choose_levelup_skill(int times) {
	static drawcolumn columns[] = {
		{levelup_name, 140, 0},
		{levelup_current, 32, 0},
		{levelup_add, 32, 0},
		{}};
	pushvalue push(answers::header, getnm(LevelUp));
	pushvalue push_columns(last_columns, columns);
	an.clear();
	for(auto v = Strenght; v <= LastSkill; v = (abilityn)(v + 1)) {
		if(player->basic.abilities[v])
			an.add(v, getnm(v));
	}
	char footer[250]; stringbuilder sb(footer);
	sb.add(getnm(MsgSkillFooter));
	if(times) {
		sb.adds(getnm(MsgMultiplyChoose), times);
		sb.add(".");
	}
	return (abilityn)choose_menu(0, footer, 240);
}

void add_answer_items(short unsigned area_index, short unsigned index, fnvisible filter) {
	for(auto& e : bsdata<itemlay>()) {
		if(e && e.area_index == area_index && e.index == index) {
			if(filter && !filter(&e))
				continue;
			an.add((long)&e, e.name());
		}
	}
}

static bool filter_wear(const void* object) {
	return ((item*)object)->is(last_wear);
}

item* choose_backpack(wearn wear) {
	pushvalue push(answers::header, getnm(wear));
	pushvalue push_columns(last_columns, backpack_columns);
	an.clear();
	last_wear = wear;
	add_answer_items(0xFFFF, player - bsdata<creature>::elements, filter_wear);
	return (item*)choose_menu(getnm(Cancel), 0);
}

item* choose_backpack(const char* header) {
	pushvalue push(answers::header, header);
	pushvalue push_columns(last_columns, backpack_columns);
	an.clear();
	add_answer_items(0xFFFF, player - bsdata<creature>::elements, 0);
	return (item*)choose_menu(getnm(Cancel), 0);
}

item* choose_ground() {
	pushvalue push(answers::header, getnm(PickUp));
	pushvalue push_columns(last_columns, backpack_columns);
	an.clear();
	add_answer_items(current_area, player->index, 0);
	if(!an)
		return 0;
	if(an.elements.count == 1)
		return (item*)an.elements[0].value;
	return (item*)choose_menu(getnm(Cancel), 0);
}

void open_inventory() {
	while(running_scene()) {
		auto p = choose_inventory();
		if(!p)
			break;
		if(*p)
			p->unequip();
		else {
			auto wr = (wearn)(p - player->wears);
			auto pi = choose_backpack(wr);
			if(pi)
				p->setslot(*pi);
		}
		update_player();
	}
}

void open_backpack() {
	pushvalue push(last_item);
	last_item = choose_backpack(getnm(Backpack));
	if(last_item)
		last_item->use(true);
}

void open_drop_item() {
	auto p = choose_backpack(getnm(DropDown));
	if(!p)
		return;
	add_item(current_area, player->index, *p);
	player->actn(PlayerDropItem);
	update_player();
}

void open_ground() {
	pushvalue push(last_item);
	last_item = choose_ground();
	if(!last_item)
		return;
	player->actn(PlayerPickUpItem);
	player->additem(*last_item);
	update_player();
}

void drop_item(short unsigned index, item& v) {
	add_item(current_area, index, v);
}

void drop_item(short unsigned index, itemn v) {
	item it(v); it.create();
	add_item(current_area, index, it);
}

static void apply_decoy(item& e) {
	e.broke(ItemDecoy);
}

static void decoy_items() {
	for(auto& e : bsdata<itemlay>()) {
		if(!e)
			continue;
		auto percent = decoy_chance(e.type);
		if(chance(percent))
			apply_decoy(e);
	}
}

static void pass_minute() {
	update_enchantments(game.minutes);
	all(creature_every_minute);
	while(game.restore_half_turn < game.minutes) {
		game.restore_half_turn += 5;
		apply_temperature();
	}
	while(game.restore_turn < game.minutes) {
		all(creature_every_10_minutes);
		monsters_spawning();
		game.restore_turn += 10;
	}
	while(game.restore_hour < game.minutes) {
		game.restore_hour = (game.restore_hour / Hour + 1) * Hour + xrand(Hour);
		update_need();
	}
	while(game.restore_day_part < game.minutes) {
		all(creature_every_day_part);
		decoy_items();
		game.restore_day_part = (game.restore_day_part / (60 * 4) + 1) * (60 * 4) + xrand(60 * 4);
	}
	while(game.restore_day < game.minutes) {
		auto_activate_features();
		game.restore_day = (game.restore_day / (60 * 24) + 1) * (60 * 24) + xrand(60 * 24);
	}
	while(game.restore_several_days < game.minutes) {
		update_every_serveral_days();
		game.restore_several_days += xrand(60 * 24 * 2, 60 * 24 * 6);
	}
}

static void make_long_rest() {
	if(player->wait_seconds > 25 * 4)
		player->wait_seconds -= 25 * 4;
}

static void pass_time() {
	while(human && human->isunaware()) {
		// Optimize and speed up waiting by human character.
		all(make_long_rest);
		game.minutes += 1;
		pass_minute();
	}
	game.minutes += 1;
	pass_minute();
}

static bool checkalive() {
	if(!human)
		return false;
	if(!human->hits)
		return false;
	return true;
}

static void play_minute() {
	const int moves_per_minute = 5 * 4;
	bool need_continue = true;
	while(need_continue) {
		need_continue = true;
		for(auto i = 0; i < moves_per_minute; i++) {
			bsdata<creature>::shrink();
			update_los();
			all_next(make_move);
			if(!checkalive() || !running_scene()) {
				need_continue = false;
				break;
			}
		}
		pass_time();
		check_road_encounter();
	}
}

static void choose_target_creatures(int range, fncondition proc) {
	pushvalue push(player);
	pushvalue push_opponent(opponent);
	opponent = player;
	for(auto p : parcipants) {
		if(p == opponent)
			continue;
		if(area_range(opponent->index, p->index) > range)
			continue;
		player = p;
		if(proc && !proc())
			continue;
		targets.add(p);
	}
}

static void choose_target_features(short unsigned center, fncondition proc) {
	for(auto d : all_around) {
		auto i1 = to(center, d);
		if(i1 == 0xFFFF)
			continue;
		if(!area->features[i1])
			continue;
		if(proc && !proc())
			continue;
		targets.add(area->features + i1);
	}
}

static void choose_action_targets(variantn target, fncondition filter) {
	targets.clear();
	switch(target) {
	case Tile: break;
	case Item: break;
	case Monster: choose_target_creatures(1, filter); break;
	case Feature: choose_target_features(player->index, filter); break;
	default: break;
	}
}

static void apply_targets(variantn target, void* object, fnevent effect) {
	if(!effect)
		return;
	pushvalue push_player(player), push_opponent(opponent);
	pushvalue push_index(last_index);
	switch(target) {
	case Monster:
		opponent = player;
		player = (creature*)object;
		effect();
		break;
	case Feature:
		last_index = p2i((unsigned char*)object);
		effect();
		break;
	default:
		break;
	}
}

static int compare_actions(const void* v1, const void* v2) {
	auto p1 = *((actioni**)v1);
	auto p2 = *((actioni**)v2);
	return p1->hotkey - p2->hotkey;
}

void ready_skills() {
	actions.clear();
	for(auto& e : bsdata<actioni>()) {
		choose_action_targets(e.target, e.filter);
		if(!targets)
			continue;
		actions.add(&e);
	}
	if(player->ishuman())
		actions.sort(compare_actions);
}

static int get_penalty(variantn target, void* object, formulan formula) {
	if(!formula)
		return 0;
	switch(target) {
	case Monster: return ((creature*)object)->get(formula);
	default: return 0;
	}
}

bool actioni::apply(bool run) const {
	choose_action_targets(target, filter);
	if(!targets || !success)
		return false;
	if(run) {
		auto chance_success = player->get(check);
		auto object = targets.random();
		if(d100() < chance_success)
			apply_targets(target, object, success);
		else
			apply_targets(target, object, fail);
	}
	return true;
}

static void play_game() {
	while(checkalive() && running_scene())
		play_minute();
}

void end_game() {
}

static void put_item(short unsigned i, itemn v) {
	item it(v); it.create(20);
	it.identified = 1;
	add_item(current_area, i, it);
}

static void game_string(stringbuilder& sb, const char* id) {
	if(stringvar_identifier(sb, id))
		return;
	if(stringparam_identifier(sb, id))
		return;
	sb.add(id);
}

static void initialize_strings() {
	metrics::font = gres(FontT);
	metrics::h1 = gres(Font1);
	metrics::h2 = gres(Font2);
	metrics::h3 = gres(Font3);
	stringbuilder::custom = game_string;
}

#ifdef _DEBUG
void main_util();
#endif

void write_locale(const char* url);

static bool test_array() {
	adat<abilityn, 8> source = {Strenght, Dexterity, Wits};
	return source.count == 3
		&& source[0] == Strenght
		&& source[1] == Dexterity
		&& source[2] == Wits;
}

static void test_player() {
	create_creature(apos(4, 3), Human);
	add_equipment(Spear);
	add_equipment(LeatherArmor);
	add_equipment(LeatherBoots);
	add_equipment(ShortBow);
	item i2 = BluePotion; i2.setpower(Hits); i2.identified = 1;
	player->additem(i2);
	item i3 = RedRod; i3.setpower(); i3.identified = 1;
	player->additem(i3);
	player->update();
	human = player;
	player->experience += 950;
}

int main(int argc, char* argv[]) {
	initialize_strings();
#ifdef _DEBUG
	main_util();
	if(!test_array())
		return -1;
#endif
	// xrand_origin_seed = srand_time();
	xrand_origin_seed = 1795808268;
	xrand_seed = xrand_origin_seed;
	initialize_gui();
	area_generate(Village, 0);
	test_player();
	next_scene(play_game);
	start_scene();
	return 0;
}

#ifndef __GNUC__
int _stdcall WinMain(void* ci, void* pi, char* cmd, int sw) {
	return main(0, 0);
}
#endif // _DEBUG