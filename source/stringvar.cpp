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
#include "stringvar.h"

const char* string_params[4];

static const stringvari* find_var(const char* id) {
	for(auto& e : bsdata<stringvari>()) {
		if(equal(e.id, id))
			return &e;
	}
	return 0;
}

bool stringvar_identifier(stringbuilder& sb, const char* identifier) {
	auto pn = find_var(identifier);
	if(pn) {
		pn->proc(sb);
		return true;
	}
	return false;
}

bool stringparam_identifier(stringbuilder& sb, const char* identifier) {
	if(identifier[0] == 'P' && identifier[1] >= '1' && identifier[1] <= '4' && identifier[2] == 0) {
		sb.add(string_params[identifier[1] - '1']);
		return true;
	}
	return false;
}

bool gender_identifier(stringbuilder& sb, const char* id, bool female) {
	struct mapper {
		const char*	female;
		const char*	male;
	};
	static mapper source[] = {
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
		{"ла", "ел"},
		{"ее", "его"},
		{"а", ""},
	};
	for(auto& e : source) {
		if(!equal(e.female, id))
			continue;
		if(female)
			sb.add(e.female);
		else
			sb.add(e.male);
		return true;
	}
	return false;
}