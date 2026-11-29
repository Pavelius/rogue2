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
#include "math.h"
#include "rand.h"
#include "slice.h"

static abilityn random_skills[] = {Haggling, Alertness, Literacy, Riding, Religion};

struct statblock : featable, statable, spellable {
	itemn items[4];
	constexpr statblock() : featable(), statable(), items{} {}
	template<typename T, typename... Ts>
	constexpr statblock(T v, Ts... args) : statblock(args...) { set(v); }
	constexpr void set(featn v) { featable::set(v); }
	constexpr void set(spelln v) { spellable::set(v); }
	constexpr void set(itemn v) {
		for(auto& e : items) {
			if(!e) {
				e = v;
				break;
			}
		}
	}
	constexpr void set(abilityn v) {
		switch(v) {
		case Armor: case Block: case BlockRanged:
		case DamageMelee: case DamageRanged: case DamageThrown:
			abilities[v]++;
			break;
		default:
			if(abilities[v])
				abilities[v] += 5;
			else
				abilities[v] += d6();
			break;
		}
	}
};
struct monsteri {
	char		level;
	monstern	race;
	short		strenght, dexterity, wits;
	itemn		remains;
	const char*	avatar;
	statblock	stats;
};
static monsteri monsters[] = {
	{0, Human, 20, 20, 20, BloodyRemains, "human", {Religion, Haggling}}, // Human
	{0, Dwarf, 25, 15, 20, BloodyRemains, "dwarf", {PoisonResistance, Mining}}, // Dwarf
	{0, Elf, 15, 25, 20, BloodyRemains, "gelf", {Alertness, Stealth}}, // Elf
	{1, Goblin, 10, 30, 10, BloodyRemains, "0", {Dagger, Dodge}}, // Goblin
	{1, Goblin, 8, 32, 11, BloodyRemains, "0_f", {Female, Dagger, Dodge}}, // Goblin Female
	{8, Bear, 50, 20, 4, Meat, "347"}, // Bear
	{4, Boar, 30, 25, 3, Meat, "357", {Block}}, // Boar
	{3, Wolf, 20, 30, 4, BloodyRemains, "113", {BleedingHit, WeaponSkill}}, // Wolf
	{5, Boar, 45, 25, 3, Meat, "478", {Block, StunningHit}}, // DireBoar
	{5, Wolf, 35, 30, 4, BloodyRemains, "91", {BleedingHit, WeaponSkill, DamageMelee}}, // DireWolf
	{2, Dog, 20, 30, 4, BloodyRemains, "6", {WeaponSkill}}, // Dog
	{10, StagBeetle, 30, 15, 1, Shell, "26", {StunningHit}}, // StagBeelte
	{2, GiantFrog, 20, 25, 3, BloodyRemains, "9", {DamageMelee}}, // GiantFrog
	{1, GiantBat, 10, 30, 3, BloodyRemains, "2"}, // GiantBat
	{6, GiantLizard, 40, 20, 2, BloodyRemains, "78", {Armor, Armor}}, // GiantLizard
	{4, GiantSpider, 35, 20, 1, BloodyRemains, "29", {StrongPoison}}, // GiantSpider
	{1, GiantAnt, 10, 20, 1, Shell, "10", {WeakPoison}}, // GiantAnt
	{2, GiantAnt, 15, 20, 1, Shell, "11", {WeakPoison}}, // GiantAntWarrior
	{10, GiantAnt, 40, 20, 3, Shell, "12", {WeakPoison, SummonMinions}}, // GiantAntQueen
	{1, Rabbit, 6, 20, 3, Meat, "103"}, // Rabbit
	{1, Rabbit, 5, 22, 3, Meat, "104"}, // RabbitFemale
	{2, Racoon, 10, 30, 3, Meat, "89"}, // Racoon
	{1, Rat, 5, 30, 3, BloodyRemains, "3"}, // Rat
	{1, Skeleton, 20, 20, 10, Bones, "8", {Armor, Block, Spear}}, // Skeleton
	{2, Zombie, 30, 10, 8, Bones, "16", {Dagger}}, // Zombie
	{3, Human, 25, 10, 40, BloodyRemains, "307", {Staff}}, // Priest of God
	{3, Dwarf, 35, 10, 25, BloodyRemains, "331", {WarHammer, Metallurgy, Metallurgy}}, // Dwarf Smith
	{3, Human, 10, 13, 14, BloodyRemains, "84", {Haggling}}, // Trader
	{5, Human, 20, 20, 50, BloodyRemains, "285", {Staff, Survival, Literacy}}, // Druid
	{4, Human, 10, 13, 14, BloodyRemains, "297", {Staff, History, Religion}}, // Elder
	{1, Human, 15, 12, 12, BloodyRemains, "312", {}}, // Beggar, male
	{1, Human, 13, 12, 12, BloodyRemains, "312_f", {}}, // Beggar, female
	{1, Human, 20, 10, 15, BloodyRemains, "282", {}}, // Peasant Male
	{1, Human, 20, 10, 15, BloodyRemains, "284", {Female}}, // Peasant Female
	{1, Human, 10, 14, 13, BloodyRemains, "283", {}}, // Young boy
	{1, Human, 10, 13, 11, BloodyRemains, "283_f", {Female}}, // Young girl
	{1, Human, 10, 13, 11, BloodyRemains, "375", {Female}}, // Young girl, cute
};
static_assert(lenghtof(monsters) == (LastMonster + 1), "Invalid monsters count");

const char* get_avatar(monstern v) {
	return monsters[v].avatar;
}

itemn get_remains(monstern type) {
	return monsters[type].remains;
}

static void raise_ability(abilityn v) {
	if(player->basic.abilities[v])
		player->basic.abilities[v] += 5;
	else
		player->basic.abilities[v] += d6();
}

void apply_monster(monstern type) {
	auto& e = monsters[type];
	player->abilities[Level] += e.level;
	if(!player->abilities[Level])
		player->abilities[Level] = 1;
	player->basic.abilities[Strenght] += e.strenght;
	player->basic.abilities[Dexterity] += e.dexterity;
	player->basic.abilities[Wits] += e.wits;
	for(auto i = 0; i < lenghtof(e.stats.abilities); i++)
		player->basic.abilities[i] += e.stats.abilities[i];
	if(type >= FirstMonster && type <= LastMonster) {
		player->basic.abilities[WeaponSkill] += imax(30, e.level * 5);
		player->basic.abilities[BalisticSkill] += imax(30, e.level * 5);
		player->featable::add(e.stats);
		player->spells = e.stats.spells;
		for(auto v : e.stats.items) {
			if(v)
				player->equip(v);
		}
	} else {
		player->basic.abilities[WeaponSkill] += 40;
		player->basic.abilities[BalisticSkill] += 40;
		player->basic.abilities[Literacy] += xrand(3, 18);
		player->featable::add(e.stats);
		player->spells = e.stats.spells;
		for(auto i = 0; i < 3; i++) // Additional skills
			raise_ability(maprnd(random_skills));
	}
}