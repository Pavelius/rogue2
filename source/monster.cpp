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
#include "game.h"
#include "generate.h"
#include "math.h"
#include "pushvalue.h"
#include "rand.h"
#include "slice.h"
#include "stringbuilder.h"

struct statblock : statable, spellable {
	adat<itemn, 8> items;
	constexpr statblock() = default;
	template<typename... Ts> constexpr statblock(Ts... args) { (set(args), ...); }
	constexpr void set(featn v) { featable::set(v); }
	constexpr void set(effectn v) { spellable::set(v); }
	constexpr void set(abilityn v) { abilities[v]++; }
	constexpr void set(itemn v) { items.add(v); }
	constexpr bool is(featn v) const { return featable::is(v); }
};
struct monsteri {
	monstern	id;
	char		level;
	monstern	race;
	short		strenght, dexterity, wits;
	itemn		remains;
	const char*	avatar;
	statblock	stats;
	monstern	minions;
	bool is(featn v) const { return stats.featable::is(v); }
};
struct backgroundi {
	const char*	id;
	statblock	stats;
	abilityn	random[4]; // Get from this list 2 random raises.
};
static monsteri monsters[] = {
	{Human, 0, Human, 20, 20, 20, BloodyRemains, "human", {Climbing, FoodReservation, Haggling, Swimming}},
	{HumanFemale, 0, Human, 20, 20, 20, BloodyRemains, "human", {Climbing, FoodReservation, Haggling, Swimming, Female}},
	{Drakeling, 0, Drakeling, 30, 15, 15, BloodyRemains, "drake", {Alertness, Swimming, FoodReservation}},
	{DrakelingFemale, 0, Drakeling, 30, 15, 15, BloodyRemains, "drake", {Alertness, Swimming, FoodReservation, Female}},
	{Dwarf, 0, Dwarf, 25, 15, 20, BloodyRemains, "dwarf", {Climbing, Metallurgy, Mining, Smithing, PoisonResistance}},
	{DwarfFemale, 0, Dwarf, 25, 15, 20, BloodyRemains, "dwarf", {Climbing, Metallurgy, Mining, Smithing, PoisonResistance, Female}},
	{DarkElf, 0, DarkElf, 20, 25, 15, BloodyRemains, "delf", {Climbing, Alertness, Backstabbing, Stealth}},
	{DarkElfFemale, 0, DarkElf, 20, 25, 15, BloodyRemains, "delf", {Climbing, Alertness, Backstabbing, Stealth, Female}},
	{Elf, 0, Elf, 15, 25, 20, BloodyRemains, "gelf", {Alertness, Dodge, Literacy, Stealth}},
	{ElfFemale, 0, Elf, 15, 25, 20, BloodyRemains, "gelf", {Alertness, Dodge, Literacy, Stealth, Female}},
	{Gnome, 0, Gnome, 15, 25, 20, BloodyRemains, "gnome", {Gemcutting, Mining, Thievery, Alertness}},
	{GnomeFemale, 0, Gnome, 15, 25, 20, BloodyRemains, "gnome", {Gemcutting, Mining, Thievery, Alertness, Female}},
	{HighElf, 0, Elf, 15, 20, 25, BloodyRemains, "helf", {Alertness, Dodge, Literacy, Stealth}},
	{HighElfFemale, 0, Elf, 15, 20, 25, BloodyRemains, "helf", {Alertness, Dodge, Literacy, Stealth, Female}},
	{Hurthling, 0, Hurthling, 15, 25, 20, BloodyRemains, "hurth", {Cooking, FoodReservation, Thievery, Stealth}},
	{HurthlingFemale, 0, Hurthling, 15, 25, 20, BloodyRemains, "hurth", {Cooking, FoodReservation, Thievery, Stealth, Female}},
	{MistElf, 0, Elf, 15, 20, 25, BloodyRemains, "melf", {Alertness, Dodge, Literacy, Stealth}},
	{MistElfFemale, 0, Elf, 15, 20, 25, BloodyRemains, "melf", {Alertness, Dodge, Literacy, Stealth, Female}},
	{Ork, 0, Ork, 30, 20, 10, BloodyRemains, "orc", {Backstabbing, Climbing, Metallurgy, Mining, DarkVision}},
	{OrkFemale, 0, Ork, 30, 20, 10, BloodyRemains, "orc", {Backstabbing, Climbing, Metallurgy, Mining, DarkVision, Female}},
	{Ratling, 0, Ratling, 25, 20, 15, BloodyRemains, "ratling", {Climbing, Haggling, Stealth, Survival}},
	{RatlingFemale, 0, Ratling, 25, 20, 15, BloodyRemains, "ratling", {Climbing, Haggling, Stealth, Survival, Female}},
	{Troll, 0, Troll, 45, 20, 10, BloodyRemains, "troll", {Woodcutting, FoodReservation, Gemcutting, Mining, DarkVision}},
	{TrollFemale, 0, Troll, 45, 20, 10, BloodyRemains, "troll", {Woodcutting, FoodReservation, Gemcutting, Mining, DarkVision, Female}},
	{Goblin, 1, Goblin, 10, 30, 10, BloodyRemains, "0", {Dagger, Dodge}},
	{GoblinFemale, 1, Goblin, 10, 30, 10, BloodyRemains, "0_f", {Female, Dagger, Dodge}},
	{GoblinBerserker, 3, Goblin, 10, 30, 10, BloodyRemains, "324", {Axe, Dodge, Rage}},
	{GoblinBerserkerFemale, 3, Goblin, 10, 30, 10, BloodyRemains, "324_f", {Axe, Dodge, Rage, Female}},
	{GoblinChief, 5, Goblin, 10, 30, 10, BloodyRemains, "323", {Spear, ShieldMedium, LeatherArmor, Dodge}},
	{GoblinChiefFemale, 5, Goblin, 10, 30, 10, BloodyRemains, "323_f", {Spear, ShieldMedium, LeatherArmor, Dodge, Female}},
	{OrkWild, 3, Ork, 30, 15, 10, BloodyRemains, "349", {Spear, LeatherArmor}},
	{OrkWildFemale, 3, Ork, 30, 15, 10, BloodyRemains, "349_f", {Female, Spear, LeatherArmor}},
	{OrkHill, 4, Ork, 35, 15, 10, BloodyRemains, "432", {Scimitar, LeatherArmor}},
	{OrkHillFemale, 4, Ork, 35, 15, 10, BloodyRemains, "432_f", {Female, Scimitar, LeatherArmor}},
	{OrkWarrior, 5, Ork, 40, 15, 10, BloodyRemains, "1", {Scimitar, LeatherArmor, WeaponSkill}},
	{OrkWarriorFemale, 5, Ork, 40, 15, 10, BloodyRemains, "1_f", {Female, Scimitar, LeatherArmor, WeaponSkill}},
	{OrkWildLeader, 6, Ork, 40, 15, 15, BloodyRemains, "350", {Spear, ScaleMail, WeaponSkill}, OrkWild},
	{OrkHillLeader, 6, Ork, 40, 15, 15, BloodyRemains, "433", {Scimitar, ScaleMail, WeaponSkill}, OrkHill},
	{OrkChampion, 7, Ork, 40, 15, 10, BloodyRemains, "122", {LongSword, ChainMail, WeaponSkill}},
	{OrkChampionFemale, 7, Ork, 40, 15, 10, BloodyRemains, "122_f", {Female, LongSword, ChainMail, WeaponSkill}},
	{Lizardman, 2, Drakeling, 20, 15, 10, BloodyRemains, "28", {Axe, ShieldMedium, Swimming, Swimming}},
	{Hobgoblin, 1, Goblin, 15, 25, 10, BloodyRemains, "4", {}},
	{HobgoblinFemale, 1, Goblin, 15, 25, 10, BloodyRemains, "4_f", {Female}},
	{Kobold, 1, Kobold, 10, 20, 20, BloodyRemains, "5", {Dagger, ShortBow, BalisticSkill}},
	{KoboldFemale, 1, Kobold, 10, 20, 20, BloodyRemains, "5_f", {Female, Dagger, ShortBow, BalisticSkill}},
	{Gnoll, 3, Gnoll, 40, 15, 10, BloodyRemains, "13", {Axe, Armor}},
	{GnollFemale, 3, Gnoll, 40, 15, 10, BloodyRemains, "13_f", {Female, Axe, Armor}},
	{Ogre, 5, Ogre, 50, 15, 10, BloodyRemains, "23", {Slam}},
	{OgreFemale, 5, Ogre, 50, 15, 10, BloodyRemains, "23_f", {Slam, Female}},
	{TrollWild, 6, Troll, 55, 15, 10, BloodyRemains, "34", {Claws, Regenerating}},
	{TrollWildFemale, 6, Troll, 55, 15, 10, BloodyRemains, "34_f", {Claws, Regenerating, Female}},
	{HillGiant, 10, HillGiant, 70, 15, 10, BloodyRemains, "31", {Slam}},
	{HillGiantFemale, 10, HillGiant, 70, 15, 10, BloodyRemains, "31_f", {Slam, Female}},
	{HillGiantChieftain, 15, HillGiant, 80, 15, 10, BloodyRemains, "250", {Slam, Damage}},
	{HillGiantChieftainFemale, 15, HillGiant, 80, 15, 10, BloodyRemains, "250_f", {Slam, Damage, Female}},
	{Bear, 7, Bear, 50, 20, 4, BloodyRemains, "347", {Claws}},
	{Boar, 4, Boar, 30, 25, 3, BloodyRemains, "357", {Slam, Block}},
	{Wolf, 3, Wolf, 20, 30, 4, BloodyRemains, "113", {Bite, BleedingHit, WeaponSkill, FastMove}},
	{DogOld, 2, DogOld, 15, 30, 4, BloodyRemains, "299", {Bite, WeaponSkill, FastMove}},
	{DogWild, 3, DogOld, 20, 30, 4, BloodyRemains, "6", {Bite, WeaponSkill, FastMove}},
	{DireBoar, 7, Boar, 40, 30, 3, BloodyRemains, "478", {Slam, StunningHit, Damage, Block}},
	{DireWolf, 6, Wolf, 30, 30, 4, BloodyRemains, "91", {Bite, BleedingHit, WeaponSkill, Damage, FastMove}},
	{FireBeetle, 5, FireBeetle, 20, 10, 1, Shell, "26", {Slam, StunningHit, Armor, FireImmunity}},
	{StagBeetle, 10, StagBeetle, 30, 15, 1, Shell, "343", {Slam, StunningHit, Armor, Armor}},
	{GiantFrog, 2, GiantFrog, 20, 25, 3, BloodyRemains, "9", {Slam}},
	{GiantBat, 1, GiantBat, 10, 30, 3, BloodyRemains, "2", {Bite}},
	{GiantLizard, 6, GiantLizard, 40, 20, 2, BloodyRemains, "78", {Bite, Armor}},
	{LargeSpider, 6, LargeSpider, 20, 20, 1, BloodyRemains, "29", {Bite, StrongPoison, IgnoreWeb, Web}},
	{GiantCentipede, 8, GiantCentipede, 20, 25, 1, BloodyRemains, "27", {Bite, StrongPoison}},
	{LargeSnake, 4, LargeSnake, 10, 25, 1, BloodyRemains, "228", {Bite, StrongPoison}},
	{GiantAnt, 1, GiantAnt, 10, 20, 1, Shell, "10", {Bite, WeakPoison}},
	{GiantAntWarrior, 3, GiantAnt, 15, 20, 1, Shell, "11", {Bite, WeakPoison}},
	{GiantAntQueen, 10, GiantAnt, 40, 20, 3, Shell, "12", {Bite, WeakPoison, SummonMinions, Female}, GiantAnt},
	{GiantBee, 1, GiantBee, 10, 40, 1, Shell, "22", {Bite, WeakPoison}},
	{GiantBeeWarrior, 3, GiantBee, 10, 40, 1, Shell, "21", {Bite, WeakPoison}},
	{GiantBeeQueen, 10, GiantBee, 20, 40, 3, Shell, "20", {Bite, WeakPoison, SummonMinions, Female}, GiantBee},
	{Rabbit, 1, Rabbit, 6, 20, 3, BloodyRemains, "103", {Bite}},
	{RabbitFemale, 1, Rabbit, 5, 22, 3, BloodyRemains, "104", {Bite, Female}},
	{Racoon, 1, Racoon, 10, 30, 3, BloodyRemains, "89", {Bite}},
	{Rat, 1, Rat, 5, 30, 3, BloodyRemains, "3", {Bite}},
	{AliveStatue, 7, AliveStatue, 50, 10, 3, NoItem, "281", {GreatSlam, Armor, Armor, Armor, IgnoreArmorPierce, AcidImmunity, PoisonImmunity, SlowAttack}},
	{AliveIronStatue, 9, AliveStatue, 50, 10, 3, NoItem, "280", {GreatSlam, Armor, Armor, Armor, IgnoreArmorPierce, AcidImmunity, PoisonImmunity, SlowAttack}},
	{AliveGranitStatue, 10, AliveStatue, 60, 10, 3, NoItem, "420", {GreatSlam, Armor, Armor, Armor, IgnoreArmorPierce, AcidImmunity, PoisonImmunity, SlowAttack}},
	{AliveIceStatue, 8, AliveStatue, 50, 10, 3, NoItem, "423", {GreatSlam, Armor, Armor, Armor, IgnoreArmorPierce, AcidImmunity, PoisonImmunity, ColdImmunity, SlowAttack}},
	{Skeleton, 1, Skeleton, 15, 15, 6, Bones, "8", {Block, Spear, Undead}},
	{Zombie, 2, Zombie, 30, 10, 6, Bones, "16", {Dagger, Undead, SlowMove}},
	{Ghoul, 4, Ghoul, 30, 20, 8, BloodyRemains, "30", {Claws, ParalizeHit, Undead}},
	{GhoulFemale, 4, Ghoul, 30, 20, 8, BloodyRemains, "30_f", {Claws, ParalizeHit, Undead, Female}},
	{Wight, 6, Wight, 30, 20, 8, BloodyRemains, "134", {Claws, DrainStrenght, Undead}},
	{PriestOfGod, 10, Human, 25, 10, 40, BloodyRemains, "307", {Staff, CureLightWounds, CureSeriousWounds, CureDisease, CurePoison}},
	{DwarfSmith, 10, Dwarf, 35, 10, 25, BloodyRemains, "331", {WarHammer, PoisonResistance, Metallurgy, Metallurgy}},
	{DwarfBartender, 10, Dwarf, 25, 10, 30, BloodyRemains, "130", {PoisonResistance, Haggling}},
	{DwarfJeweller, 10, Dwarf, 25, 10, 30, BloodyRemains, "374", {PoisonResistance, Gemcutting, Gemcutting}},
	{Trader, 10, Human, 10, 13, 20, BloodyRemains, "84", {Haggling}},
	{Druid, 20, Human, 20, 20, 50, BloodyRemains, "285", {Staff, Survival, Literacy, CureLightWounds, CureCriticalWounds, CurePoison, CureDisease, BurningHands, IceSpear}},
	{Elder, 15, Human, 10, 13, 20, BloodyRemains, "297", {Staff, History, Religion}},
	{Beggar, 3, Human, 15, 12, 12, BloodyRemains, "312", {}},
	{BeggarFemale, 3, Human, 15, 12, 12, BloodyRemains, "312_f", {Female}},
	{EvilNecromancer, 5, Human, 15, 20, 30, BloodyRemains, "126", {Staff, SummonUndead}},
	{EvilNecromancerFemale, 5, Human, 15, 20, 30, BloodyRemains, "126_f", {Staff, SummonUndead, Female}},
	{BarbarianWarrior, 3, Human, 20, 20, 10, BloodyRemains, "351", {Axe, ShieldSmall, LeatherArmor, Rage}},
	{BarbarianWarriorFemale, 3, Human, 20, 20, 10, BloodyRemains, "351_f", {Axe, ShieldSmall, LeatherArmor, Rage, Female}},
	{BarbarianLeader, 5, Human, 25, 20, 10, BloodyRemains, "352", {Axe, ShieldSmall, ScaleMail, Rage}},
	{BarbarianLeaderFemale, 5, Human, 25, 20, 10, BloodyRemains, "352_f", {Axe, ShieldSmall, ScaleMail, Rage, Female}},
	{GuardSpearman, 5, Human, 25, 20, 15, BloodyRemains, "57", {Spear, ScaleMail}},
	{GuardSwordman, 8, Human, 30, 25, 20, BloodyRemains, "185", {LongSword, ScaleMail}},
	{GuardSwordmanMaster, 13, Human, 35, 30, 15, BloodyRemains, "186", {LongSword, ChainMail, WeaponSkill, DisarmingHit}},
	{MilitaLeader, 5, Human, 30, 30, 10, BloodyRemains, "109", {Dagger, LeatherArmor, Dodge}},
	{Milita, 3, Human, 25, 25, 15, BloodyRemains, "108", {Dagger, LeatherArmor, Dodge}},
	{MilitaFemale, 3, Human, 25, 25, 15, BloodyRemains, "108_f", {Dagger, LeatherArmor, Dodge, Female}},
	{Theif, 2, Human, 20, 15, 20, BloodyRemains, "314", {Dagger, Dodge, Thievery}},
	{TheifFemale, 2, Human, 20, 15, 20, BloodyRemains, "314_f", {Female, Dagger, Dodge, Thievery}},
	{TheifMaster, 10, Human, 25, 30, 20, BloodyRemains, "313", {Dagger, Dodge, Thievery, Thievery, Thievery}},
	{TheifMasterFemale, 10, Human, 25, 30, 20, BloodyRemains, "313_f", {Female, Dagger, Dodge, Thievery, Thievery, Thievery}},
	{PeasantMale, 2, Human, 20, 10, 15, BloodyRemains, "282", {Staff}},
	{PeasantFemale, 2, Human, 20, 10, 15, BloodyRemains, "284", {Female}},
	{YoungBoy, 1, Human, 10, 14, 13, BloodyRemains, "283", {}},
	{YoungGirl, 1, Human, 10, 14, 13, BloodyRemains, "283_f", {Female}},
	{YoungGirlCute, 1, Human, 10, 14, 15, BloodyRemains, "375", {Female}},
};
static_assert(lenghtof(monsters) == (LastMonster + 1), "Invalid monsters count");
static backgroundi backgrounds[] = {
	{"Commoner"},
	{"Fighter", {Strenght, Survival, Riding, Riding, LongSword, ChainMail, ShieldMedium}, {Metallurgy, Hunting, Climbing, Dodge}},
	{"Rogue", {Dexterity, Stealth, Thievery, Thievery, Dagger, LeatherArmor}, {Dodge, Alertness, Haggling, Cooking}},
	{"Cleric", {Wits, Literacy, Religion, Religion, Mace, ScaleMail, ShieldMedium, CureLightWounds, LightSpell, TurnUndead}, {Religion, Haggling, Alchemy, Herbalism}},
	{"Mage", {Wits, History, Literacy, Literacy, Staff, Robe, MageArmor, Mending, LightSpell, BurningHands}, {History, Religion, Literacy, Alchemy}},
};
static_assert(lenghtof(backgrounds) == (LastBackground + 1), "Invalid monsters count");

