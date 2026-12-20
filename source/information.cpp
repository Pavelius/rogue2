///////////////////////////////////////////////////////////////////////////
//
//  Copyright 2026 by Pavel Chistyakov
//
//  Licensed under the Apache License, Version 2.0 (the "License");
//  you may not use this file except in compliance with the License.
//  You may obtain a copy of the License at
//
//  http ://www.apache.org/licenses/LICENSE-2.0
//
//  Unless required by applicable law or agreed to in writing, software
//  distributed under the License is distributed on an "AS IS" BASIS,
//  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//  See the License for the specific language governing permissions and
//  limitations under the License.

#include "bsdata.h"
#include "creature.h"
#include "game.h"
#include "stringbuilder.h"
#include "stringvar.h"

static void print_time(stringbuilder& sb, messagen id, int value) {
	if(value)
		sb.adds("%1i %2", value, getnm(id));
}

static void print_time(stringbuilder& sb) {
	sb.add("%1.2i:%2.2i", get_hour(), get_minute());
}

static void heroes_count(stringbuilder& sb) {
	sb.add("%1i", get_heroes_count());
}

BSDATA(stringvari) = {
	{"HeroesCount", heroes_count},
	{"Time", print_time},
};
BSDATAF(stringvari)