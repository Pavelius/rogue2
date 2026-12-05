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

#include "adat.h"
#include "bsdata.h"
#include "creature.h"
#include "math.h"
#include "rand.h"
#include "slice.h"

struct statblock : featable, statable, spellable {
	adat<itemn, 8> items;
	constexpr statblock() : featable(), statable(), items{} {}
	template<typename T, typename... Ts>
	constexpr statblock(T v, Ts... args) : statblock(args...) { set(v); }
	constexpr void set(featn v) { featable::set(v); }
	constexpr void set(spelln v) { spellable::set(v); }
	constexpr void set(abilityn v) { abilities[v]++; }
	constexpr void set(itemn v) { items.add(v); }
};
struct monsteri {
	const char*	id;
	char		level;
	monstern	race;
	short		strenght, dexterity, wits;
	itemn		remains;
	const char*	avatar;
	statblock	stats;
	monstern	minions;
};
struct backgroundi {
	const char*	id;
	char		level; // Add additional levels
	statblock	stats;
};
static monsteri monsters[] = {
	{"Human", 0, Human, 20, 20, 20, BloodyRemains, "human", {Literacy, Religion, Haggling, Woodcutting, Woodcutting}},
	{"Dwarf", 0, Dwarf, 25, 15, 20, BloodyRemains, "dwarf", {Literacy, PoisonResistance, Mining}},
	{"Elf", 0, Elf, 15, 25, 20, BloodyRemains, "gelf", {Literacy, Alertness, Stealth}},
	{"Goblin", 1, Goblin, 10, 30, 10, BloodyRemains, "0", {Dagger, Dodge}},
	{"GoblinFemale", 1, Goblin, 8, 32, 11, BloodyRemains, "0_f", {Female, Dagger, Dodge}},
	{"Ork", 1, Ork, 30, 15, 10, BloodyRemains, "1", {Scimitar, LeatherArmor}},
	{"OrkFemale", 1, Ork, 28, 16, 11, BloodyRemains, "1_f", {Female, Scimitar, LeatherArmor}},
	{"Hobgoblin", 1, Goblin, 15, 25, 10, BloodyRemains, "4", {}},
	{"HobgoblinFemale", 1, Goblin, 15, 25, 10, BloodyRemains, "4_f", {Female}},
	{"Kobold", 1, Kobold, 10, 20, 20, BloodyRemains, "5", {Dagger, ShortBow, BalisticSkill}},
	{"KoboldFemale", 1, Kobold, 10, 20, 20, BloodyRemains, "5_f", {Female, Dagger, ShortBow, BalisticSkill}},
	{"Gnoll", 2, Gnoll, 40, 15, 10, BloodyRemains, "13", {Axe, Armor}},
	{"GnollFemale", 2, Gnoll, 40, 15, 10, BloodyRemains, "13_f", {Female, Axe, Armor}},
	{"Ogre", 3, Ogre, 50, 15, 10, BloodyRemains, "23", {Slam}},
	{"OgreFemale", 3, Ogre, 50, 15, 10, BloodyRemains, "23_f", {Slam, Female}},
	{"Troll", 4, Troll, 55, 15, 10, BloodyRemains, "34", {Claws, Regenerating}},
	{"TrollFemale", 4, Troll, 55, 15, 10, BloodyRemains, "34_f", {Claws, Regenerating, Female}},
	{"Bear", 8, Bear, 50, 20, 4, Meat, "347", {Claws}},
	{"Boar", 4, Boar, 30, 25, 3, Meat, "357", {Slam, Block}},
	{"Wolf", 3, Wolf, 20, 30, 4, BloodyRemains, "113", {Bite, BleedingHit, WeaponSkill}},
	{"Dog", 2, Dog, 20, 30, 4, BloodyRemains, "6", {Bite, WeaponSkill}},
	{"DireBoar", 5, Boar, 45, 25, 3, Meat, "478", {Slam, Block, StunningHit}},
	{"DireWolf", 5, Wolf, 35, 30, 4, BloodyRemains, "91", {Bite, BleedingHit, WeaponSkill, DamageMelee}},
	{"StagBeetle", 10, StagBeetle, 30, 15, 1, Shell, "26", {Slam, StunningHit}},
	{"GiantFrog", 2, GiantFrog, 20, 25, 3, BloodyRemains, "9", {Slam, DamageMelee}},
	{"GiantBat", 1, GiantBat, 10, 30, 3, BloodyRemains, "2", {Bite}},
	{"GiantLizard", 6, GiantLizard, 40, 20, 2, BloodyRemains, "78", {Bite, Armor, Armor}},
	{"GiantSpider", 4, GiantSpider, 35, 20, 1, BloodyRemains, "29", {Bite, StrongPoison}},
	{"GiantAnt", 1, GiantAnt, 10, 20, 1, Shell, "10", {Bite, WeakPoison}},
	{"GiantAntWarrior", 2, GiantAnt, 15, 20, 1, Shell, "11", {Bite, WeakPoison}},
	{"GiantAntQueen", 10, GiantAnt, 40, 20, 3, Shell, "12", {Bite, WeakPoison, SummonMinions}, GiantAnt},
	{"Rabbit", 1, Rabbit, 6, 20, 3, Meat, "103", {Bite}},
	{"RabbitFemale", 1, Rabbit, 5, 22, 3, Meat, "104", {Bite}},
	{"Racoon", 2, Racoon, 10, 30, 3, Meat, "89", {Bite}},
	{"Rat", 1, Rat, 5, 30, 3, BloodyRemains, "3", {Bite}},
	{"Skeleton", 1, Skeleton, 20, 20, 10, Bones, "8", {Armor, Block, Spear}},
	{"Zombie", 2, Zombie, 30, 10, 8, Bones, "16", {Dagger}},
	{"Ghoul", 2, Ghoul, 30, 20, 8, BloodyRemains, "30", {Claws, ParalizeHit}},
	{"GhoulFemale", 2, Ghoul, 30, 20, 8, BloodyRemains, "30_f", {Claws, ParalizeHit}},
	{"PriestOfGod", 10, Human, 25, 10, 40, BloodyRemains, "307", {Staff}},
	{"DwarfSmith", 10, Dwarf, 35, 10, 25, BloodyRemains, "331", {WarHammer, PoisonResistance, Metallurgy, Metallurgy}},
	{"DwarfBartender", 10, Dwarf, 25, 10, 30, BloodyRemains, "130", {PoisonResistance, Haggling}},
	{"DwarfJeweller", 10, Dwarf, 25, 10, 30, BloodyRemains, "374", {PoisonResistance, Gemcutting, Gemcutting}},
	{"Trader", 10, Human, 10, 13, 20, BloodyRemains, "84", {Haggling}},
	{"Druid", 20, Human, 20, 20, 50, BloodyRemains, "285", {Staff, Survival, Literacy}},
	{"Elder", 15, Human, 10, 13, 20, BloodyRemains, "297", {Staff, History, Religion}},
	{"Beggar", 3, Human, 15, 12, 12, BloodyRemains, "312", {}},
	{"BeggarFemale", 3, Human, 13, 12, 12, BloodyRemains, "312_f", {Female}},
	{"Theif", 2, Human, 20, 15, 15, BloodyRemains, "314", {Dagger, Dodge, Thievery}},
	{"TheifFemale", 2, Human, 20, 15, 15, BloodyRemains, "314_f", {Female, Dagger, Dodge, Thievery}},
	{"TheifMaster", 10, Human, 25, 30, 15, BloodyRemains, "313", {Dagger, Dodge, Thievery, Thievery, Thievery}},
	{"TheifMasterFemale", 10, Human, 25, 30, 15, BloodyRemains, "313_f", {Female, Dagger, Dodge, Thievery, Thievery, Thievery}},
	{"PeasantMale", 2, Human, 20, 10, 15, BloodyRemains, "282", {}},
	{"PeasantFemale", 2, Human, 20, 10, 15, BloodyRemains, "284", {Female}},
	{"YoungBoy", 1, Human, 10, 14, 13, BloodyRemains, "283", {}},
	{"YoungGirl", 1, Human, 10, 13, 11, BloodyRemains, "283_f", {Female}},
	{"YoungGirlCute", 1, Human, 10, 13, 11, BloodyRemains, "375", {Female}},
};
static_assert(lenghtof(monsters) == (LastMonster + 1), "Invalid monsters count");
static backgroundi backgrounds[] = {
	{"Commoner"},
	{"Fighter", 2, {Strenght, ShortSword, ChainMail, ShieldMedium, Riding}},
	{"Rogue", 2, {Dexterity, ShortSword, LeatherArmor, Stealth, Thievery, Thievery}},
	{"Cleric", 3, {Wits, Mace, ScaleMail, ShieldMedium, Religion, CureLightWounds, CureDisease}},
	{"Mage", 5, {Wits, Staff, Robe, Literacy, MageArmor, Mending, LightSpell, Sleep, Web, BurningHands}},
};
static_assert(lenghtof(backgrounds) == (LastBackground + 1), "Invalid monsters count");

