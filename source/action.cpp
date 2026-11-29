#include "action.h"
#include "bsdata.h"
#include "creature.h"
#include "stringbuilder.h"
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

static void chat_success() {
	if(player->isunaware())
		player->say(SayIamBusy);
	else if(player->is(NothingToSay))
		player->say(SayNothingToSay);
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

actionn actioni::index() const {
	return (actionn)(this - bsdata<actioni>::elements);
}

const char* actioni::name() const {
	return getnm(index());
}

BSDATA(actioni) = {
	{'C', Monster, ChanceGatherInformation, FG(NpcOnly), 0, human_character, npc_see_player, 0},
	{'C', Monster, ChanceGatherInformation, FG(HumanOnly), 0, chat_allow, chat_success, chat_fail},
};
BSDATAF(actioni)