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

#include "answers.h"
#include "area.h"
#include "bsdata.h"
#include "collection.h"
#include "creature.h"
#include "creaturea.h"
#include "draw.h"
#include "draw_column.h"
#include "enchant.h"
#include "game.h"
#include "generate.h"
#include "itemlay.h"
#include "indexa.h"
#include "print.h"
#include "pushvalue.h"
#include "quest.h"
#include "rand.h"
#include "stringbuilder.h"
#include "stringvar.h"
#include "stringset.h"
#include "timer.h"
#include "variant.h"
#include "world.h"

BSDATAC(areai, 512)
BSDATAC(creature, 1024)
BSDATAC(enchanti, 512)
BSDATAC(itemlay, 8192)
BSDATAC(sitei, 2048)

collectionv<actioni> actions;

gamei game;

static wearn last_wear;
static short unsigned enter_world_index;
static short unsigned enter_area_start;
static short unsigned enter_travel_hours;
static unsigned char enter_world_level;

static landscapen last_area_landscape;

int get_hour() {
	return (game.minutes / 60) % 24;
}

int get_minute() {
	return game.minutes % 60;
}

bool is_night() {
	auto m = game.minutes % (24 * 60);
	return m < 5 * 60;
}

bool is_darktime() {
	auto m = game.minutes % (24 * 60);
	return m < 6 * 60 || m >= 21 * 60;
}

static unsigned char gradient_slice(unsigned char r1, unsigned char r2, int value, int maximum) {
	if(!maximum)
		return 0;
	return (r1 * (maximum - value) + r2 * value) / maximum;
}

unsigned char get_night_filter() {
	if(!is_overland(area->type))
		return 0;
	auto m = game.minutes % (24 * 60);
	if(m < 5 * 60)
		return 128;
	else if(m < 7 * 60)
		return gradient_slice(128, 0, m - 5 * 60, 2 * 60);
	else if(m < 20 * 60)
		return 0;
	else if(m < 22 * 60)
		return gradient_slice(0, 128, m - 20 * 60, 2 * 60);
	return 128;
}

areai* find_area(short unsigned index, unsigned char level) {
	for(auto& e : bsdata<areai>()) {
		if(e.index == index && e.level == level)
			return &e;
	}
	return 0;
}

static void place_hidden_npc(short unsigned index) {
	auto p = find_hidden_creature();
	if(p)
		p->setindex(area_free(index, is_free_no_creature));
}

static void all(fnevent proc) {
	pushvalue<player> push;
	update_creatures();
	for(auto p : creatures) {
		player = p;
		proc();
	}
}

