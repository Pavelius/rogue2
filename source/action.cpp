#include "action.h"
#include "bsdata.h"
#include "creature.h"
#include "rand.h"
#include "stringbuilder.h"
#include "stringset.h"
#include "variant.h"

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
	if(chance(30)) {
		player->say(SayCatchTheives);
		player->set(Enemy);
	} else
		player->say(SayThisIsStupid);
}

BSDATA(actioni) = {
	{0, Monster, ChanceGatherInformation, FG(NpcOnly), 0, human_character, npc_see_player, 0},
	{'C', Monster, ChanceGatherInformation, FG(HumanOnly), 0, chat_allow, chat_success, chat_fail},
	{'T', Monster, ChanceStealMoney, 0, 0, pick_pockets_allow, pick_pockets, pick_pockets_fail},
};
BSDATAF(actioni)