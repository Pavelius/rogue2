#include "action.h"
#include "area.h"
#include "bsdata.h"
#include "creature.h"
#include "creaturea.h"
#include "collection.h"
#include "game.h"
#include "generate.h"
#include "quest.h"
#include "rand.h"
#include "stringbuilder.h"
#include "stringset.h"
#include "variant.h"

static unsigned improve_items[5];

static void drop_item(short unsigned index, itemn v) {
	auto chance_blessed = 15;
	auto chance_cursed = 5;
	auto chance_power = 40;
	item it(random(v));
	it.loot();
	it.create(chance_blessed, chance_cursed, chance_power);
	add_item(current_area, index, it);
}

static bool near_furnance(const void* object) {
	return area_nearest(((creature*)object)->index, Furnance, 1) != 0xFFFF;
}

static bool near_altar(const void* object) {
	auto p = (creature*)object;
	return area_nearest(p->index, AltarEvil, 1) != 0xFFFF
		|| area_nearest(p->index, AltarGood, 1) != 0xFFFF
		|| area_nearest(p->index, AltarNeutral, 1) != 0xFFFF;
}

static bool chat_allow(const void* object) {
	return ((creature*)object)->canspeak();
}

static bool quest_allow(const void* object) {
	auto p = (creature*)object;
	return chat_allow(object) && p->isowner();
}

static bool human_character(const void* object) {
	return ((creature*)object)->ishuman();
}

static bool npc_only(const void* object) {
	return !((creature*)object)->ishuman();
}

static void speak(tipn v) {
	auto pn = game_tips + v;
	player->say(pn->names[xrand() % pn->count]);
}

static bool speech_help(helpn type, bool run) {
	collectiona source;
	switch(type) {
	case HelpHeroesCount:
		select_heroes(source);
		if(!source)
			return false;
		if(run)
			player->say(str(getnm(type), source.count));
		break;
	case HelpHeroRecognize:
		select_heroes(source);
		if(!source)
			return false;
		if(run) {
			auto p = (creature*)source.random();
			player->say(str(getnm(type), p->name(), getnm(get_race(p->type)), getnm(p->background)));
		}
		break;
	default:
		return false;
	}
	return true;
}

static bool speech_help() {
	collection source;
	for(auto n = (helpn)0; n <= LastHelp; n = helpn(n + 1)) {
		if(speech_help(n, false))
			source.add(n);
	}
	if(!source)
		return false;
	auto n = (helpn)source.random();
	return speech_help(n, true);
}

static slice<tipn> get_tips(monstern type) {
	static tipn dwarven_smith_tips[] = {TipsArmor, TipsMagicItem, TipsWeapon};
	static tipn beggar_tips[] = {TipsAdventure, TipsRace};
	switch(player->type) {
	case DwarfSmith: return dwarven_smith_tips;
	case Beggar: case BeggarFemale: return beggar_tips;
	default: return {};
	}
}

static bool speak_tips() {
	auto source = get_tips(player->type);
	if(!source)
		return false;
	speak(source.data[xrand() % source.count]);
	return true;
}

static void chat_success() {
	if(player->isunaware()) {
		player->say(SayIamBusy);
		return;
	}
	if(player->is(NothingToSay)) {
		player->say(SayNothingToSay);
		return;
	}
	if(speak_tips())
		return;
	if(chance(40) && speech_help())
		return;
	player->say(SayHello);
}

static void chat_fail() {
	chat_success();
	player->set(NothingToSay);
}

static void npc_see_player() {
	opponent->say(SayHello);
}

static bool pick_pockets_allow(const void* object) {
	return ((creature*)object)->money > 0;
}
static void pick_pockets() {
	opponent->say(SayPickPockets);
	auto steal_coins = xrand(6, 36);
	if(steal_coins > player->money)
		steal_coins = player->money;
	player->money -= steal_coins;
	opponent->money += steal_coins;
}
static void pick_pockets_fail() {
	opponent->say(SayPickPockets);
	if(chance(25)) {
		player->say(SayCatchTheives);
		player->set(Enemy);
	} else
		player->say(SayThisIsStupid);
}

static void weapon_repair() {
}

