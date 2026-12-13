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

namespace {
struct gender_change_string {
	const char*	female;
	const char*	male;
};
static gender_change_string player_gender[] = {
	{"госпожа", "господин"},
	{"женщина", "мужчина"},
	{"стерва", "ублюдок"},
	{"миледи", "милорд"},
	{"леди", "лорд"},
	{"такая", "такой"},
	{"она", "он"},
	{"шла", "шел"},
	{"нее", "него"},
	{"ась", "ся"},
	{"ая", "ый"},
	{"ей", "ему"},
	{"ла", ""},
	{"ее", "его"},
	{"а", ""},
};
}

static void print_time(stringbuilder& sb, messagen id, int value) {
	if(value)
		sb.adds("%1i %2", value, getnm(id));
}

static void print_time(stringbuilder& sb) {
	sb.add("%1.2i:%2.2i", get_hour(), get_minute());
}

static void player_name(stringbuilder& sb) {
	sb.add(player->name());
}

static void item_name(stringbuilder& sb) {
	sb.add(last_item->namefull());
}

static void item_short_name(stringbuilder& sb) {
	sb.add(last_item->name());
}

static void heroes_count(stringbuilder& sb) {
	sb.add("%1i", get_heroes_count());
}

static void addv(stringbuilder& sb, const char* header, int value) {
	sb.addn("%1: %2i", header, value);
}

static void addv(stringbuilder& sb, abilityn id) {
	addv(sb, getnm(id), player->abilities[id]);
}

bool gender_identifier(stringbuilder& sb, const char* id) {
	for(auto& e : player_gender) {
		if(!equal(e.female, id))
			continue;
		if(player->isfemale())
			sb.add(e.female);
		else
			sb.add(e.male);
		return true;
	}
	return false;
}

BSDATA(stringvari) = {
	{ "Item", item_name },
	{ "ItemSN", item_short_name },
	{ "HeroesCount", heroes_count },
	{ "Player", player_name },
	{ "Time", print_time },
};
BSDATAF(stringvari)