static void all_next(fnevent proc) {
	pushvalue<player> push;
	update_creatures();
	for(auto p : creatures) {
		player = p;
		proc();
		if(!running_scene())
			break;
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

static int encounter_count(int level) {
	if(!area->level || level <= area->level)
		return xrand(2, 4);
	else if(level == area->level + 1)
		return xrand(1, 2);
	else
		return 1;
}

static void random_monster(apos center, monstern type, bool enemy) {
	for(auto i = encounter_count(get_encounter_level(type)); i > 0; i--) {
		auto female = get_female(type);
		if(female && chance(40))
			create_monster(center, female, enemy);
		else
			create_monster(center, type, enemy);
	}
}

static void random_encounter(apos center, monstern type, bool enemy) {
	switch(type) {
	case RandomNPC:
		if(area_have_npc(center, 3))
			return; // If any other npc present
		place_hidden_npc(center);
		break;
	case RandomFamily:
		if(!area_have_monsters(center, 3)) { // If any monster present - not spawn
			create_monster(center, PeasantMale, false);
			if(chance(60)) {
				create_monster(center, PeasantFemale, false);
				if(chance(30)) {
					for(auto i = xrand(1, 3); i > 0; i--)
						create_monster(center, RandomChild, false);
				}
			}
		}
		break;
	default:
		if(!area_have_monsters(center, 3)) { // If any monster present - not spawn
			type = random(type);
			auto tought = get_tough(type);
			auto leader = get_leader(type);
			random_monster(center, type, enemy);
			if(tought && area->level >= get_encounter_level(tought))
				random_monster(center, tought, enemy);
			if(leader && area->level >= get_encounter_level(leader))
				create_monster(center, leader, enemy);
		}
		break;
	}
}

static void check_monster_encounters(bool when_area_enter) {
	pushvalue<player> push;
	for(auto& e : bsdata<sitei>()) {
		if(!e.ispresent())
			continue;
		if(e.killed)
			continue; // Fresh body is here
		auto center = e.center();
		auto range = area_range(human->index, center);
		if(when_area_enter) {
			if(range > locale_remove_range - 2)
				continue;
		} else {
			if(range != locale_remove_range - 2)
				continue;
		}
		if(e.is(EncounterNPC))
			random_encounter(center, RandomNPC, false);
		auto monster = random_encounter(e.type);
		if(monster)
			random_encounter(center, monster, e.is(HostileEncounter));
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
	return match_sight(i2s(human->index), i2s(v), human->sight);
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
	check_monster_encounters(false);
}

void sitei::update() {
	if(owner != 0xFFFF)
		find_create_job(owner);
}

static void update_all_sites() {
	for(auto& e : bsdata<sitei>()) {
		if(e.refresh < game.minutes) {
			e.update();
			e.wait();
		}
		if(e.killed && chance(50))
			e.killed--; // Remove bodies.
	}
}

static void regrow_herbs() {
	for(short unsigned i = 0; i < mps * mps; i++) {
		switch(area->features[i]) {
		case HerbsEmpty:
			area->features[i] = HerbsFew;
			break;
		case HerbsFew:
			area->features[i] = HerbsMany;
			break;
		case HerbsMany:
			if(chance(70))
				area->features[i] = HerbsEmpty;
			break;
		default:
			break;
		}
	}
}

void update_every_serveral_days() {
	regrow_herbs();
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
	if(!area->is(Cold))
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
		text(p->namefull());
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
	auto current = player->abilities[value];
	switch(value) {
	case Hits:
		current = player->basic.abilities[value];
		current += player->get(BaseHitPoints);
		current += player->get(AdditionalHitPoints);
		break;
	case Mana:
		current = player->basic.abilities[value];
		current += player->get(BaseManaPoints);
		current += player->get(AdditionalManaPoints);
		break;
	default:
		break;
	}
	return str("%1i%%", current);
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
	pushvalue<answers::header> push(getnm(Inventory));
	pushvalue<last_columns> push_columns(inventory_columns);
	for(auto v = MeleeWeapon; v < Backpack; v = (wearn)(v + 1))
		an.add((long)(player->wears + v), getnm(v));
	char footer[260]; stringbuilder sb(footer); sb.clear();
	sb.add(getnm(ItemWearTotal), str_weight(player->totalweight(), "0"));
	return (item*)choose_menu(getnm(Cancel), footer);
}

void cast_last_spell() {
	auto spell = game.last.spell;
	if(!player->known.is(spell))
		return;
	player->cast(spell, get_mana(spell), get_action_cost(spell), true);
}

void cast_spell() {
	pushvalue<answers::header> push(getnm(ChooseFavorSpell));
	for(auto i = FirstSpell; i <= LastSpell; i = (effectn)(i + 1)) {
		if(player->known.is(i))
			an.add(i, getnm(i));
	}
	auto result = choose_menu(getnm(Cancel), 0, 200, -1, true, -1);
	if(result == -1)
		return;
	game.last.spell = (effectn)result;
	cast_last_spell();
}

abilityn choose_levelup_skill(int times) {
	static drawcolumn columns[] = {
		{levelup_name, 140, 0},
		{levelup_current, 32, 0},
		{levelup_add, 32, 0},
		{}};
	pushvalue<answers::header> push(getnm(LevelUp));
	pushvalue<last_columns> push_columns(columns);
	an.add(WeaponSkill, getnm(WeaponSkill));
	an.add(BalisticSkill, getnm(BalisticSkill));
	an.add(Hits, getnm(Hits));
	an.add(Mana, getnm(Mana));
	for(auto v = FirstSkill; v <= LastSkill; v = (abilityn)(v + 1)) {
		if(player->basic.abilities[v])
			an.add(v, getnm(v));
	}
	char footer[250]; stringbuilder sb(footer);
	sb.add(getnm(MsgSkillFooter));
	if(times) {
		sb.adds(getnm(MsgMultiplyChoose), times);
		sb.add(".");
	}
	update_player_full_hits();
	return (abilityn)choose_menu(0, footer, 240);
}

void add_answer_items(short unsigned area_index, short unsigned index, fnvisible filter) {
	for(auto& e : bsdata<itemlay>()) {
		if(e && e.area_index == area_index && e.index == index) {
			if(filter && !filter(&e))
				continue;
			an.add((long)&e, e.namefull());
		}
	}
}

static bool filter_wear(const void* object) {
	return ((item*)object)->is(last_wear);
}

item* choose_backpack(wearn wear) {
	pushvalue<answers::header> push(getnm(wear));
	pushvalue<last_columns> push_columns(backpack_columns);
	last_wear = wear;
	add_answer_items(0xFFFF, player - bsdata<creature>::elements, filter_wear);
	return (item*)choose_menu(getnm(Cancel), 0);
}

static item* choose_backpack(const char* header) {
	pushvalue<answers::header> push(header);
	pushvalue<last_columns> push_columns(backpack_columns);
	add_answer_items(0xFFFF, player - bsdata<creature>::elements, 0);
	return (item*)choose_menu(getnm(Cancel), 0);
}

item* choose_ground() {
	pushvalue<answers::header> push(getnm(PickUp));
	pushvalue<last_columns> push_columns(backpack_columns);
	add_answer_items(current_area, player->index, 0);
	if(!an)
		return 0;
	item* result = 0;
	if(an.elements.count == 1)
		result = (item*)an.elements[0].value;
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
	auto pi = choose_backpack(getnm(Backpack));
	if(pi)
		pi->use(true);
}

void answer(long param, speechn v, ...) {
	XVA_FORMAT(v);
	char temp[512]; stringbuilder sb(temp);
	sb.add("\"");
	sb.addv(getnm(speechn(v * 3 + xrand() % 3)), format_param);
	sb.add("\"");
	an.addv(param, temp, 0);
}

static bool confirm_buy(item& it) {
	if(!player)
		return true;
	auto shop = player->getsite();
	if(!shop)
		return true;
	auto owner = shop->getowner();
	if(!owner)
		return true;
	auto total = it.price() * player->buyprice(owner->get(Haggling)) / 100;
	if(!total)
		return true;
	console_clear();
	owner->say(getnm(ConfirmBuy), it.name(), total);
	answer(0, SayRefuseBuy);
	if(player->money >= total)
		answer(1, SayConfirmBuy);
	auto r = choose_answers();
	if(r == 1) {
		player->money -= total;
		owner->money += total;
		player->additem(it);
		update_player();
	}
	return false;
}

static bool confirm_sell(item& it) {
	if(!player)
		return true;
	auto shop = player->getsite();
	if(!shop || !shop->is(TradeGoods))
		return true;
	auto owner = shop->getowner();
	if(!owner)
		return true;
	auto goods = sites[shop->type].items;
	if(!it.is(goods)) {
		owner->say(SayDontTrash);
		return false;
	}
	auto total = it.price() * player->sellprice(owner->get(Haggling)) / 100;
	if(!total)
		return true;
	console_clear();
	//owner->say(getnm(ConfirmSell), it.name(), total);
	//answer(0, SayRefuseSell);
	//if(owner->money >= total)
	//	answer(1, SayConfirmSell);
	return false;
}

void open_drop_item() {
	auto pi = choose_backpack(getnm(DropDown));
	if(!pi)
		return;
	if(!confirm_sell(*pi))
		return;
	player->act(' ', getnm(PlayerDropItem), pi->name());
	add_item(current_area, player->index, *pi);
	update_player();
}

void open_ground() {
	auto pi = choose_ground();
	if(!pi)
		return;
	if(!confirm_buy(*pi))
		return;
	player->act(' ', getnm(PlayerPickUpItem), pi->name());
	player->additem(*pi);
	update_player();
}

void drop_item(short unsigned index, item& v) {
	add_item(current_area, index, v);
}

void drop_item(short unsigned index, itemn v) {
	item it(random(v)); it.create();
	add_item(current_area, index, it);
}

void drop_item(short unsigned index, itemn v, int count) {
	item it(random(v), count); it.create();
	add_item(current_area, index, it);
}

static void apply_decoy(item& e) {
}

static void decoy_items() {
	for(auto& e : bsdata<itemlay>()) {
		if(!e)
			continue;
		auto percent = decoy_chance(e.type);
		if(!percent)
			continue;
		if(e.area_index == 0xFFFF) {
			// Owner in additional check Food Reservation skill
			auto owner = bsdata<creature>::elements + e.index;
			if(owner->roll(ChancePreserveFood))
				continue;
		}
		if(chance(percent))
			e.consume(ItemDecoy);
	}
}

static void pass_minute() {
	update_enchantments(game.minutes);
	all(creature_every_minute);
	while(game.restore_half_turn < game.minutes) {
		game.restore_half_turn += 5;
		apply_temperature();
		all(creature_every_5_minutes);
	}
	while(game.restore_turn < game.minutes) {
		game.restore_turn += 10;
		all(creature_every_10_minutes);
	}
	while(game.restore_half_hour < game.minutes) {
		game.restore_half_hour += Hour / 30;
	}
	while(game.restore_hour < game.minutes) {
		game.restore_hour += Hour;
		update_all_sites();
		all(creature_every_hour);
	}
	while(game.restore_day_part < game.minutes) {
		game.restore_day_part = (game.restore_day_part / (60 * 4) + 1) * (60 * 4) + xrand(60 * 4);
		all(creature_every_day_part);
		decoy_items();
	}
	while(game.restore_day < game.minutes) {
		game.restore_day += 60 * 24;
		auto_activate_features();
	}
	while(game.restore_several_days < game.minutes) {
		game.restore_several_days += xrand(60 * 24 * 2, 60 * 24 * 6);
		update_every_serveral_days();
	}
}

static void make_long_rest() {
	if(player->isunaware())
		player->wait_refresh -= moves_per_minute * refresh_per_move;
}

static void pass_time() {
	while(human && human->isunaware()) {
		all(make_long_rest); // Optimize and speed up waiting by human character.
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

static void area_generate(short unsigned world_index, unsigned char level) {
	auto landscape = Plains;
	if(level == 0) {
		landscape = world_tiles[world_index];
		if(landscape == NoLandscape) {
			auto pn = find_location(world_index, 1);
			if(pn) {
				if(pn->index == world_index)
					landscape = pn->ground;
				else
					landscape = pn->around;
			}
			world_tiles[world_index] = landscape;
		}
	} else {
		landscape = (level==1) ? random(RandomDungeon) : last_area_landscape;
		auto pn = find_location(world_index);
		if(pn) {
			if(level==1 || chance(30))
				landscape = pn->below;
		}
	}
	area_generate(landscape, world_index, level);
}

static void remove_all_locals() {
	update_creatures();
	for(auto& e : bsdata<creature>()) {
		if(e && e.is(Local))
			e.clear();
	}
	bsdata<creature>::shrinkall();
}

static void pass_travel_time() {
	if(!enter_travel_hours)
		return;
	auto percent = (get_overland_move_cost(last_area_landscape) + get_overland_move_cost(area->type)) / 2;
	auto rounds = 60 * enter_travel_hours * 100 * 6 * percent / 100;
	auto good_effect = false;
	auto bad_effect = false;
	if(player->roll(ChanceRideSafe))
		good_effect = player->roll(ChanceRideGood);
	else {
		// Fail riding getting lost
		rounds += rounds * xrand(20, 50) / 100;
		bad_effect = !player->roll(ChanceRideSafe);
	}
	auto wait_minutes = rounds / (100 * 6);
	print(getnm(PassedTravelTime), wait_minutes / 60);
	player->wait(rounds);
	if(good_effect) {
		// Hunting for prey
		if(player->istrain(Hunting) && player->roll(Hunting)) {
			player->act(PlayerFindSomeGame);
			player->additem(Meat, 1);
		}
		// Search herbs
		if(player->istrain(Herbalism) && player->roll(Herbalism)) {
			player->act(PlayerFindHerb);
			player->additem(RandomHerbCommon);
		}
	}
	if(bad_effect) {
		// You can catch desease. Maybe depend on weater (Rain, Snowfall) or landscape (Swamp).
		if(!player->roll(Survival) && !player->resist(DiseaseResist))
			illness_attack(player, 1, true);
	}
}

void game_continue() {
	while(checkalive() && running_scene())
		play_minute();
}

static short unsigned get_area_index(short unsigned index) {
	switch(index) {
	case IndexStairsUp: return area_find(StairsUp);
	case IndexStairsDown: return area_find(StairsDown);
	default: return index;
	}
}

static void join_followers(short unsigned boss_id, short unsigned index) {
	for(auto& e : bsdata<creature>()) {
		if(e && e.boss_id == boss_id) {
			need_update_creatures = true; // Rebuild cashed values, because companion can be from outside area.
			e.setindex(area_free(index, is_free_no_creature));
		}
	}
}

static void continue_enter_scene() {
	remove_all_locals();
	area = find_area(enter_world_index, enter_world_level);
	if(!area)
		area_generate(enter_world_index, enter_world_level);
	if(!area)
		return;
	current_area = getbsi(area);
	enter_area_start = area_free(get_area_index(enter_area_start), is_free_no_creature);
	if(enter_area_start == Blocked)
		return;
	player = human;
	player->setindex(enter_area_start);
	join_followers(getbsi(player), player->index);
	need_update_creatures = true;
	need_update_items = true;
	pass_travel_time();
	check_monster_encounters(true);
	next_scene(game_continue);
}

static void end_game() {
	// TODO: End game screen
}

void end_game(messagen id) {
	game.end = id;
	next_scene(end_game);
}

void area_enter(short unsigned index, unsigned char level, short unsigned start, short unsigned travel_hours) {
	// game_autosave();
	enter_world_index = index;
	enter_world_level = level;
	enter_area_start = start;
	enter_travel_hours = travel_hours;
	last_area_landscape = area ? area->type : Plains;
	next_scene(continue_enter_scene);
}

void player_move_world(directionn d) {
	auto i = to(game.world_index, d);
	if(i == Blocked)
		return;
	auto t = world_tiles[i];
	if(t == Peaks)
		return;
	game.world_index = i;
	player->look(d);
	player->wait();
}

void update_favor() {
	// Determine default spell
	for(auto i = FirstSpell; i <= LastSpell; i = (effectn)(i + 1)) {
		if(player->known.is(i)) {
			game.last.spell = i;
			break;
		}
	}
}

static void game_clear() {
	memset(&game, 0, sizeof(game));
	memset(world_tiles, NoLandscape, sizeof(world_tiles));
}

static void game_create() {
	politic_create();
	area_generate(game.start_area, 0);
}

static void put_item(short unsigned i, itemn v) {
	item it(v); it.create(20);
	it.identified = 1;
	add_item(current_area, i, it);
}

static void game_string(stringbuilder& sb, const char* id) {
	if(gender_identifier(sb, id))
		return;
	if(stringvar_identifier(sb, id))
		return;
	if(stringset_identifier(sb, id))
		return;
	sb.add(id);
}

static void initialize_strings() {
	metrics::font = gres(FontT);
	metrics::h1 = gres(Font3);
	metrics::h2 = gres(Font2);
	metrics::h3 = gres(Font1);
	stringbuilder::custom = game_string;
}

static item create(itemn type, variant power) {
	item m(type);
	m.loot();
	m.setpower(power);
	m.identified = 1;
	return m;
}

static item create(itemn type) {
	item m(type);
	m.loot();
	m.setpower();
	m.identified = 1;
	return m;
}

static void test_player() {
	create_creature(Human, Cleric, 1);
	player->additem(RedRod);
	player->additem(PickAxe);
	player->additem(Meat, 20);
	player->additem(Torch);
	player->additem(KeyChest);
	update_player();
	human = player;
	player->experience += 950;
	player->money += 2000;
	game.minutes += 10 * 60;
	game.world_index = m2i(3, 4);
}

static void start_game() {
	game_clear();
	game_create();
	test_player();
	update_favor();
	area_enter(game.start_area, 0, bsdata<sitei>::elements[0].center(), 0); // area_index m2i(mps / 2, mps - 1));
}

static void continue_existing_game() {
	game_autoload();
	next_scene(game_continue);
}

static void quit_game_scene() {
	// Must be empty
}

static void quit_game() {
	next_scene(quit_game_scene);
}

static void before_quit_game() {
	if(player && area)
		game_autosave();
}

static void main_menu_scene() {
	an.add((long)start_game, getnm(StartNewGame));
	an.add((long)continue_existing_game, getnm(ContinueExistingGame));
	an.add((long)(fnevent)open_manual, getnm(OpenManual));
	an.add((long)quit_game, getnm(QuitGame));
	choose_next_scene();
	if(running_scene())
		next_scene(main_menu_scene);
}

int main(int argc, char* argv[]) {
	initialize_strings();
#ifdef _DEBUG
	main_util();
	if(!pass_all_test())
		return -1;
	xrand_origin_seed = srand_time();
	// xrand_origin_seed = 1799818181;
#else
	xrand_origin_seed = srand_time();
#endif
	xrand_seed = xrand_origin_seed;
	// pbeforequit = before_quit_game;
	initialize_gui();
	next_scene(main_menu_scene);
	start_scene();
	return 0;
}

#ifndef __GNUC__
int _stdcall WinMain(void* ci, void* pi, char* cmd, int sw) {
	return main(0, 0);
}
#endif // _DEBUG