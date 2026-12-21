/*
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
*/