monstern get_female(monstern v) {
	if(v >= LastMonster)
		return (monstern)0;
	auto& e1 = monsters[v];
	auto& e2 = monsters[v + 1];
	if(!e1.is(Female) && e2.is(Female) && e1.level == e2.level && e1.race == e2.race)
		return (monstern)(v + 1);
	return (monstern)0;
}

monstern get_leader(monstern v) {
	switch(v) {
	case Goblin: case GoblinFemale: case GoblinBerserker: case GoblinBerserkerFemale: return GoblinChief;
	default: return (monstern)0;
	}
}

monstern get_tough(monstern v) {
	switch(v) {
	case Goblin: case GoblinFemale: return GoblinBerserker;
	case OrkWild: case OrkWildFemale: return OrkWarrior;
	default: return (monstern)0;
	}
}

int get_encounter_level(monstern type) {
	return monsters[type].level;
}

bool is_female(monstern type) {
	return monsters[type].stats.featable::is(Female);
}

monstern get_race(monstern type) {
	if(type <= LastMonster)
		return monsters[type].race;
	return Human;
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

bool is_female(monstern base, monstern compare) {
	if(compare > LastMonster)
		return false;
	return get_female(base) == compare;
}

static void add_equipment_stat(itemn type) {
	type = random(type);
	item it(type);
	it.create(0, 0, 0);
	player->equip(it);
}

static void apply_stats(const statblock& e, int mode) {
	// Additional skills and ability from template
	for(abilityn i = (abilityn)0; i < lenghtof(e.abilities); i = (abilityn)(i + 1)) {
		for(auto n = e.abilities[i]; n > 0; n--)
			player->raise(i, mode);
	}
	// Feats by template
	player->basic.featable::add(e);
	// Spells by template
	player->known.add(e);
	// Items equip by template
	for(auto v : e.items) {
		if(mode != 0)
			add_equipment_stat(v);
		else
			add_equipment(v);
	}
	// Finale touch
	if(e.is(Undead)) {
		player->set(PoisonImmunity);
		player->set(DiseaseImmunity);
	}
}

void player_apply(monstern type, int mode) {
	auto& e = monsters[type];
	player->abilities[Level] += e.level;
	if(!player->abilities[Level])
		player->abilities[Level] = 1;
	// Basic ability by template
	player->basic.abilities[Strenght] += e.strenght;
	player->basic.abilities[Dexterity] += e.dexterity;
	player->basic.abilities[Wits] += e.wits;
	player->basic.abilities[WeaponSkill] += 25 + imax(10, e.level * 3);
	player->basic.abilities[BalisticSkill] += 25 + imax(10, e.level * 3);
	apply_stats(e.stats, mode);
	// Random gender depended ability raise
	if(mode == 0 && chance(40))
		player->basic.raise(Dexterity, mode, 2, 5);
	else if(player->is(Female))
		player->basic.raise(Wits, mode, 3, 6);
	else
		player->basic.raise(Strenght, mode, 2, 5);
	// Separate known skill progress by levels
	for(auto v = FirstSkill; v <= LastSkill; v = (abilityn)(v + 1)) {
		if(player->basic.abilities[v])
			player->basic.abilities[v] += e.level * 2;
	}
	if(type >= FirstMonster && type <= LastMonster) {
		// Staring funds
		if(mode == 0 && player->basic.abilities[Wits] >= 20)
			player->money += xrand(3 * e.level, 18 * e.level);
	}
}

void player_apply(backgroundn type) {
	player->background = random(type);
	apply_stats(backgrounds[player->background].stats, 0);
	for(auto i = 2; i > 0; i--)
		player->raise(maprnd(backgrounds[player->background].random));
}

static void add(stringbuilder& sb, abilityn id, int value) {
	sb.addn("%1:\t%2i", getnm(id), value);
}

static int calc(formulan v, int param) {
	auto& e = formulas[v];
	return e.base + param * e.multiplier / e.divider;
}

static int calc(formulan v, const monsteri& e) {
	auto& ei = formulas[v];
	switch(ei.ability) {
	case Strenght: return calc(v, e.strenght);
	case Dexterity: return calc(v, e.dexterity);
	case Wits: return calc(v, e.wits);
	case Level: return calc(v, e.level);
	default: return calc(v, e.stats.abilities[ei.ability]);
	}
}

static void create_example(creature& e, monstern type, int mode) {
	pushvalue<xrand_seed> push_seed;
	e.clear(); player = &e;
	player_apply(type, mode);
	update_player();
	// Set weapon feats to basic
	for(auto n = (featn)0; n <= LastNamedFeat; n = (featn)(n + 1)) {
		if(player->wears[MeleeWeapon].is(n))
			player->set(n);
	}
}

static void add(stringbuilder& sb, abilityn v) {
	switch(v) {
	case WeaponSkill:
		sb.addn("%1:\t%2i%% (%3)", getnm(v), player->abilities[v], getnm(player->damage(player->wears[MeleeWeapon], 0)));
		break;
	case BalisticSkill:
		if(player->wears[RangedWeapon])
			sb.addn("%1:\t%2i%% (%3)", getnm(v), player->abilities[v], getnm(player->damage(player->wears[RangedWeapon], 0)));
		break;
	case Armor:
		if(player->abilities[Block])
			sb.addn("%1:\t%2i-%3i", getnm(v), player->abilities[Armor], player->abilities[Armor] + player->abilities[Block]);
		else
			sb.addn("%1:\t%2i", getnm(v), player->abilities[Armor]);
		break;
	case Dodge: case Parry:
		sb.addn("%1:\t%2i%%", getnm(v), player->abilities[v]);
		break;
	case Hits:
		sb.addn("%1:\t%2i", getnm(v), player->hits_maximum);
		break;
	case Mana:
		sb.addn("%1:\t%2i", getnm(v), player->mana_maximum);
		break;
	default:
		sb.addn("%1:\t%2i", getnm(v), player->abilities[v]);
		break;
	}
}

void content_monsters(stringbuilder& sb, monstern page) {
	pushvalue<player> push;
	pushvalue<need_update_creatures> push_creatures;
	pushvalue<need_update_items> push_items;
	creature cmax; create_example(cmax, page, 1);
	creature cmin; create_example(cmin, page, -1);
	sb.addn("/tab 80");
	sb.addn("/x 200 y 86 image %1i %2i", ResMonsters, page - FirstMonster);
	if(is_female(page, (monstern)(page + 1)))
		sb.addn("/x 280 y 86 image %1i %2i", ResMonsters, page - FirstMonster + 1);
	add(sb, Level, monsters[page].level);
	add(sb, Strenght);
	add(sb, Dexterity);
	add(sb, Wits);
	add(sb, Hits);
	add(sb, Mana);
	add(sb, WeaponSkill);
	add(sb, Parry);
	add(sb, Armor);
	add(sb, BalisticSkill);
	sb.addn("\n");
	auto ph = sb.get();
	// Feats
	for(auto n = (featn)0; n <= LastNamedFeat; n = (featn)(n + 1)) {
		if(!player->basic.is(n))
			continue;
		if(n >= FirstResist && n <= LastResist) {
			sb.addn("*  %1", getnm(ResistTo));
			auto count = 0;
			for(; n <= LastResist; n = (featn)(n + 1)) {
				if(player->basic.is(n)) {
					if(count > 0)
						sb.add(",");
					sb.adds("%-1", feat_info[n]);
					count++;
				}
			}
			n = (featn)(n - 1);
			sb.add(".");
		} else if(n >= FirstImmunity && n <= LastImmunity) {
			sb.addn("*  %1", getnm(ImmunityTo));
			auto count = 0;
			for(; n <= LastImmunity; n = (featn)(n + 1)) {
				if(player->basic.is(n)) {
					if(count > 0)
						sb.add(",");
					sb.adds("%-1", feat_info[n]);
					count++;
				}
			}
			n = (featn)(n - 1);
			sb.add(".");
		} else
			sb.addn("*  %1.", feat_info[n]);
	}
	// Skills
	for(auto n = FirstSkill; n <= LastSkill; n = (abilityn)(n + 1)) {
		if(!player->basic.abilities[n])
			continue;
		sb.addn("*  %1 [%2i]-[%3i]%%", getnm(n), cmin.abilities[n], cmax.abilities[n], getnm(Skills));
	}
	// Spells
	auto spells_count = 0;
	for(auto n = FirstSpell; n <= LastSpell; n = (effectn)(n + 1)) {
		if(!player->known.is(n))
			continue;
		if(!spells_count)
			sb.addn("*  %1 ", getnm(Spells));
		else
			sb.add(",");
		sb.adds("%-1", getnm(n));
		spells_count++;
	}
	if(spells_count)
		sb.add(".");
}