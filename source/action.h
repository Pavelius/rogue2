#pragma once

#include "flagable.h"
#include "collectiona.h"

enum itemn: unsigned char;
enum featuren: unsigned char;
enum formulan : unsigned char;
enum variantn : unsigned char;

typedef bool(*fnvisible)(const void* object);
typedef void(*fnevent)();

enum actionf : unsigned char {
	UseUntrained, NpcOnly, HumanOnly, LongTimeAction,
};
enum actionn : unsigned char {
	ActionStealCoins, ActionRepairWeapon, ActionCraftWeapon,
	ActionDonate, ActionGemCutting,
	ActionTalk, ActionTalkNpc,
};

struct actioni {
	actionn			index; // Current action
	variantn		target; // Type of target. Distance to target is always 1. Always is one target.
	formulan		check; // Make roll with this formula to success.
	flagable<1>		flags; // Special `actionf` flags
	fnvisible		condition; // One test for player to do this action
	fnvisible		filter; // For each target (item, monster,tile) make a test.
	fnevent			success, fail; // If success or fail result.
	formulan		penalty; // Fore Monster only. Use this to substract from chance to success.
	const char*	name() const;
	void apply() const;
	bool allow() const;
};

extern collectionv<actioni> actions;