#pragma once

#include "collectiona.h"

enum actionn : unsigned char;
enum formulan : unsigned char;
enum variantn : unsigned char;

typedef bool(*fnvisible)(const void* object);
typedef void(*fnevent)();

struct actioni {
	char		hotkey; // Hot key of keyboard input
	variantn	target; // Type of target. Distance to target is always 1. Always is one target.
	formulan	check; // Make roll with this formula to success.
	fnvisible	condition, filter; // For each target make a test.
	fnevent		success, fail; // If success or fail result.
	const char*	name() const;
	actionn index() const;
	bool apply(bool run) const;
};

extern collectionv<actioni> actions;