static void weapon_craft() {
}

static void donate() {
}

static bool is_uncutten_gem(const void* object) {
	auto t = ((item*)object)->type;
	return t >= WhiteGem && t <= RedGem;
}

static unsigned char craft_item(formulan id) {
	unsigned char result = 0;
	if(player->roll(id)) {
		result++;
		if(player->roll(id, -10)) {
			result++;
			if(player->roll(id, -20)) {
				result++;
				if(player->roll(id, -30))
					result++;
			}
		}
	}
	return result;
}

static void gem_cutting() {
	auto type = last_item->type;
	auto count = last_item->count;
	last_item->clear();
	unsigned char results[5] = {};
	for(unsigned char i = 0; i < count; i++)
		results[craft_item(ChanceGemCutting)]++;
	for(unsigned i = 0; i < 5; i++) {
		if(!results[i])
			continue;
		auto result = (itemn)(WhiteGem + (type - WhiteGem + 1) * 5 + i);
		item v(result);
		v.count = results[i];
		player->additem(v);
		player->act(' ', getnm(PlayerCutGems), getnm(result));
		player->experience += 5 * (i + 1) * v.count;
	}
}

static bool is_tree(const void* object) {
	auto t = area->features[p2i(object)];
	return t == Tree || t == TreePalm;
}

static void cut_tree() {
	area->features[last_index] = NoFeature;
	player->experience += 5;
	if(player->roll(ChanceFindLags)) {
		drop_item(last_index, Lag);
		player->experience += 5;
	}
}

static bool is_herb_brush(const void* object) {
	auto v = area->features[p2i(object)];
	return v == HerbsFew || v == HerbsMany;
}

static void gain_herb_pass() {
	area->features[last_index] = HerbsEmpty;
}

static void gain_herb() {
	if(area->features[last_index] == HerbsFew)
		drop_item(last_index, RandomHerbs);
	else {
		drop_item(last_index, RandomHerbs);
		if(chance(60))
			drop_item(last_index, RandomHerbs);
	}
	player->experience += 10;
	gain_herb_pass();
}

static void quest_success() {
	auto p = find_job(getbsi(player));
	auto pretender = getbsi(opponent);
	if(!p)
		player->say(NoQuestForYou);
	else if(p->is(QuestKnown) && p->pass(pretender, true)) {
		auto& e = quests[p->type];
		if(e.success)
			e.success();
		player->say(quest_finish[p->type], p->counter, p->reward);
		mark_history(p->type, p->owner, pretender);
		p->clear();
	} else {
		player->say(quest_intro[p->type], p->counter, p->reward);
		p->flags.set(QuestKnown);
	}
}

static itemn get_ingot(itemn ore) {
	switch(ore) {
	case IronOre: return IronIngot;
	case GoldOre: return GoldIngot;
	case MithralOre: return MithralIngot;
	case AdamantiumOre: return AdamantiumIngot;
	default: return NoItem;
	}
}

static bool is_ore(const void* object) {
	auto p = (item*)object;
	return get_ingot(p->type) != NoItem;
}

static void meld_ore_success() {
	auto type = get_ingot(last_item->type);
	if(!type)
		return;
	item ingot(type, last_item->count);
	last_item->clear();
	player->additem(ingot);
	player->experience += 4 * ingot.getcount();
}

static void meld_ore_fail() {
	auto type = get_ingot(last_item->type);
	if(!type)
		return;
	if(last_item->getcount() <= 1)
		return; // One ore just destroyed
	item ingot(type, last_item->count / 2);
	last_item->clear();
	player->additem(ingot);
	player->experience += 2 * ingot.getcount();
}

static bool is_cave_wall(const void* object) {
	auto i = p2i(object);
	return area->tiles[i] == WallCave;
}

static void mine_cave_success() {
	auto floor = floor_tile();
	area_set(last_index, floor);
	area_correct_tiles();
	if(player->roll(ChanceFindOre)) {
		drop_item(last_index, RandomOre, 1);
		player->experience += 10;
	}
	if(player->roll(ChanceFindGem)) {
		drop_item(last_index, RandomGems, 1);
		player->experience += 10;
	}
	if(player->roll(ChanceFindStones)) {
		drop_item(last_index, Stone, xrand(1, 3));
		player->experience += 5;
	}
	if(player->roll(ChanceFindBoulder)) {
		drop_item(last_index, Boulder, 1);
		player->experience += 5;
	}
}

