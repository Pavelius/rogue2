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
	UseUntrained, NpcOnly, HumanOnly
};
enum actionn : unsigned char {
	ActionStealCoins, ActionRepairWeapon, ActionCraftWeapon,
	ActionTalk, ActionTalkNpc,
};

struct actioni {
	actionn				index; // Current action
	variantn			target; // Type of target. Distance to target is always 1. Always is one target.
	formulan			check; // Make roll with this formula to success.
	flagable<1>			flags; // Special flags
	fnvisible			condition, filter; // For each target make a test.
	fnevent				success, fail; // If success or fail result.
	slice<featuren>		features;
	slice<itemn>		items;
	formulan			penalty;
	const char*	name() const;
	void apply() const;
	bool allow() const;
};

extern collectionv<actioni> actions;