monstern get_race(monstern type) {
	if(type <= LastMonster)
		return monsters[type].race;
	return Human;
}

const char* getid(monstern v) {
	return monsters[v].id;
}

const char* get_avatar(monstern v) {
	return monsters[v].avatar;
}

itemn get_remains(monstern type) {
	return monsters[type].remains;
}

monstern get_minions(monstern type) {
	return monsters[type].minions;
}

static void raise_ability(abilityn v) {
	switch(v) {
	case Level:
		break; // Already raised in statistic
	case Strenght: case Dexterity: case Wits:
		player->basic.abilities[v] += 2;
		break;
	case DamageMelee: case DamageRanged: case DamageThrown:
	case Armor: case Block: case BlockRanged:
		player->basic.abilities[v]++; // This ability raise only per one points
		break;
	default:
		if(v >= FirstSkill && v <= LastSkill) {
			if(player->basic.abilities[v])
				player->basic.abilities[v] += 5;
			else
				player->basic.abilities[v] += 10 + xrand(2, 12);
		}
		break;
	}
}

void apply_monster(monstern type) {
	auto& e = monsters[type];
	player->abilities[Level] += e.level;
	if(!player->abilities[Level])
		player->abilities[Level] = 1;
	// Basic ability by template
	player->basic.abilities[Strenght] += e.strenght;
	player->basic.abilities[Dexterity] += e.dexterity;
	player->basic.abilities[Wits] += e.wits;
	// Additional skills and ability from template
	for(abilityn i = (abilityn)0; i < lenghtof(e.stats.abilities); i = (abilityn)(i + 1)) {
		for(auto n = e.stats.abilities[i]; n > 0; n--)
			raise_ability(i);
	}
	// Feats by template
	player->featable::add(e.stats);
	// Spells by template
	player->spells = e.stats.spells;
	// Items equip by template
	for(auto v : e.stats.items)
		add_equipment(v);
	// Separate known skill progress
	for(auto v = FirstSkill; v <= LastSkill; v = (abilityn)(v + 1)) {
		if(player->basic.abilities[v])
			player->basic.abilities[v] += e.level * 2;
	}
	if(type >= FirstMonster && type <= LastMonster) {
		player->basic.abilities[WeaponSkill] += imax(30, e.level * 4);
		player->basic.abilities[BalisticSkill] += imax(30, e.level * 4);
		// Staring funds
		if(player->basic.abilities[Wits] >= 20)
			player->money += xrand(3 * e.level, 18 * e.level);
	} else {
		static abilityn random_hero_skills[] = {Haggling, Alertness, Literacy, Riding, Religion};
		player->basic.abilities[WeaponSkill] += 40;
		player->basic.abilities[BalisticSkill] += 40;
		player->basic.abilities[Hits] += 10; // Heroic hit points
		for(auto i = 0; i < 3; i++) // Additional random skills that have any hero
			raise_ability(maprnd(random_hero_skills));
	}
}

void apply_monster(backgroundn type) {
	auto& e = backgrounds[type];
	// Basic ability by template
	for(abilityn i = (abilityn)0; i < lenghtof(e.stats.abilities); i = (abilityn)(i + 1)) {
		for(auto n = e.stats.abilities[i]; n > 0; n--)
			raise_ability(i);
	}
	// Feats by template
	player->featable::add(e.stats);
	// Items equip by template
	for(auto v : e.stats.items)
		add_equipment(v);
}