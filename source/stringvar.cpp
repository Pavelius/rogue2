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

const char* stringvar_name;
char stringvar_gender;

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

bool gender_identifier(stringbuilder& sb, const char* id) {
	static const char* source[][4] = {
		{"женщина", "мужчина", "создание", "люди"},
		{"такая", "такой", "такое", "такие"},
		{"она", "он", "оно", "они"},
		{"шла", "шел", "шло", "шли"},
		{"нее", "него", "него", "них"},
		{"ась", "ся", "ось", "ись"},
		{"ая", "ый", "ое", "ые"},
		{"ей", "ему", "ему", "им"},
		{"ла", "ел", "ло", "ли"},
		{"ее", "его", "его", "их"},
		{"а", "", "о", "и"},
	};
	if(equal(id, "Name")) {
		sb.add(stringvar_name);
		return true;
	}
	for(auto& e : source) {
		if(!equal(e[0], id))
			continue;
		sb.add(e[stringvar_gender]);
		return true;
	}
	return false;
}