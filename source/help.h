#pragma once

typedef bool(*fncondition)();

struct helpi {
	helpn		index;
	fncondition	allow;
};
extern helpi help_data[LastHelp + 1];