static void backstab_success() {
}

static void backstab_fail() {
}

static bool search_site_allow(const void* object) {
	auto p = (sitei*)object;
	if(p->flags.is(SiteSearched))
		return false;
	if(!sites[p->type].items)
		return false;
	return true;
}
static void search_site() {
	site->set(SiteSearched);
	player->experience += 50;
	auto type = random(sites[site->type].items);
	player->act(' ', getnm(PlayerFoundItem), getnm(type));
	drop_item(player->index, type);
}
static void search_site_fail() {
	site->set(SiteSearched);
	player->act(PlayerFoundNothing);
}

static bool learn_status_allow(const void* object) {
	auto p = (sitei*)object;
	return p->type == StatueRoom
		&& !p->flags.is(SiteLearned)
		&& game.statues < lenghtof(statue_history);
}
static void learn_statue_text(bool pass_test) {
	player->act(' ', getnm(PlayerLearnStatue));
	if(pass_test) {
		static abilityn effect[] = {History, Mana, Wits, Experience};
		player->major(maprnd(effect), 1, true);
	}
	player->act('\n', "[%1]", statue_history[game.statues++]);
	if(game.statues >= lenghtof(statue_history))
		end_game(WinStatuesHistory);
}
static void learn_statue() {
	site->flags.set(SiteLearned);
	learn_statue_text(true);
	player->experience += 50;
}
static void learn_statue_fail() {
	site->flags.set(SiteLearned);
	learn_statue_text(false);
}

BSDATA(actioni) = {
	{ActionStealCoins, Monster, ChanceStealMoney, {}, 0, pick_pockets_allow, pick_pockets, pick_pockets_fail},
	{ActionRepairWeapon, Feature, ChanceRepairWeapon, {}, near_furnance, 0, weapon_repair},
	{ActionCraftWeapon, Feature, ChanceRepairWeapon, {}, near_furnance, 0, weapon_craft},
	{ActionDonate, Feature, ChanceRepairWeapon, {}, near_altar, 0, weapon_craft},
	{ActionGemCutting, Item, ChanceGemCutting, {LongTimeAction, HumanOnly}, 0, is_uncutten_gem, gem_cutting, gem_cutting},
	{ActionCutWoods, Feature, ChanceCutTree, {LongTimeAction, ToolRequired, UseUntrained}, 0, is_tree, cut_tree, 0, {}, Axe},
	{ActionGainHerbs, Feature, ChanceGainHerb, {}, 0, is_herb_brush, gain_herb, gain_herb_pass},
	{ActionMineCave, Tile, ChanceMineWall, {LongTimeAction, ToolRequired, UseUntrained}, 0, is_cave_wall, mine_cave_success, 0, {}, PickAxe},
	{ActionMeldOre, Item, ChanceMeldOre, {LongTimeAction}, near_furnance, is_ore, meld_ore_success, meld_ore_fail},
	{ActionKillInnocent, Monster, ChanceMeldOre, {}, 0, 0, backstab_success, backstab_fail},
	{ActionTalk, Monster, ChanceGatherInformation, {HumanOnly}, 0, chat_allow, chat_success, chat_fail},
	{ActionQuest, Monster, ChanceGatherInformation, {HumanOnly}, 0, quest_allow, quest_success, quest_success},
	{ActionSearch, Site, ChanceFindItems, {HumanOnly, LongTimeAction}, 0, search_site_allow, search_site, search_site_fail},
	{ActionLearnStatue, Site, ChanceLearnForgottenStory, {HumanOnly, LongTimeAction}, 0, learn_status_allow, learn_statue, learn_statue_fail},
	{ActionTalkNpc, Monster, ChanceGatherInformation, {NpcOnly}, 0, human_character, npc_see_player, 0},
}; BSDATATC(actioni, ActionTalkNpc + 1);
BSDATAF(actioni)