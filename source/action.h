#pragma once

#include "collectiona.h"

enum actionn : unsigned char;
enum formulan : unsigned char;
enum variantn : unsigned char;

typedef bool(*fncondition)();
typedef void(*fnevent)();

struct actioni {
	char		hotkey; // Hot key of keyboard input
	variantn	target; // Type of target. Distance to target is always 1. Always is one target.
	formulan	check; // Make roll with this formula to success.
	fncondition	filter; // For each target make a test.
	fnevent		success, fail; // If success or fail result.
	formulan	penalty; // If specified is penalty based on target character for roll to success.
	const char*	name() const;
	actionn index() const;
	bool apply(bool run) const;
};

extern collectionv<actioni> actions;