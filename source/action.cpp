#include "action.h"
#include "area.h"
#include "bsdata.h"
#include "creature.h"
#include "rand.h"
#include "stringbuilder.h"
#include "stringset.h"
#include "variant.h"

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

static void chat_success() {
	static tipn dwarven_smith_tips[] = {TipsArmor, TipsWeapon};
	if(player->isunaware())
		player->say(SayIamBusy);
	else if(player->is(NothingToSay))
		player->say(SayNothingToSay);
	else if(player->type == DwarfSmith)
		speak(maprnd(dwarven_smith_tips));
	else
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

BSDATA(actioni) = {
	{ActionStealCoins, Monster, ChanceStealMoney, 0, 0, pick_pockets_allow, pick_pockets, pick_pockets_fail},
	{ActionRepairWeapon, Feature, ChanceRepairWeapon, 0, near_furnance, 0, weapon_repair},
	{ActionCraftWeapon, Feature, ChanceRepairWeapon, 0, near_furnance, 0, weapon_craft},
	{ActionDonate, Feature, ChanceRepairWeapon, 0, near_altar, 0, weapon_craft},
	{ActionTalk, Monster, ChanceGatherInformation, FG(HumanOnly), 0, chat_allow, chat_success, chat_fail},
	{ActionTalkNpc, Monster, ChanceGatherInformation, FG(NpcOnly), 0, human_character, npc_see_player, 0},
}; static_assert(lenghtof(bsdata<actioni>::elements) == ActionTalkNpc + 1, "Incorect count of actioni elements.");
BSDATAF(actioni)