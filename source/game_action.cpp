#include "action.h"
#include "area.h"
#include "bsdata.h"
#include "creature.h"
#include "creaturea.h"
#include "game.h"
#include "pushvalue.h"
#include "rand.h"
#include "stringbuilder.h"

static void consume_tool(itemn type, int chance_degrade = 15) {
	if(chance(chance_degrade)) {
		auto wear = item_data[type].wear;
		if(player->wears[wear])
			player->wears[wear].consume(ItemCrushingOut);
	}
}

static void choose_target_creatures(int range, fnvisible proc) {
	for(auto p : parcipants) {
		if(p == player)
			continue;
		if(area_range(player->index, p->index) > range)
			continue;
		if(proc && !proc(p))
			continue;
		targets.add(p);
	}
}

static void choose_target_items(fnvisible proc) {
	for(auto& e : player->wears) {
		if(!e)
			continue;
		if(proc && !proc(&e))
			continue;
		targets.add(&e);
	}
	if(player->is(Local))
		return; // Optimization: not human characters not have items in backpack
	for(auto p = player->nextitem(0); p; p = player->nextitem(p)) {
		if(proc && !proc(p))
			continue;
		targets.add(p);
	}
}

static void choose_target_features(short unsigned center, fnvisible proc) {
	for(auto d : all_around) {
		auto i1 = to(center, d);
		if(i1 == 0xFFFF)
			continue;
		if(!area->features[i1])
			continue;
		auto p = i2p(i1);
		if(proc && !proc(p))
			continue;
		targets.add(p);
	}
}

static void choose_target_tiles(short unsigned center, fnvisible proc) {
	for(auto d : all_around) {
		auto i1 = to(center, d);
		if(i1 == 0xFFFF)
			continue;
		auto p = i2p(i1);
		if(proc && !proc(p))
			continue;
		targets.add(p);
	}
}

static void choose_target_site(short unsigned site_id, fnvisible proc) {
	if(site_id == Blocked)
		return;
	auto p = bsdata<sitei>::ptr(site_id);
	if(proc && !proc(p))
		return;
	targets.add(p);
}

static void choose_action_targets(variantn target, fnvisible filter) {
	targets.clear();
	switch(target) {
	case Tile: choose_target_tiles(player->index, filter); break;
	case Item: choose_target_items(filter); break;
	case Monster: choose_target_creatures(1, filter); break;
	case Feature: choose_target_features(player->index, filter); break;
	case Site: choose_target_site(player->site_id, filter); break;
	default: break;
	}
}

static void apply_targets(variantn target, void* object, fnevent effect) {
	pushvalue<last_item> push_item;
	pushvalue<player> push_player;
	pushvalue<opponent> push_opponent;
	pushvalue<last_index> push_index;
	pushvalue<site> push_site;
	switch(target) {
	case Monster:
		opponent = player;
		player = (creature*)object;
		opponent->look(area_look(opponent->index, player->index));
		if(effect)
			effect();
		break;
	case Feature:
	case Tile:
		last_index = p2i((unsigned char*)object);
		player->look(area_look(player->index, last_index));
		player->fixact(player->sight);
		if(effect)
			effect();
		break;
	case Item:
		last_item = (item*)object;
		if(effect)
			effect();
		break;
	case Site:
		site = (sitei*)object;
		if(effect)
			effect();
		break;
	default:
		break;
	}
}

/*
static int compare_actions(const void* v1, const void* v2) {
	auto p1 = *((actioni**)v1);
	auto p2 = *((actioni**)v2);
	return p1->hotkey - p2->hotkey;
}
*/

bool actioni::cando() const {
	if(!flags.is(UseUntrained) && !player->istrain(formulas[check].ability))
		return false;
	if(flags.is(ToolRequired)) {
		if(!tool)
			return false;
		if(!player->wears[item_data[tool].wear].is(tool))
			return false;
	}
	if(flags.is(HumanOnly) && !player->ishuman())
		return false;
	if(flags.is(NpcOnly) && player->ishuman())
		return false;
	if(condition && !condition(player))
		return false;
	return true;
}

bool ready_skills() {
	actions.clear();
	if(enemies)
		return false;
	for(auto& e : bsdata<actioni>()) {
		if(!e.cando())
			continue;
		if(!e.allow())
			continue;
		actions.add(&e);
	}
	return actions.operator bool();
}

void use_random_action() {
	if(actions)
		((actioni*)actions.random())->apply();
}

static int get_penalty(variantn target, void* object, formulan formula) {
	if(!formula)
		return 0;
	switch(target) {
	case Monster: return ((creature*)object)->get(formula);
	default: return 0;
	}
}

bool actioni::allow() const {
	if(!success)
		return false;
	choose_action_targets(target, filter);
	return targets.operator bool();
}

void actioni::apply(void* object) const {
	auto chance_success = player->get(check) - get_penalty(target, object, penalty);
	auto roll_success = false;
	if(d100() < chance_success) {
		apply_targets(target, object, success);
		roll_success = true;
	} else
		apply_targets(target, object, fail);
	if(tool) {
		if(!iskickable() || !roll_success)
			consume_tool(tool);
	}
	if(is(LongTimeAction))
		player->spend(xrand(2, 5));
	else
		player->wait();
}

void actioni::apply() const {
	if(!allow())
		return;
	apply(targets.random());
}

bool actioni::iskickable() const {
	if(!tool)
		return false; // Only action with tool is valid
	if(!flags.is(ToolRequired))
		return false; // Tool must be required
	if(target != Tile && target != Feature)
		return false; // Only area target is valid
	return true;
}

const char* actioni::name() const {
	return getnm(index);
}

static bool make_action_by_tool(const actioni& e, short unsigned index, directionn d, bool run) {
	if(!e.iskickable())
		return false;
	if(!e.cando())
		return false;
	auto object = i2p(index);
	if(!e.filter(object))
		return false;
	if(run)
		e.apply(object);
	return true;
}

bool make_action_by_tool(short unsigned index, directionn d, bool run) {
	if(index == Blocked)
		return false;
	for(auto& e : bsdata<actioni>()) {
		if(make_action_by_tool(e, index, d, run))
			return true;
	}
	return false;
}