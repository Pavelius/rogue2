#include "action.h"
#include "bsdata.h"
#include "creature.h"
#include "stringbuilder.h"
#include "variant.h"

static bool chat_test() {
	return player->canspeak();
}

static void chat_success() {
	if(player->isunaware())
		player->say(SayIamBusy);
}

static void chat_fail() {
	player->say(SayNothingToSay);
	player->set(NothingToSay);
}

actionn actioni::index() const {
	return (actionn)(this - bsdata<actioni>::elements);
}

const char* actioni::name() const {
	return getnm(index());
}

BSDATA(actioni) = {
	{'C', Monster, ChanceGatherInformation, chat_test, chat_success, chat_fail},
};
BSDATAF(actioni)