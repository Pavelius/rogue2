#include "action.h"
#include "area.h"
#include "bsdata.h"
#include "creature.h"
#include "creaturea.h"
#include "game.h"
#include "pushvalue.h"
#include "rand.h"
#include "stringbuilder.h"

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

static void choose_action_targets(variantn target, fnvisible filter) {
	targets.clear();
	switch(target) {
	case Tile: break;
	case Item: choose_target_items(filter); break;
	case Monster: choose_target_creatures(1, filter); break;
	case Feature: choose_target_features(player->index, filter); break;
	default: break;
	}
}

static void apply_targets(variantn target, void* object, fnevent effect) {
	if(!effect)
		return;
	pushvalue push_item(last_item);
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
	case Item:
		last_item = (item*)object;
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

bool ready_skills() {
	actions.clear();
	for(auto& e : bsdata<actioni>()) {
		if(!player->istrain(formulas[e.check].ability))
			continue;
		if(e.flags.is(HumanOnly) && !player->ishuman())
			continue;
		if(e.flags.is(NpcOnly) && player->ishuman())
			continue;
		if(e.condition && !e.condition(player))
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

void actioni::apply() const {
	if(!allow())
		return;
	auto object = targets.random();
	auto chance_success = player->get(check) - get_penalty(target, object, penalty);
	if(d100() < chance_success)
		apply_targets(target, object, success);
	else
		apply_targets(target, object, fail);
}

const char* actioni::name() const {
	return getnm(index);
}