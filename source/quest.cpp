#include "area.h"
#include "bsdata.h"
#include "collectiona.h"
#include "creature.h"
#include "game.h"
#include "quest.h"
#include "rand.h"
#include "slice.h"

BSDATAC(job, 200)
BSDATAC(historyi, 1024 * 4)

namespace {
struct questi {
	questn			id; // Quest `id` for simple input
	monstern		owner; // Possible quest giver.
	short unsigned	counter, range; // Start counter of problem and possible counter range.
	short unsigned	reward; // This is a basic value of coins rewarded for this job.
	itemn			item;
	questfc			flags;
};
}
static questi quests[] = {
	{SmithNeedSupply, DwarfSmith, 20, 0, 1000},
	{SmithNeedWeapon, DwarfSmith, 10, 5, 3000},
	{JewellerNeedStones, DwarfJeweller, 5, 5, 1500},
	{ShopKeeperNeedMeet, Trader, 10, 10, 1000, Meat},
};

void job::clear() {
	memset(this, 0, sizeof(*this));
	owner = 0xFFFF;
	ally = 0xFFFF;
	enemy = 0xFFFF;
	site = 0xFFFF;
}

job* find_job(short unsigned owner) {
	for(auto& e : bsdata<job>()) {
		if(e && e.owner == owner)
			return &e;
	}
	return 0;
}

static questi* find_creature_quest(short unsigned owner) {
	auto p = bsdata<creature>::ptr(owner);
	collectiona source;
	for(auto& e : quests) {
		if(e.owner && !p->is(e.owner))
			continue;
		source.add(&e);
	}
	return (questi*)source.random();
}

static job* create_job(questn type, short unsigned owner) {
	auto p = bsdata<job>::addz();
	if(!p)
		return p;
	auto& e = quests[type];
	p->clear();
	p->type = type;
	p->owner = owner;
	p->counter = e.counter;
	p->deadline = game.minutes + xrand(4, 8) * Day;
	if(e.range)
		p->counter += xrand() % e.range;
	p->reward = e.reward * p->counter / e.counter;
	p->flags = e.flags;
	p->item = e.item;
	return p;
}

static job* create_job(short unsigned owner) {
	auto pq = find_creature_quest(owner);
	if(!pq)
		return 0;
	return create_job(pq->id, owner);
}

job* find_create_job(short unsigned owner) {
	auto p = find_job(owner);
	if(p)
		return p;
	return create_job(owner);
}

bool job::pass(short unsigned pretender, bool run) {
	if(item) {
		auto have = area_count(0xFFFF, pretender, item);
		if(have < counter)
			return false;
	} else {
		if(passed < counter)
			return false;
	}
	if(run) {
		auto p = bsdata<creature>::ptr(pretender);
		if(item)
			area_use(0xFFFF, pretender, item, counter);
		p->money += reward;
		p->experience += reward;
	}
	return true;
}

void add_history(questn type, historyn state, unsigned short owner, unsigned short character) {
	auto p = bsdata<historyi>::add();
	if(!p)
		return;
	p->type = type;
	p->state = state;
	p->date = game.minutes;
	p->character = character;
	p->owner = owner;
	if(p->character != 0xFFFF)
		p->character_name = bsdata<creature>::ptr(p->character)->custom_name;
	else
		p->character_name = NoName;
	if(p->owner != 0xFFFF)
		p->owner_name = bsdata<creature>::ptr(p->owner)->custom_name;
	else
		p->owner_name = NoName;
}