/*
	Copyright 2026 by Pavel Chistyakov

	Licensed under the Apache License, Version 2.0 (the "License");
	you may not use this file except in compliance with the License.
	You may obtain a copy of the License at

	http://www.apache.org/licenses/LICENSE-2.0

	Unless required by applicable law or agreed to in writing, software
	distributed under the License is distributed on an "AS IS" BASIS,
	WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
	See the License for the specific language governing permissions and
	limitations under the License.
*/

#include "area.h"
#include "bsdata.h"
#include "collection.h"
#include "creature.h"
#include "creaturea.h"
#include "draw_effect.h"
#include "draw_floatinfo.h"
#include "draw_move.h"
#include "enchant.h"
#include "generate.h"
#include "itemlay.h"
#include "indexa.h"
#include "game.h"
#include "math.h"
#include "print.h"
#include "pushvalue.h"
#include "quest.h"
#include "rand.h"
#include "stringbuilder.h"
#include "stringset.h"
#include "stringvar.h"

creature* human;
creature* player;
creature* opponent;
static int roll_result, last_value;

collectionv<creature> creatures, parcipants, enemies;
bool need_update_creatures;
bool need_end_turn;
char levelup_skills[Experience + 1];

static collection allowed_spells;
static short unsigned compare_index;
extern const stringset game_tips[];

static variant story_effect[] = {
	// 0 - Parents (Civilized)
	Survival, Smithing, Haggling, History, Strenght, Religion, Hunting, Literacy, Dexterity, Wits,
	Dexterity, Literacy, Strenght, Climbing, Stealth, Riding, FoodReservation, Wits, Survival, Swimming,
	Gemcutting, Thievery, Hunting, History, Dodge, Dexterity, Herbalism, Wits, Haggling, Strenght,
	Alertness, Haggling, Survival, History, Religion, Alchemy, DiseaseResist, LongSword, CureLightWounds, DogOld,
	// 1 - Parents (Underground)
	Mining, Smithing, Gemcutting, History, Metallurgy, Strenght, Haggling, Dexterity, Religion, Wits,
	Climbing, Swimming, Strenght, Survival, Alertness, Stealth, Literacy, Wits, Herbalism, Dexterity,
	Smithing, Hunting, FoodReservation, Strenght, Alchemy, Dodge, Dexterity, History, Wits, Thievery,
	Mining, Haggling, Alertness, Religion, Gemcutting, Survival, DiseaseResist, PickAxe, Mending, StagBeetle,
	// 2 - Parents (Silvan)
	Survival, Hunting, Herbalism, History, Dexterity, Strenght, Religion, Riding, Wits, Alchemy,
	Climbing, Stealth, Swimming, Dexterity, Survival, Alertness, Strenght, Wits, Herbalism, History,
	Hunting, Stealth, Alchemy, Strenght, Literacy, Dodge, FoodReservation, Dexterity, Wits, Woodcutting,
	Survival, Alertness, Haggling, Religion, Herbalism, Riding, PoisonResistance, LongBow, Entaglement, Wolf,
	// 3 - Parents (Tribal)
	Strenght, Hunting, Religion, Survival, Wits, Herbalism, Stealth, History, Dexterity, Smithing,
	Strenght, Climbing, Survival, Thievery, Wits, Hunting, Swimming, Dexterity, Alertness, FoodReservation,
	Hunting, Strenght, Backstabbing, Alchemy, Riding, Dodge, Wits, Woodcutting, Dexterity, Stealth,
	Survival, Alertness, Haggling, Hunting, Religion, Herbalism, ColdResistance, HideArmor, HorrorScare, Boar,
};

static int get_story_index(monstern type, backgroundn background) {
	auto race = get_race(type);
	switch(race) {
	case Ork: case Troll: case Drakeling:
		return 3;
	case Elf: case HighElf:
		return 2;
	case Dwarf: case DarkElf:
		return 1;
	default:
		break;
	}
	return 0;
}

template<> slice<backgroundn> random_group<backgroundn>(backgroundn v) {
	static backgroundn random_background[] = {Fighter, Mage, Cleric, Rogue};
	switch(v) {
	case RandomBackground: return random_background;
	default: return {};
	}
}

template<> slice<monstern> random_group(monstern v) {
	static monstern random_npc[] = {Human, Human, Dwarf, Elf};
	static monstern random_beggar[] = {Beggar, Beggar, BeggarFemale};
	static monstern random_peasant[] = {PeasantMale, PeasantMale, PeasantFemale};
	static monstern random_child[] = {YoungBoy, YoungGirl, YoungGirlCute};
	static monstern random_villager[] = {RandomPeasant, RandomChild, RandomBeggar};
	static monstern random_undead_low[] = {Skeleton, Skeleton, Skeleton, Zombie, Zombie, Ghoul};
	static monstern random_predators[] = {Wolf, Bear, Boar};
	static monstern random_herd_animals[] = {Rabbit, RabbitFemale, Boar};
	static monstern random_goblinoid[] = {Goblin, Hobgoblin, Kobold};
	static monstern random_swarm[] = {GiantBat, Rat};
	switch(v) {
	case RandomBeggar: return random_beggar;
	case RandomChild: return random_child;
	case RandomFamily: case RandomPeasant: return random_peasant;
	case RandomVillager: return random_villager;
	case RandomPredators: return random_predators;
	case RandomHerdAnimals: return random_herd_animals;
	case RandomSwarm: return random_swarm;
	case RandomNPC: return random_npc;
	case RandomUndeadLow: return random_undead_low;
	default: return {};
	}
}

formulai formulas[] = {
	{AdditionalArmor, Strenght, 1, 30},
	{AdditionalDamageMelee, Strenght, 1, 25},
	{AdditionalDamageMaximum, Strenght, 1, 10},
	{HearingDistance, Wits, 1, 8, 3},
	{BaseParryBonus, Dexterity, 1, 5},
	{BaseHitPoints, Level, 4},
	{AdditionalHitPoints, Strenght, 1, 3},
	{BaseManaPoints, Wits, 1, 2},
	{AdditionalManaPoints, Level, 3},
	{AlchemyIdentifyLevel, Alchemy, 1, 25},
	{AlchemyReceiptCount, Alchemy, 1, 8},
	{BonusAttackAnimals, Hunting, 1, 3},
	{BonusDamageAnimals, Hunting, 1, 10},
	{ChanceGainHuntingTrophy, Hunting},
	{ChanceCriticalHit, Dexterity},
	{ChanceFreeMovement, Strenght},
	{ChanceClimbPit, Climbing},
	{ChanceGatherInformation, Wits},
	{ChanceSurviveWildernessThreat, Survival},
	{ChanceStealMoney, Thievery},
	{ChancePickChestLock, Thievery},
	{PenaltyTheivery, Alertness, 1, 3},
	{ChanceDodgeTraps, Dodge, 1, 2},
	{ChanceDodgeVisibleTraps, Dodge},
	{ChanceDodgeBlow, Dodge, 1, 3},
	{ChanceCreatePotion, Alchemy},
	{ChanceRepairWeapon, Metallurgy},
	{ChanceSwimWater, Swimming},
	{ChanceFindTraps, Alertness},
	{ChanceFindSecretDoor, Alertness, 1, 2},
	{ChanceHitMelee, WeaponSkill},
	{ChanceHitShooting, BalisticSkill},
	{ChanceRideSafe, Riding},
	{ChanceRideGood, Riding, 1, 2},
	{FaithMaximum, Religion, 1, 10, 2},
	{ChanceGodBlessing, Religion},
	{ChanceGemCutting, Gemcutting},
	{ChanceFindGem, Gemcutting, 1, 4},
	{ChanceCutTree, Woodcutting},
	{ChanceFindLags, Woodcutting, 1, 2},
	{ChanceGainHerb, Herbalism},
	{ChanceCorrectlyUseHerb, Herbalism},
	{ChancePreserveFood, FoodReservation},
	{BonusGainCorpse, FoodReservation, 1, 3},
	{ChanceFindOre, Metallurgy, 1, 2},
	{ChanceMeldOre, Metallurgy},
	{ChanceBackstabbing, Backstabbing},
	{ChanceReadTome, Literacy},
	{ChanceMineWall, Mining},
	{ChanceFindStones, Mining, 1, 3},
	{ChanceFindBoulder, Mining, 1, 5},
	{ChanceFindItems, Wits},
	{ChanceLearnForgottenStory, History},
	{BaseDexteritySkill, Dexterity, 1, 4},
	{BaseWitsSkill, Wits, 1, 4},
}; static_assert(lenghtof(formulas) == (LastAbilityFormula + 1), "Incorrect count of formulai elements.");

static int compare_distace(const void* v1, const void* v2) {
	auto p1 = (*((creature**)v1))->index;
	auto p2 = (*((creature**)v2))->index;
	auto d1 = area_range(p1, compare_index);
	auto d2 = area_range(p2, compare_index);
	return d1 - d2;
}

bool is_skill(unsigned char v) {
	return v >= FirstSkill && v <= LastSkill;
}

static int get_bonus(magicn v) {
	return 0;
}

int get_experience_need(int level) {
	return (level * (level - 1) / 2) * 1000;
}

static void update_derived() {
	player->hits_maximum = player->abilities[Hits];
	player->hits_maximum += player->get(BaseHitPoints);
	player->hits_maximum += player->get(AdditionalHitPoints);
	player->mana_maximum = player->abilities[Mana];
	player->mana_maximum += player->get(BaseManaPoints);
	player->mana_maximum += player->get(AdditionalManaPoints);;
}

void add_value(abilityn v, int value, int minimum, int maximum) {
	value += player->abilities[v];
	if(value > maximum)
		value = maximum;
	else if(value < minimum)
		value = minimum;
	player->abilities[v] = (char)value;
}

static void apply_boost(variant v) {
	switch(v.type) {
	case Ability: player->add((abilityn)v.value, 5); break;
	case Feat: player->featable::set((featn)v.value); break;
	case Spell: player->spellable::set((effectn)v.value); break;
	default: break;
	}
}

static void apply_cursed(variant v) {
	switch(v.type) {
	case Ability: player->add((abilityn)v.value, -10); break;
	case Feat: player->featable::set((featn)v.value); break;
	case Spell: player->spellable::set((effectn)v.value); break;
	default: break;
	}
}

static void apply_boost(variant v, magicn magic) {
	if(!v)
		return;
	switch(magic) {
	case Cursed: apply_cursed(v); break;
	default: apply_boost(v); break;
	}
}

static void update_wear(itemn type, magicn magic) {
	switch(type) {
	case ClothesFancy: add_value(Wits, 1); break;
	case ClothesUgly: add_value(Wits, -1); break;
	case ShieldLarge: add_value(BlockRanged, 1); break;
	case ShieldTower: add_value(BlockRanged, 2); break;
	default: break;
	}
}

static void update_wear_items() {
	for(auto& e : player->wears) {
		if(!e)
			continue;
		if(e.identified)
			apply_boost(e.getpower(), e.magic);
		update_wear(e.type, e.magic);
	}
}

static void update_abilities() {
	static wearn equipments[] = {Torso, Backward, MeleeDefence, Head, Girdle, Elbows, Gloves, Legs};
	if(player->is(Stunning)) {
		add_value(Dexterity, -20);
		add_value(WeaponSkill, -10);
		add_value(BalisticSkill, -10);
	}
	// Drained
	add_value(Strenght, -player->abilities[StrenghtDrained], 1);
	add_value(Dexterity, -player->abilities[DexterityDrained], 1);
	add_value(Wits, -player->abilities[WitsDrained], 1);
	// Weapon skill
	add_value(WeaponSkill, player->wears[Torso].attack());
	add_value(WeaponSkill, player->wears[MeleeWeapon].attack());
	add_value(WeaponSkill, player->wears[MeleeDefence].attack());
	add_value(BalisticSkill, player->wears[RangedWeapon].attack());
	// Armor
	add_value(Armor, player->get(AdditionalArmor));
	for(auto w : equipments)
		add_value(Armor, player->wears[w].armor());
	// Block
	add_value(Block, player->wears[MeleeWeapon].block());
	for(auto w : equipments)
		add_value(Block, player->wears[w].block());
	// Parry bonuses
	add_value(Parry, player->wears[MeleeWeapon].parry());
	for(auto w : equipments)
		add_value(Parry, player->wears[w].parry());
	// Spells and other effects
	if(player->is(MageArmor))
		add_value(Armor, 2);
	if(player->is(MageShield)) {
		add_value(Block, 3);
		add_value(BlockRanged, 3);
	}
	if(player->is(BloodLust)
		|| (player->is(Rage) && player->hits > 0 && player->hits <= player->hits_maximum / 2)) {
		add_value(Damage, 2);
		add_value(WeaponSkill, 10);
	}
}

void create_finish() {
	player->hits = player->hits_maximum;
	player->mana = player->mana_maximum;
	player->abilities[Faith] = player->get(FaithMaximum);
}

static void copy_stats(statable& v1, const statable& v2, abilityn from, abilityn to) {
	memcpy(v1.abilities + from, v2.abilities + from, (to - from + 1) * sizeof(v1.abilities[0]));
}

static void update_boost_effect() {
	if(!bsdata<creature>::have(player))
		return;
	short unsigned parent = getbsi(player);
	for(auto& e : bsdata<enchanti>()) {
		if(e && e.parent == parent)
			apply_boost(e.value);
	}
}

abilityn get_skill_base(abilityn v) {
	switch(v) {
	case Alchemy: case Alertness: case Literacy:
	case Haggling: case Survival:
	case History: case Religion: case Herbalism: case Metallurgy: case Gemcutting:
	case FoodReservation:
		return Wits;
	default:
		return Dexterity;
	}
}

static void update_skills() {
	add_value(WeaponSkill, player->get(BaseDexteritySkill));
	add_value(BalisticSkill, player->get(BaseDexteritySkill));
	for(auto i = FirstSkill; i <= LastSkill; i = (abilityn)(i + 1)) {
		auto base = get_skill_base(i);
		if(base == Wits)
			add_value(i, player->get(BaseWitsSkill), 0);
		else
			add_value(i, player->get(BaseDexteritySkill), 0);
	}
}

void update_player() {
	copy_stats(*player, player->basic, Strenght, Mana);
	memcpy(player->data, player->basic.data, sizeof(player->basic.data));
	memset(player->spellable::spells, 0, sizeof(player->spellable::spells));
	update_boost_effect();
	update_abilities();
	update_wear_items();
	update_derived();
	update_skills();
}

static void permanent_effect(variant v) {
	switch(v.type) {
	case Ability: player->raise((abilityn)v.value); break;
	case Feat: player->featable::set((featn)v.value); break;
	case Monster: player->companion = (monstern)v.value; break;
	case Spell: player->known.set((effectn)v.value); break;
	case Item: player->inheritance = (itemn)v.value; break;
	default: break;
	}
}

static void player_story() {
	auto b = get_story_index(player->type, player->background) * 40;
	for(auto i = 0; i < 4; i++) {
		player->story[i] = b + xrand() % 10;
		permanent_effect(story_effect[player->story[i]]);
		b += 10;
	}
}

void update_player_full_hits() {
	auto full_hits = (player->hits == player->hits_maximum);
	auto full_mana = (player->mana == player->mana_maximum);
	update_player();
	if(full_hits)
		player->hits = player->hits_maximum;
	if(full_mana)
		player->mana = player->mana_maximum;
}

static unsigned char get_name_index(monstern race) {
	switch(race) {
	case Dwarf: case Drakeling: return 1;
	case Elf: case DarkElf: case HighElf: case MistElf: return 2;
	case Ork: case Troll: case Ratling: return 3;
	default: return 0;
	}
}

static bool exist_name(unsigned char name_id) {
	for(auto& e : bsdata<creature>()) {
		if(e && e.custom_name == name_id)
			return true;
	}
	return false;
}

static namen unique_name(monstern race, int modifier) {
	adat<unsigned char, 256> source;
	auto b = get_name_index(race) * 50;
	for(unsigned char i = 0 + modifier; i < 50; i += 2) {
		if(exist_name(i + b))
			continue;
		source.add(i + b);
	}
	return (namen)source.random();
}

void random_name() {
	player->custom_name = unique_name(get_race(player->type), player->isfemale() ? 1 : 0);
}

bool is_free_no_creature(short unsigned index) {
	if(!is_free(area->tiles[index], false))
		return false;
	if(!is_free(area->features[index], false))
		return false;
	if(find_creature(index))
		return false;
	return true;
}

static item* find_item(creature* player, itemn type, magicn magic, int identified) {
	for(auto& e : player->wears) {
		if(e.type == type && e.magic == magic && e.identified == identified)
			return &e;
	}
	auto index = getbsi(player);
	for(auto& e : bsdata<itemlay>()) {
		if(e.area_index == 0xFFFF && e.index == index && e.type == type && e.magic == magic && e.identified == identified)
			return &e;
	}
	return 0;
}

static creature* find_companion(creature* player, monstern type) {
	auto index = getbsi(player);
	for(auto& e : bsdata<creature>()) {
		if(e && e.boss_id == index && e.type == type)
			return &e;
	}
	return 0;
}

static void update_legacy() {
	if(player->inheritance && !find_item(player, player->inheritance, Blessed, 1)) {
		item it(player->inheritance);
		it.identified = 1;
		it.create(100, 0, 100);
		player->equip(it);
	}
	if(player->boss_id == 0xFFFF && player->companion && !find_companion(player, player->companion)) {
		pushvalue<player> push;
		auto index = getbsi(player);
		create_creature(player->companion);
		if(player)
			player->boss_id = index;
	}
}

bool area_monsters_present(short unsigned i1, int radius, monstern type) {
	update_creatures();
	for(auto p : creatures) {
		if(!(*p) || !p->is(Local))
			continue;
		if(area_range(i1, p->index) > radius)
			continue;
		if(type && !p->is(type))
			continue;
		return true;
	}
	return false;
}

void create_creature(monstern type) {
	player = bsdata<creature>::addz();
	if(!player)
		return; // Creature's don't create anymore. Reaching limit. This is correct.
	player->clear();
	player->type = random(type);
	player->render = RenderCreature;
	player->priority = 10;
	player->area_index = current_area;
	player->index = Blocked;
	player_apply(player->type);
	update_player();
	create_finish();
}

void create_creature(monstern race, backgroundn background, int level) {
	create_creature(race);
	if(!player)
		return;
	// Heroic abilities
	player->basic.abilities[WeaponSkill] += 5;
	player->basic.abilities[BalisticSkill] += 5;
	player->basic.abilities[Hits] += 10;
	// Heroic template
	player_story();
	update_legacy();
	player_apply(background);
	update_player_full_hits();
	random_name();
	player->experience = get_experience_need(level);
	check_level_up();
	// Maximum faith on start
	player->set(Faith, player->get(FaithMaximum));
}

void create_creature(short unsigned index_position, monstern type) {
	player = 0;
	index_position = area_free(index_position, is_free_no_creature);
	if(index_position == 0xFFFF)
		return;
	create_creature(type);
	if(!player)
		return;
	player->setindex(index_position);
}

void create_monster(short unsigned index, monstern type, bool enemy, bool only_if_no_other) {
	pushvalue<player> push;
	create_creature(index, type);
	if(!player)
		return; // Monster don't create anymore. Reaching limit. This is correct.
	player->set(Local);
	if(enemy)
		player->set(Enemy);
}

void create_minion(short unsigned index, monstern type) {
	if(!player)
		return;
	pushvalue<player> push;
	create_creature(index, type);
	if(!player)
		return; // Monster don't create anymore. Reaching limit. This is correct.
	player->set(Local);
	if(push.value->is(Enemy))
		player->set(Enemy);
	player->boss_id = getbsi(push.value);
}

static itemlay* next_item(itemlay* previous) {
	if(!previous)
		return bsdata<itemlay>::elements;
	else if(!bsdata<itemlay>::have(previous))
		return 0;
	else
		return previous + 1;
}

item* creature::nextitem(item* previous) const {
	auto index = getbsi(this);
	for(itemlay* p = next_item(previous ? static_cast<itemlay*>(previous) : 0); p; p = next_item(p)) {
		if(!p->operator bool())
			continue;
		if(p->area_index != 0xFFFF || p->index != index)
			continue;
		return p;
	}
	return 0;
}

void update_creatures() {
	if(!need_update_creatures)
		return;
	need_update_creatures = false;
	creatures.clear();
	for(auto& e : bsdata<creature>()) {
		// If index==0xFFFF creature hide in this location and not visible
		if(e.ispresent() && e.index != 0xFFFF)
			creatures.add(&e);
	}
}

void select_heroes(collectiona& source) {
	for(auto& e : bsdata<creature>()) {
		if(e && e.ispresent() && !e.is(Local) && !e.isowner() && !e.ishuman())
			source.add(&e);
	}
}

bool is_creature_hidden(const void* object) {
	return ((creature*)object)->index == Blocked;
}

bool is_present(short unsigned i, int radius, monstern type) {
	update_creatures();
	for(auto p : creatures) {
		if(p->type != type)
			continue;
		if(area_range(i, p->index) <= radius)
			return true;
	}
	return false;
}

creature* find_hidden_creature() {
	update_creatures();
	for(auto& e : bsdata<creature>()) {
		if(e.area_index == current_area && e.index == 0xFFFF)
			return &e;
	}
	return 0;
}

int get_heroes_count() {
	update_creatures();
	auto result = 0;
	for(auto& e : bsdata<creature>()) {
		if(e.area_index == current_area && !e.is(Local) && !e.isowner() && !e.ishuman())
			result++;
	}
	return result;
}

creature* find_creature(short unsigned i) {
	update_creatures();
	for(auto p : creatures) {
		if(p->index == i)
			return p;
	}
	return 0;
}

bool is_free(short unsigned i) {
	if(!is_free(area->tiles[i], true))
		return false;
	if(!is_free(area->features[i], false))
		return false;
	return true;
}

static bool consume_item(short unsigned index, itemn type, itemn& result) {
	for(auto& e : bsdata<itemlay>()) {
		if(e && e.area_index == 0xFFFF && e.index == index && e.type == type) {
			result = type;
			e.consume();
			return true;
		}
	}
	return false;
}

static bool use_keys(short unsigned i) {
	if(i >= mps * mps)
		return false;
	auto f = area->features[i];
	auto u = getbsi(player);
	auto t = NoItem;
	switch(f) {
	case DoorLocked:
		if(!consume_item(u, KeyDoor, t)) {
			if(!consume_item(u, KeyDoorChest, t))
				return false;
		}
		player->act(' ', getnm(PlayerOpenLockByKey), getnm(t));
		area->features[i] = OpenedDoor;
		break;
	case ChestLocked:
		if(!consume_item(u, KeyChest, t)) {
			if(!consume_item(u, KeyDoorChest, t))
				return false;
		}
		player->act(' ', getnm(PlayerOpenLockByKey), getnm(t));
		area->features[i] = ChestOpen;
		break;
	default:
		return false;
	}
	return true;
}

static bool use_area(short unsigned i) {
	if(i >= mps * mps)
		return false;
	auto f = area->features[i];
	switch(f) {
	case Door:
		area->features[i] = OpenedDoor;
		player->wait();
		break;
	case DoorLocked: case ChestLocked:
		player->act(' ', "%1.", getnm(MsgLocked));
		player->wait();
		break;
	case Chest:
		area->features[i] = ChestOpen;
		player->act(PlayerOpenChest);
		player->wait();
		break;
	default:
		return false;
	}
	return true;
}

sitei* find_site(apos m) {
	for(auto& e : bsdata<sitei>()) {
		if(!e.ispresent())
			continue;
		if(e.have(m))
			return &e;
	}
	return 0;
}

static void when_enter_site(creature* player, sitei* site) {
	switch(site->type) {
	case LivingStatuesRoom:
		if(site->killed > 0)
			return;
		if(chance(30) && !area_monsters_present(site->center(), 3, AliveStatue)) {
			player->act(' ', getnm(SundellyStatueMakeAlive));
			create_monster(site->center(), AliveStatue, true);
		}
		break;
	}
}

static void update_site(creature* player) {
	auto pc = player->getsite();
	auto pn = find_site(player->index);
	if(pc == pn)
		return;
	if(pn) {
		player->site_id = pn - bsdata<sitei>::elements;
		if(player->ishuman())
			player->act('\n', site_look[pn->type]);
		when_enter_site(player, pn);
	} else
		player->site_id = 0xFFFF;
	player->update();
}

static void pay_action() {
	player->wait(100);
}

static void pay_movement() {
	auto cost = 150 - player->get(Dexterity) - (player->wears[Torso].speed() + player->wears[Legs].speed()) * 5;
	if(!player->is(Fly))
		cost = cost * get_move_cost(area->features[player->index]) / 100;
	if(player->is(FastMove))
		cost /= 2;
	else if(player->is(SlowMove))
		cost *= 2;
	if(cost < 30)
		cost = 30;
	player->wait(cost);
}

static void pay_attack(const item& weapon) {
	auto cost = 150 - weapon.speed() * 5 - player->get(Dexterity) / 4;
	if(player->is(FastAttack))
		cost /= 2;
	else if(player->is(SlowAttack))
		cost *= 2;
	if(cost < 30)
		cost = 30;
	player->wait(cost);
}

void poison_attack(creature* player, int value) {
	if(value <= 0 || player->isdead())
		return;
	if(player->resist(PoisonResistance, PoisonImmunity))
		return;
	player->fixact(PoisonVisual);
	value += player->abilities[Poison];
	if(value >= player->hits_maximum || value >= 120) // Reach maximum hits or maximum poison value
		player->kill();
	else
		player->abilities[Poison] = value;
}

static void acid_attack(creature* player) {
	if(player->resist(AcidResistance))
		return;
	player->add(Corrosion, xrand(1, 3));
}

void illness_attack(creature* player, int value, bool feel) {
	if(value <= 0)
		return;
	if(player->resist(DiseaseResist, DiseaseImmunity))
		return;
	auto v = player->get(Illness) + value;
	if(feel)
		player->act(' ', get_feel(Illness, value));
	if(v >= player->get(Strenght) / 2)
		player->kill();
	else
		player->set(Illness, v);
}

static void damage_player_items(itemn v, int chance_consume, messagen id) {
	auto index = getbsi(player);
	for(auto& e : bsdata<itemlay>()) {
		if(e && e.area_index == 0xFFFF && e.index == index) {
			if(!e.is(v))
				continue;
			if(!chance(chance_consume))
				continue;
			e.consume(id);
		}
	}
}

static void damage_equipment() {
	static wearn order[] = {Torso, Head, MeleeDefence, MeleeWeapon, Legs};
	for(auto w : order) {
		if(!player->wears[w])
			continue;
		if(chance(35))
			continue;
		player->wears[w].consume(ItemMeldDown);
		break;
	}
}

static void dretch_equipment_and_backpack(int count) {
	static wearn order[] = {Torso, Head, MeleeDefence, MeleeWeapon, Legs};
	for(auto w : order) {
		if(!player->wears[w])
			continue;
		if(chance(35))
			continue;
		player->wears[w].consume(ItemMeldDown);
		if(--count <= 0)
			break;
	}
}

static void check_locale_remove() {
	if(!human || player->ishuman() || !player->is(Local))
		return;
	if(human->area_index != player->area_index)
		return;
	auto range = area_range(human->index, player->index);
	if(range <= locale_remove_range)
		return;
	player->clear();
}

static void check_corrosion() {
	if(player->is(Corrosion)) {
		if(!player->resist(AcidResistance)) {
			player->damage(1);
			damage_equipment();
		}
		player->add(Corrosion, -1);
	}
}

static void check_poison() {
	if(player->is(Poison)) {
		if(!player->resist(PoisonResistance) && !player->roll(Strenght))
			player->damage(1);
		player->add(Poison, -1);
	}
}

static abilityn weapon_skill(const item& weapon) {
	if(weapon.geti().wear == RangedWeapon)
		return BalisticSkill;
	return WeaponSkill;
}

static void attack_effect_stun(creature* opponent) {
	if(!opponent->resist(StunResistance))
		opponent->set(Stunning);
}

static void attack_effect_paralize(creature* opponent) {
	if(!opponent->resist(PoisonResistance))
		opponent->set(Paralized);
}

static void attack_effect_drain(creature* opponent, abilityn ability) {
	if(opponent->is(BlessOfDraining)) {
		if(chance(40))
			opponent->remove(BlessOfDraining);
		return;
	}
	if(!opponent->resist(DeathResistance))
		opponent->add(ability, 1);
}

static void attack_effect_disarm(creature* attacker, creature* opponent) {
	if(opponent->wears[MeleeWeapon].isnatural())
		return;
	if(!opponent->roll(Strenght)) {
		drop_item(attacker->index, opponent->wears[MeleeWeapon]);
		opponent->update();
	}
}

static void special_attack(item& weapon, creature* opponent, int& armor, int& damage) {
	if(player->is(VorpalHit, weapon)) {
		if(!opponent->resist(DeathResistance, DeathImmunity)) {
			damage = 10000;
			armor = 0;
		}
	}
	if(!opponent->is(IgnoreArmorPierce)) {
		if(player->is(PierceHit, weapon))
			armor = 0;
		else if(player->is(SlashingHit, weapon))
			armor /= 2;
	}
	if(player->is(MightyHit, weapon))
		damage += 2;
}

static int add_bonus_damage(const creature* player, const creature* enemy, const item& weapon, featn feat, int value, featn resistance) {
	if(!player->is(feat, weapon))
		return 0;
	if(enemy && enemy->resist(resistance))
		return 0;
	return value;
}

static void fix_shoot_ammo() {
	if(!player->isvisible() && !opponent->isvisible())
		return;
	auto ammo = player->wears[Ammunition];
	if(!ammo)
		return;
	auto range = area_range(player->index, opponent->index);
	switch(ammo.type) {
	case Arrow: add_effect(player->position, opponent->position, ShootArrow, 250 * range); break;
	case Bolt: add_effect(player->position, opponent->position, ShootArrow, 250 * range); break;
	default: break;
	}
}

static bool failmsg(messagen id, bool run) {
	if(run)
		player->act(id);
	return false;
}

rangei creature::damage(const item& weapon, const creature* opponent) const {
	auto weapon_ability = weapon_skill(weapon);
	rangei r;
	r.count = weapon.damage();
	r.count += add_bonus_damage(this, opponent, weapon, ColdDamage, 3, ColdResistance);
	r.count += add_bonus_damage(this, opponent, weapon, FireDamage, 3, FireResistance);
	r.start += get(Damage);
	if(weapon.is(MeleeWeapon)) {
		r.start += get(AdditionalDamageMelee);
		r.count += get(AdditionalDamageMaximum);
	}
	return r;
}

static void make_attack(item& weapon, int attack_skill, int damage_percent) {
	if(!opponent)
		return;
	auto weapon_ability = weapon_skill(weapon);
	auto is_melee = (weapon_ability == WeaponSkill);
	auto damage = player->damage(weapon, opponent).roll();
	attack_skill += player->get(weapon_ability);
	if(is_melee) // Only in melee attack reduce attack skill by parry modifier
		attack_skill -= opponent->get(Parry);
	// Hunting bonus
	if(player->istrain(Hunting) && opponent->isanimal()) {
		attack_skill += player->get(BonusAttackAnimals);
		damage += player->get(BonusDamageAnimals);
	}
	// Roll to hit enemy
	if(!chance(irng(attack_skill, 5, 95))) {
		// Retaliate hit
		if(is_melee
			&& opponent->isready()
			&& opponent->is(RetaliateHit, opponent->wears[MeleeWeapon])
			&& chance(50)
			&& !player->rollt(ChanceDodgeBlow))
			player->damage(1);
		return; // Miss by skill
	}
	if(damage_percent)
		damage = damage * damage_percent / 100;
	auto armor = opponent->get(Armor);
	auto critical_hit = player->roll(Dexterity);
	if(critical_hit)
		special_attack(weapon, opponent, armor, damage); // If hit critical
	// Blocking damage melee or ranged (going after ignore armor)
	auto block_damage = opponent->get(Block);
	if(weapon_ability == BalisticSkill)
		block_damage += opponent->get(BlockRanged);
	if(block_damage > 0 && armor < damage) {
		armor += xrand(0, block_damage);
		if(armor >= damage) {
			opponent->fixmsg(getnm(PlayerBlock), 0, GlowGreen);
			return;
		}
	}
	// Special room effect
	if(opponent->is(DeadlyRoom))
		damage *= 2;
	// Cursed weapon miss 50% times
	if(damage > 0 && weapon.is(Cursed) && chance(50)) // Cursed weapon miss half time
		return; // Miss if cursed
	// Only melee attack can be dodged
	if(is_melee && damage > 0 && opponent->rollt(ChanceDodgeBlow)) {
		opponent->fixmsg(getnm(PlayerDodge), 0, GlowGreen);
		return; // Opponent parry damage
	}
	if(player->is(AcidDamage, weapon))
		acid_attack(opponent);
	damage -= armor;
	if(damage > 0) {
		opponent->damage(damage);
		if(!opponent->isdead()) {
			if(player->is(StrongPoison, weapon))
				poison_attack(opponent, xrand(1, 3));
			if(player->is(DeathPoison, weapon))
				poison_attack(opponent, xrand(2, 7));
			if(player->is(DrainStrenght, weapon))
				attack_effect_drain(opponent, StrenghtDrained);
			if(player->is(DisarmingHit, weapon))
				attack_effect_disarm(player, opponent);
			if(critical_hit) {
				opponent->fixact(BloodVisual);
				if(player->is(WeakPoison, weapon))
					poison_attack(opponent, xrand(1, 6));
				if(player->is(CauseIllness, weapon))
					illness_attack(opponent, 1, false);
				if(player->is(BleedingHit, weapon))
					opponent->set(Blooding);
				if(player->is(StunningHit, weapon))
					attack_effect_stun(opponent);
				if(player->is(ColdDamage, weapon)) {
					opponent->add(Freezing, 2);
					area_set(opponent->index, Iced);
				}
				if(player->is(FireDamage, weapon))
					opponent->add(Burning, xrand(1, 2));
				if(player->is(ParalizeHit, weapon))
					attack_effect_paralize(opponent);
			}
		}
	}
	// Each hit have 5% of damage weapon
	if(chance(5))
		weapon.consume();
}

static bool make_attack_missile(bool run) {
	if(!opponent || !player)
		return failmsg(MsgNoTargets, run);
	if(!player->wears[RangedWeapon])
		return failmsg(MsgNoRangedWeapon, run);
	auto ammo = player->wears[RangedWeapon].ammo();
	if(ammo) {
		if(player->wears[Ammunition].type != ammo)
			return failmsg(MsgNoAmmo, run);
	}
	auto target_index = opponent->index;
	apos target_pos = target_index;
	apos player_pos = player->index;
	if(!line_los(target_pos.x, target_pos.y, player_pos.x, player_pos.y, is_free_light))
		return false;
	if(run) {
		fix_shoot_ammo();
		make_attack(player->wears[RangedWeapon], 0, 100);
		pay_attack(player->wears[RangedWeapon]);
		if(ammo) {
			player->wears[Ammunition].consume();
			if(chance(20))
				drop_item(target_index, ammo);
		}
	}
	return true;
}

void player_shoot() {
	make_attack_missile(true);
}

static void attack_throw(int bonus) {
}

static bool player_interact(short unsigned i, directionn d) {
	auto p = find_creature(i);
	if(!p)
		return false;
	pushvalue<opponent> push(p);
	if(opponent->isenemy(player)) {
		player->fixact(d);
		make_attack(player->wears[MeleeWeapon], 0, 100);
		pay_attack(player->wears[MeleeWeapon]);
	} else if(!player->ishuman())
		pay_movement(); // NPC vs NPC/Player just pass their turn
	else if(opponent->isowner()) {
		player->fixact(d);
		opponent->wait();
		if(chance(40) && opponent->canspeak())
			opponent->say(DontPushMePlaceOwner);
		pay_movement();
	} else {
		auto pt = opponent->index;
		opponent->index = player->index;
		opponent->wait();
		update_site(opponent);
		player->index = pt;
		update_site(player);
		if(d100() < 40 && opponent->canspeak())
			opponent->say(DontPushMe);
		pay_movement();
	}
	return true;
}

static bool free_move_owner(short unsigned i1) {
	if(player->isowner()) {
		auto i = player->site_id;
		auto p = find_site(i1);
		if(!p || getbsi(p) != i)
			return false;
	}
	return true;
}

static directionn get_player_move() {
	directionn directions[] = {North, South, West, East};
	zshuffle(directions, lenghtof(directions));
	for(auto d : directions) {
		auto i1 = to(player->index, d);
		if(i1 == Blocked || !is_free(i1))
			continue;
		if(!free_move_owner(i1))
			continue;
		return d;
	}
	return Center;
}

static bool check_leave_area(directionn direction) {
	if(area->level != 0)
		return false;
	auto border = area_border(player->index);
	if(border == Center || border != direction)
		return false;
	auto np = to(area->index, direction);
	if(np == 0xFFFF)
		return false;
	if(player->ishuman()) {
		if(confirm(getnm(ConfirmLeaveArea))) {
			auto d1 = round(direction, South);
			auto i1 = area_border(player->index, d1);
			area_enter(np, 0, i1);
		}
	}
	pay_action();
	return true;
}

static void player_examine_items() {
	if(!player->ishuman())
		return;
	update_items();
	collectionv<item> source;
	for(auto p : items) {
		if(p->ispresent() && p->index == player->index)
			source.add(p);
	}
	if(!source)
		return;
	print(getnm(ItemLayHere));
	auto index = 0;
	for(auto p : source) {
		if(index > 0) {
			if(index == source.count - 1)
				print(getnm(And));
			else
				printv(0, ", ", 0);
		}
		print(p->namefull());
		index++;
	}
	printv(0, ".", 0);
}

static bool check_stairs_interact(directionn d) {
	auto i1 = to(player->index, d);
	if(i1 == Blocked)
		return false;
	auto f = area->features[i1];
	switch(f) {
	case StairsDown:
		console_clear();
		if(!confirm(getnm(ConfirmGoingDown)))
			return true;
		area_enter(area->index, area->level + 1, IndexStairsUp, 0);
		break;
	case StairsUp:
		console_clear();
		if(!confirm(getnm(ConfirmGoingUp)))
			return true;
		area_enter(area->index, area->level - 1, IndexStairsDown, 0);
		break;
	default:
		return false;
	}
	return true;
}

static abox around(short unsigned i, int r) {
	if(i == Blocked)
		return {};
	apos m = i;
	auto x1 = m.x - r;
	if(x1 < 0)
		x1 = 0;
	auto x2 = m.x + r;
	if(x2 > mps - 1)
		x2 = mps - 1;
	auto y1 = m.y - r;
	if(y1 < 0)
		y1 = 0;
	auto y2 = m.y + r;
	if(y2 > mps - 1)
		y2 = mps - 1;
	return {x1, y1, x2 - x1 + 1, y2 - y1 + 1};
}

static rangei snake_count() {
	if(area->level >= 7)
		return {2, 4};
	else if(area->level >= 5)
		return {2, 3};
	else if(area->level >= 3)
		return {1, 2};
	return {1};
}

static void traps_interact() {
	auto i = player->index;
	auto f = area->features[i];
	if(!is_trap(f))
		return;
	if(!area_is(i, Hidden)) {
		if(player->roll(ChanceDodgeVisibleTraps))
			return;
	} else {
		area_remove(i, Hidden);
		player->act(PlayerFoundTrap);
		if(player->roll(ChanceDodgeTraps))
			return;
	}
	switch(f) {
	case Pit:
		player->damage(xrand(4, 8));
		player->act(PlayerDropInPit);
		player->set(NeedClimb);
		break;
	case AcidTrap:
		player->damage(xrand(1, 4), AcidResistance);
		player->add(Corrosion, xrand(2, 3));
		if(chance(30))
			area->features[i] = NoFeature;
		break;
	case GasTrap:
		poison_attack(player, xrand(1, 3));
		break;
	case SnakeTrap:
		for(auto n = snake_count().roll(); n > 0; n--)
			create_monster(i, LargeSnake, true);
		area->features[i] = NoFeature;
		break;
	case FireTrap:
		area_damage(around(player->index, 1), 6, FireResistance);
		break;
	default:
		break;
	}
}

static bool check_climb() {
	if(player->is(NeedClimb)) {
		if(!player->roll(ChanceClimbPit)) {
			player->fixact();
			player->act(PlayerStickInPit);
			player->wait();
			return false;
		}
		player->remove(NeedClimb);
	}
	return true;
}

static bool check_web() {
	if(area_is(player->index, Webbed)) {
		if(player->is(IgnoreWeb))
			return true; // Not affected by web.
		if(player->roll(ChanceFreeMovement))
			area_remove(player->index, Webbed);
		else {
			player->fixact();
			player->wait();
			return false;
		}
	}
	return true;
}

static bool check_swimming() {
	auto i = player->index;
	if(i == Blocked)
		return true;
	auto t = area->tiles[i];
	if(t >= FirstWater && t <= LastWater) {
		if(!player->roll(ChanceSwimWater)) {
			// Drown effect
			auto effect = 1 + player->get(Armor) + player->get(Block);
			player->damage(xrand(1, effect));
		}
	}
	return true;
}

void player_move(directionn d) {
	player->look(d);
	auto i1 = to(player->index, d);
	if(!check_web())
		return;
	if(!check_swimming())
		return;
	if(!check_climb())
		return;
	if(check_leave_area(d))
		return;
	if(check_stairs_interact(d))
		return;
	if(player_interact(i1, d))
		return;
	if(use_keys(i1)) {
		player->fixact();
		player->wait();
		return;
	}
	if(use_action_by_tool(i1))
		return;
	if(i1 == Blocked || !is_free(i1)) {
		player->fixact();
		if(use_area(i1))
			player->wait();
		return;
	}
	player->index = i1;
	player_examine_items();
	pay_movement();
	update_site(player);
	traps_interact();
}

static bool is_free_light_set(short unsigned i) {
	area_set(i, Visible);
	area_set(i, Explored);
	if(area_is(i, Darkened))
		return false;
	if(!is_free(area->tiles[i], true))
		return false;
	if(!is_free(area->features[i], false))
		return false;
	return true;
}

bool is_free_light(short unsigned i) {
	if(area_is(i, Darkened))
		return false;
	if(!is_free(area->tiles[i], true))
		return false;
	if(!is_free(area->features[i], false))
		return false;
	return true;
}

void update_los() {
	for(short unsigned i = 0; i < mps * mps; i++) {
		area_remove(i, Visible);
		if(area_is(i, Darkened))
			area_remove(i, Explored);
	}
	if(human)
		area_los(human->index, player->getlos(), is_free_light_set);
}

static void nullify_elements(abilityn v1, abilityn v2) {
	if(player->is(v1) && player->is(v2)) {
		player->set(v1, 0);
		player->set(v2, 0);
	}
}

static void nullify_elements(featn v1, featn v2) {
	if(player->is(v1) && player->is(v2)) {
		player->remove(v1);
		player->remove(v2);
	}
}

static void nullify_elements() {
	nullify_elements(Burning, Freezing);
	nullify_elements(FastAttack, SlowAttack);
	nullify_elements(FastMove, SlowMove);
}

static void check_blooding() {
	if(player->is(Blooding)) {
		player->damage(1);
		area_set(player->index, Blood);
		if(!player->is(BleedingPlace) && player->roll(Strenght))
			player->remove(Blooding);
	}
}

static void check_stun() {
	if(player->is(Stunning)) {
		if(player->resist(StunResistance) || player->roll(Strenght))
			player->remove(Stunning);
	}
}

static bool check_paralize() {
	if(player->is(Paralized)) {
		if(player->resist(PoisonResistance) || player->roll(Strenght))
			player->remove(Paralized);
		player->wait();
		return false;
	}
	return true;
}

static void check_illness_effect() {
	if(!player->is(Illness))
		return;
	auto minimal_hp = player->hits_maximum / 3;
	if(player->hits > minimal_hp)
		player->damage(1);
}

static void check_illness_cure() {
	if(player->abilities[Illness] > 0) {
		if(player->resist(DiseaseResist, DiseaseImmunity) || player->roll(Strenght))
			player->abilities[Illness]--;
		else if(chance(20))
			illness_attack(player, 1, false); // Disease have 20% chance to progress
	}
}

static void check_recovery(short& result, short maximum, abilityn v, int bonus) {
	if(result < maximum) {
		if(player->roll(v, bonus))
			result++;
	}
}

static void check_recovery(short& result, short maximum) {
	if(result < maximum)
		result++;
}

static void detect_hidden_objects() {
	indexa source;
	source.select(player->index, imin(player->getlos(), 2));
	source.match(Hidden, true);
	source.match(Visible, true);
	source.shuffle();
	// Secrect doors
	for(auto i : source) {
		auto f = area->features[i];
		if(f == DoorHidden) {
			if(!player->roll(ChanceFindSecretDoor))
				continue;
			area_remove(i, Hidden);
			area_set(i, Door);
			player->act(PlayerFoundSecretDoor);
			player->experience += 10;
			break;
		} else if(is_trap(f)) {
			if(!player->roll(ChanceFindTraps))
				continue;
			area_remove(i, Hidden);
			player->act(PlayerFoundTrap);
			player->experience += 5;
			break;
		}
	}
}

static void check_burning() {
	if(player->is(Burning)) {
		if(!player->resist(FireResistance, FireImmunity))
			player->damage(xrand(1, 3));
		player->add(Burning, -1);
	}
}

static void check_freezing() {
	if(player->is(Freezing)) {
		if(!player->resist(ColdResistance, ColdImmunity)) {
			player->wait(100);
			damage_player_items(BluePotion, 30, ItemBreakOut);
			damage_player_items(GreenPotion, 20, ItemBreakOut);
			damage_player_items(RedPotion, 15, ItemBreakOut);
		}
		player->add(Freezing, -1);
	}
}

static void select(collection& result, const spellable& known) {
	allowed_spells.clear();
	for(auto i = FirstSpell; i <= LastSpell; i = effectn(i + 1)) {
		if(known.is(i))
			allowed_spells.add(i);
	}
}

static bool is_enough_mana(unsigned char v) {
	auto mana = get_mana(effectn(v));
	return player->mana >= mana;
}

static bool is_enemy(const void* object) {
	return player->isenemy((creature*)object);
}

static bool is_visible(const void* object) {
	return ((creature*)object)->isvisible();
}

static bool ready_spells(bool combat_spells) {
	select(allowed_spells, player->known);
	allowed_spells.match(is_enough_mana, true);
	if(combat_spells)
		allowed_spells.match(is_spell_combat, true);
	return allowed_spells.operator bool();
}

static void ready_actions() {
	update_creatures();
	compare_index = player->index;
	// Filter visble parcipants
	parcipants.clear();
	for(auto p : creatures) {
		if(area_range(player->index, p->index) <= 4)
			parcipants.add(p);
	}
	parcipants.sort(compare_distace);
	// Filter visble enemies
	enemies = parcipants;
	enemies.match(is_enemy, true);
	enemies.match(is_visible, true); // If human not visible don't anger.
	if(enemies)
		opponent = *enemies.begin();
	else
		opponent = 0;
}

static bool use_items() {
	return false;
}

static void initialize_levelup_skills() {
	memset(levelup_skills, 0, sizeof(levelup_skills));
	levelup_skills[WeaponSkill] = xrand(1, 3);
	levelup_skills[BalisticSkill] = xrand(1, 3);
	levelup_skills[Hits] = xrand(1, 5);
	levelup_skills[Mana] = xrand(2, 5);
	for(auto i = FirstSkill; i <= LastSkill; i = (abilityn)(i + 1)) {
		if(!player->basic.abilities[i])
			continue;
		levelup_skills[i] = xrand(1, 4);
	}
}

static abilityn maximum_levelup_skill() {
	abilityn r = Strenght;
	auto v = 0;
	for(auto n = Strenght; n <= Mana; n = (abilityn)(n + 1)) {
		if(!levelup_skills[n])
			continue;
		if(levelup_skills[n] >= v) {
			if(levelup_skills[n] == v && chance(50))
				continue; // Get some random choice if equal values
			r = n;
			v = levelup_skills[n];
		}
	}
	return r;
}

static bool check_levelup_possible() {
	for(auto n : levelup_skills) {
		if(n)
			return true;
	}
	return false;
}

static void raise_all_known_skills(int count) {
	for(auto i = FirstSkill; i <= LastSkill; i = (abilityn)(i + 1)) {
		if(player->basic.abilities[i]) {
			auto value = count + player->basic.abilities[i];
			if(value > 120)
				value = 120;
			else if(value < 0)
				value = 0;
			player->basic.abilities[i] = value;
		}
	}
}

static void skills_level_up() {
	auto count = 3;
	if(player->is(Human))
		count++;
	if(player->get(Wits) >= 40)
		count++;
	if(player->get(Wits) >= 70)
		count++;
	while(count > 0) {
		if(!check_levelup_possible()) {
			// Jackpot. Your attemp is more that need. Increase all.
			raise_all_known_skills(count);
			break;
		}
		abilityn skill = Strenght;
		if(player->ishuman() && interactive)
			skill = choose_levelup_skill(count);
		else
			skill = maximum_levelup_skill();
		if(!levelup_skills[skill])
			continue;
		player->basic.abilities[skill] += levelup_skills[skill];
		levelup_skills[skill] = 0;
		update_player_full_hits();
		count--;
	}
}

void check_level_up() {
	while(player->experience >= get_experience_need(player->abilities[Level] + 1)) {
		initialize_levelup_skills();
		player->abilities[Level]++;
		skills_level_up();
	}
}

static void random_walk() {
	if(chance(40)) {
		auto d = get_player_move();
		if(d != Center) {
			player_move(d);
			return;
		}
	}
	player->wait(xrand(100, 300)); // All NPC creatures must move not in same time.
}

static bool follow_master() {
	auto boss = player->getboss();
	if(!boss)
		return false;
	if(area_range(boss->index, player->index) < 3)
		return false;
	return player->moveto(boss->index);
}

void make_move() {
	// Recoil form action
	if(player->wait_refresh > 0) {
		player->wait_refresh -= 25;
		return;
	}
	pushvalue<opponent> push_opponent(0);
	pushvalue<site> push_site(player->getsite());
	player->set(EnemyAttacks, 0);
	player->update();
	nullify_elements();
	if(!player->is(Local))
		detect_hidden_objects();
	check_burning();
	check_freezing();
	check_locale_remove();
	if(!player->operator bool())
		return; // Dead from blooding, burning, cold or other bad
	check_human_turn();
	if(!check_paralize())
		return;
	check_level_up();
	ready_actions();
	// check_horror();
	if(player->ishuman()) {
		ready_skills();
		auto last = player->wait_refresh;
		while(last == player->wait_refresh && running_scene())
			choose_player_move();
	} else if(player->getfear()) {
		auto master = player->getfear();
		if(!player->moveaway(master->index))
			pay_action();
	} else if(opponent) {
		if(chance(70) && ready_spells(true)) {
			auto n = (effectn)allowed_spells.random();
			player->cast(n, get_mana(n), get_action_cost(n), true);
		} else if(make_attack_missile(false))
			make_attack_missile(true);
		else if(d100() < 20 && use_items()) {
			// Nothing to do
		} else
			player->moveto(opponent->index);
	} else {
		allowed_spells.match(is_spell_combat, false);
		if(player->move_index != 0xFFFF) { // If move order is active
			if(player->move_index == player->index)
				player->move_index = 0xFFFF;
			else if(!player->moveto(player->move_index))
				player->move_index = 0xFFFF;
		} else if(follow_master()) {
			// Just moved to master
		} else if(player->guard_index != 0xFFFF && player->guard_index != player->index)
			player->move_index = player->index;
		else if(chance(20) && ready_skills())
			use_random_action();
		else if(chance(20) && ready_spells(false)) {
			auto n = (effectn)allowed_spells.random();
			player->cast(n, get_mana(n), get_action_cost(n), true);
		} else if(chance(20) && use_items()) {
			// Just use item
		} else
			random_walk();
	}
	check_blooding();
	check_corrosion();
}

void creature_every_minute() {
	check_stun();
	check_poison();
	check_recovery(player->mana, player->mana_maximum, Wits, 10);
	if(player->is(Boosting))
		check_recovery(player->mana, player->mana_maximum);
	if(player->is(ChargedRoom))
		check_recovery(player->mana, player->mana_maximum);
	if(player->is(Regenerating))
		check_recovery(player->hits, player->hits_maximum);
}

void creature_every_5_minutes() {
}

void creature_every_10_minutes() {
	check_illness_effect();
	if(player->is(Rotting) && chance(60))
		return; // Rotting slow hit recovering
	check_recovery(player->hits, player->hits_maximum, Strenght, 0);
}

void creature_every_hour() {
	check_illness_cure();
}

static int get_experience_reward(const creature* player) {
	static int rewards[] = {
		10, 15, 30, 45, 60, 80, 100, 120, 150, 180,
		225, 275, 350, 450, 650, 900, 1100, 1350, 2000, 2500,
		3000, 3500, 4000, 4500, 5000, 5500, 6000, 6500, 7000, 7500,
		8000, 8500, 9000, 9500, 10000
	};
	auto level = player->get(Level);
	return maptbl(rewards, level);
}

bool creature::minor(abilityn v, int bonus, bool run) {
	if(!bonus)
		return false;
	if(run)
		act(' ', get_feel(v, bonus));
	switch(v) {
	case Level:
		return false;
	case Hits:
		if(bonus > 0) {
			if(hits >= hits_maximum)
				return false;
			if(run)
				heal(bonus);
		} else {
			if(run)
				damage(-bonus);
		}
		break;
	case Mana:
		if(bonus > 0) {
			if(mana >= mana_maximum)
				return false;
			if(run)
				mana += bonus;
		} else {
			if(run) {
				bonus += mana;
				if(bonus < 0)
					bonus = 0;
				mana = bonus;
			}
		}
		break;
	case Illness: case Poison:
		if(abilities[v] <= 0)
			return false;
		if(run)
			add_value(v, -bonus);
		break;
	case Experience:
		if(run)
			experience += xrand(10, 30) * bonus;
		break;
	default:
		if(basic.abilities[v] >= 120)
			return false;
		if(run)
			basic.abilities[v] += bonus;
		break;
	}
	if(run)
		update();
	return true;
}

bool creature::major(abilityn v, int bonus, bool run) {
	if(!bonus)
		return false;
	if(run)
		act(' ', get_feel(v, bonus));
	switch(v) {
	case Level: return false;
	case Illness: case Poison:
		// TODO: immunity to disease or poison?
		return false;
	case Experience:
		if(run)
			experience += xrand(100, 300) * bonus;
		break;
	default:
		if(basic.abilities[v] >= 120)
			return false;
		if(run)
			basic.abilities[v] += bonus;
		break;
	}
	if(run)
		update();
	return true;
}

bool creature::apply(abilityn v, magicn magic, bool run) {
	auto multiply = 1;
	switch(magic) {
	case Artifact:
		if(run)
			minor(v, 1, true);
		break;
	case Cursed:
		if(run)
			minor(v, -1, true);
		break;
	default:
		if(magic == Blessed)
			multiply = 4;
		switch(v) {
		case Hits:
			if(hits >= hits_maximum)
				return false;
			if(run)
				heal(xrand(4, 12) * multiply);
			break;
		case Mana:
			if(mana >= get(Mana))
				return false;
			if(run) {
				mana += xrand(6, 18) * multiply;
				if(mana > mana_maximum)
					mana = mana_maximum;
			}
			break;
		default:
			add_enchant(getbsi(this), v, game.minutes + xrand(60, 120) * multiply);
			break;
		}
		break;
	}
	return true;
}

bool creature::apply(featn v, magicn magic, bool run) {
	if(is(v))
		return false;
	unsigned duration = xrand(Hour, 2 * Hour);
	switch(magic) {
	case Artifact: duration = duration * 10; break;
	case Cursed: break;
	case Blessed: duration = duration * 3; break;
	default: break;
	}
	add_enchant(getbsi(this), v, game.minutes + duration);
	return true;
}

void creature::enchant(featn v, unsigned duration) {
	add_enchant(getbsi(this), v, game.minutes + duration);
}

void creature::clear() {
	remove_order(this);
	memset((void*)this, 0, sizeof(*this));
	index = move_index = guard_index = 0xFFFF;
	area_index = 0xFFFF;
	custom_name = NoName;
	site_id = 0xFFFF;
	boss_id = 0xFFFF;
	charm_id = 0xFFFF;
	fear_id = 0xFFFF;
	if(human == this)
		human = 0;
	need_update_creatures = true;
}

void creature::setindex(short unsigned i) {
	index = i;
	area_index = current_area;
	position = i2s(i);
}

void creature::add(abilityn v, int i) {
	if(v < sizeof(abilities) / sizeof(abilities[0])) {
		i += abilities[v];
		if(i > 120)
			i = 120;
		else if(i < 0)
			i = 0;
		abilities[v] = (char)i;
	} else if(v == Experience)
		experience += i;
}

void creature::update() {
	pushvalue<player> push(this);
	update_player();
}

static void drop_throphy(creature* player, int percent) {
	for(auto& e : player->wears) {
		if(!e || e.isnatural())
			continue;
		if(!chance(percent))
			continue;
		drop_item(player->index, e);
	}
}

static void drop_remains(creature* player, creature* killer) {
	auto percent = 15; // Default chance leave remains
	if(killer)
		percent += killer->get(BonusGainCorpse);
	if(chance(percent)) {
		item it = get_remains(player->type);
		drop_item(player->index, it);
	}
	auto ps = player->getsite();
	if(ps && ps->killed < 250)
		ps->killed++; // Add bodies in this site
}

static void cleanup_owner(short unsigned owner, short unsigned killer) {
	// Cleanup history. Leave only name here.
	auto need_mark_kill = false;
	for(auto& e : bsdata<historyi>()) {
		if(!e)
			continue;
		if(e.owner == owner) {
			e.owner = 0xFFFF;
			need_mark_kill = true;
		}
		if(e.character == owner) {
			e.character = 0xFFFF;
			need_mark_kill = true;
		}
	}
	// Clean up bosses and charmers
	for(auto& e : bsdata<creature>()) {
		if(!e)
			continue;
		if(e.boss_id == owner)
			e.boss_id = 0xFFFF;
		if(e.charm_id == owner)
			e.charm_id = 0xFFFF;
		if(e.fear_id == owner)
			e.fear_id = 0xFFFF;
	}
	remove_enchant(owner); // Remove all effects
	if(need_mark_kill)
		add_history(CharacterKilled, RandomEvent, 0xFFFF, killer);
}

static void check_kill_quest_pass(creature* p) {
	for(auto& e : bsdata<job>()) {
		if(!e || !e.is(QuestKnown))
			continue;
		if(e.type == CaptainNeedKill) {
			if(p->is(e.monster))
				e.passed++;
		}
	}
}

void creature::kill() {
	if(is(BlessOfRessurection)) {
		remove(BlessOfRessurection);
		hits = hits_maximum;
		experience += 50;
		hear(DietySaySaveLife);
		return;
	}
	if(player) {
		cleanup_owner(getbsi(this), getbsi(player));
		if(player->ishuman())
			check_kill_quest_pass(this);
		player->experience += get_experience_reward(this);
	}
	if(d100() < 40)
		area_set(index, Blood);
	fixact(BloodVisual);
	logn(PlayerKilled);
	auto human_killed = ishuman();
	drop_remains(this, player);
	drop_throphy(this, 20);
	clear();
	if(human_killed)
		end_game(LoseKilled);
}

void creature::look(directionn d) {
	sight = d;
	switch(d) {
	case NorthWest:
	case West:
	case SouthWest:
		set(Mirrorred);
		break;
	case NorthEast:
	case East:
	case SouthEast:
		remove(Mirrorred);
		break;
	default:
		break;
	}
}

bool creature::resist(featn resist, featn immunity) const {
	if(!resist)
		return false;
	if(is(immunity))
		return true;
	if(is(resist) && chance(50))
		return true;
	return false;
}

static featn get_immunity(featn v) {
	switch(v) {
	case PoisonResistance: return PoisonImmunity;
	case DiseaseResist: return DiseaseImmunity;
	case AcidResistance: return AcidImmunity;
	case ColdResistance: return ColdImmunity;
	case DeathResistance: return DeathImmunity;
	case FireResistance: return FireImmunity;
	case StunResistance: return StunImmunity;
	default: return DeathImmunity;
	}
}

bool creature::resist(featn v) const {
	return resist(v, get_immunity(v));
}

int creature::getitems(itemn type) const {
	return area_count(0xFFFF, getbsi(this), type);
}

int creature::getlos() const {
	int darkness = area->darkness();
	if(is(DarkVision))
		darkness--;
	if(is(LightSpell))
		darkness -= 2;
	if(darkness > 3)
		darkness = 3;
	else if(darkness < 0)
		darkness = 0;
	return 4 - darkness;
}

bool creature::canhear(short unsigned i) const {
	auto n = get(HearingDistance);
	return area_range(index, i) <= n;
}

const char* creature::name() const {
	return (custom_name == NoName) ? getnm(type) : creature_names[custom_name];
}

creature* wearable::owner() const {
	return bsdata<creature>::get(this);
}

creature* item::owner() const {
	auto p = bsdata<creature>::get(this);
	if(p)
		return p;
	auto pn = bsdata<itemlay>::get(this);
	if(pn && pn->area_index == 0xFFFF)
		return bsdata<creature>::elements + pn->index;
	return 0;
}

wearn item::equiped() const {
	auto p = owner();
	if(!p)
		return Backpack;
	if(p->iswear(this))
		return wearn(this - p->wears);
	return Backpack;
}

creature* creature::getfear() const {
	if(fear_id == 0xFFFF)
		return 0;
	return bsdata<creature>::elements + fear_id;
}

creature* creature::getboss() const {
	creature* p = 0;
	if(boss_id != 0xFFFF)
		p = bsdata<creature>::elements + boss_id;
	if(charm_id != 0xFFFF)
		p = bsdata<creature>::elements + charm_id;
	return p;
}

sitei* creature::getsite() const {
	if(site_id == 0xFFFF)
		return 0;
	return bsdata<sitei>::elements + site_id;
}

bool creature::isvisible() const {
	return area_is(index, Visible);
}

void creature::act(messagen v) const {
	act(' ', getnm(v));
}

void logs(char separator, const char* format, ...) {
	XVA_FORMAT(format);
	printv(separator, format, format_param);
}

void logs(messagen v) {
	logs(' ', getnm(v));
}

void creature::act(char separator, const char* format, ...) const {
	if(!ispresent() || !area_is(index, Visible))
		return;
	XVA_FORMAT(format);
	pushvalue<stringvar_gender> push_gender(is(Female) ? 0 : 1);
	pushvalue<stringvar_name> push_name(name());
	printv(separator, format, format_param);
}

bool creature::moveto(short unsigned ni) {
	clear_path();
	block_tiles(is(Fly));
	block_features(false);
	block_creatures(this);
	make_wave(ni, index);
	auto d = move_lower(index, ni);
	if(d == Center)
		return false;
	pushvalue<player> push(this);
	player_move(d);
	return true;
}

bool creature::moveaway(short unsigned ni) {
	clear_path();
	block_tiles(is(Fly));
	block_features(false);
	block_creatures(this);
	make_wave(ni, index);
	auto d = move_greater(index, ni);
	if(d == Center)
		return false;
	pushvalue<player> push(this);
	player_move(d);
	return true;
}

bool creature::roll(abilityn v, int bonus) const {
	return chance(get(v) + bonus);
}

bool creature::rollt(formulan v) const {
	return istrain(formulas[v].ability) && chance(get(v));
}

bool creature::roll(formulan v) const {
	return chance(get(v));
}

bool creature::roll(formulan v, int bonus) const {
	return chance(get(v) + bonus);;
}

void creature::damage(int v) {
	if(v <= 0)
		return;
	fixmsg("-%1i", v, GlowRed);
	hits -= v;
	if(hits <= 0)
		kill();
	else if(is(BlessOfHits) && hits <= hits_maximum / 4) {
		remove(BlessOfHits);
		hits = hits_maximum;
		hear(DietySayIntervention);
	}
}

void creature::say(tipn v) const {
	auto pn = game_tips + v;
	if(pn)
		player->say(pn->names[xrand() % pn->count]);
}

void creature::say(const char* format, ...) const {
	if(!isvisible())
		return;
	XVA_FORMAT(format)
		println("[%1:] \"", name());
	printv(0, format, format_param);
	printv(0, "\"", 0);
}

void creature::hear(messagen header, const char* format, const char* format_param) const {
	if(!ishuman())
		return;
	pushvalue<stringvar_gender> push_gender(is(Female) ? 0 : 1);
	pushvalue<stringvar_name> push_name(name());
	print(getnm(header));
	print(": \"");
	printv(0, format, format_param);
	print("\"");
}

void creature::hear(speechn id) const {
	hear(PlayerHearVoice, getnm(speechn(id * 3 + xrand() % 3)), 0);
}

void creature::say(speechn v) const {
	say(getnm(speechn(v * 3 + xrand() % 3)));
}

bool creature::is(monstern v) const {
	if(type == v)
		return true;
	if(get_race(type) == v)
		return true;
	if(v >= FirstRandomMonster)
		return is_inside(type, v);
	return false;
}

bool creature::is(siten v) const {
	auto p = getsite();
	if(!p)
		return false;
	return p->type == v;
}

bool creature::isanimal() const {
	auto t = get_race(type);
	return t == Wolf || t == Boar || t == Bear || t == Racoon || t == Rabbit;
}

bool creature::isowner() const {
	if(site_id == 0xFFFF)
		return false;
	return bsdata<sitei>::elements[site_id].owner == getbsi(this);
}

static bool drink_potion(item& it, bool run) {
	auto type = it.type;
	auto power = it.getpower();
	auto magic = it.magic;
	if(run) {
		player->act(' ', getnm(PlayerDrink), getnm(type));
		it.clear();
	}
	switch(power.type) {
	case Ability: return player->apply((abilityn)power.value, magic, run);
	case Feat: return player->apply((featn)power.value, magic, run);
	default: return false;
	}
}

static void read_effect(effectn v) {
	if(!player->known.is(v)) {
		player->act(' ', getnm(TomeLearnSpell), getnm(v));
		player->known.set(v);
	} else {
		static abilityn effect[] = {Mana, Mana, Experience};
		player->major(maprnd(effect), 1, true);
	}
}

static bool read_tome(item& it, bool run) {
	static abilityn bad_effect[] = {Mana, Mana, Hits};
	auto power = it.getpower();
	if(!power)
		return false;
	if(run) {
		auto magic = it.magic;
		auto item_type = it.type;
		player->act(' ', getnm(PlayerReadTome), getnm(item_type));
		if(player->roll(ChanceReadTome)) {
			switch(power.type) {
			case Ability: player->major((abilityn)power.value, 1, true); break;
			case Spell: read_effect((effectn)power.value); break;
				// Gain experience
				// Change alignment
			default: break;
			}
		} else if(magic == Cursed) {
			// Cursed tome lower ability
			if(chance(60))
				player->minor(maprnd(bad_effect), -1, true);
			else if(power.type == Ability)
				player->minor((abilityn)power.value, -1, true);
			else
				player->act(TomeLearnNothing);
		} else {
			if(chance(20))
				player->minor(maprnd(bad_effect), -1, true);
			else
				player->act(TomeLearnNothing);
		}
		it.consume(TomeReaded);
		player->spend(xrand(20, 40));
	}
	return true;
}

static bool eat_edible(item& it, bool run) {
	auto chance_disease = 0;
	auto chance_poison = 0;
	auto chance_raise_ability = 0;
	auto add_hits = 0;
	auto taste = TasteNormal;
	abilityn ability = Strenght;
	player->act(' ', getnm(PlayerEat), it.name());
	switch(it.type) {
	case BloodyRemains:
		chance_poison += 20;
		if(player->is(Goblin) || player->is(Troll))
			chance_disease += 10;
		else if(player->is(Dwarf) || player->is(Ratling))
			chance_disease += 30;
		else {
			chance_poison += 30;
			chance_disease += 40;
		}
		add_hits += xrand(1, 3);
		break;
	case Meat:
		add_hits += xrand(1, 4);
		chance_disease += 10;
		chance_poison += 30;
		chance_raise_ability += 3;
		break;
	case CoockedMeat:
		add_hits += xrand(1, 6);
		chance_poison += 10;
		chance_raise_ability += 3;
		break;
	case SaltedMeat:
		add_hits += xrand(1, 3);
		chance_poison += 15;
		chance_raise_ability += 5;
		break;
	case Apple:
		add_hits += xrand(1, 2);
		chance_raise_ability += 8;
		break;
	case Ration:
		add_hits += xrand(2, 7);
		break;
	case IronRation:
		add_hits += xrand(5, 12);
		break;
	case Bread:
		add_hits += xrand(1, 6);
		chance_raise_ability += 4;
		break;
	case SpiderBread:
		add_hits += xrand(1, 6);
		if(player->is(Dwarf) || player->is(DarkElf))
			add_hits += 2;
		else
			chance_poison += 10;
		chance_raise_ability += 4;
		break;
	case ElvenBread:
		add_hits += xrand(2, 7);
		chance_raise_ability += 6;
		break;
	default:
		break;
	}
	if(chance_raise_ability >= 5)
		taste = TasteGood;
	if(chance(chance_disease) && !player->resist(DiseaseResist)) {
		taste = TasteBad;
		player->add(Illness, 1); // Catch disease
	}
	if(chance(chance_poison) && !player->resist(PoisonResistance)) {
		taste = TasteBad;
		player->add(Poison, 1); // Catch poison
	}
	player->heal(add_hits);
	player->act(taste);
	if(chance(chance_raise_ability))
		player->major(ability, 1, true);
	it.consume();
	return true;
}

static abilityn get_effect(itemn v) {
	switch(v) {
	case AlrauniaAntidote: return Poison;
	case CurariaMancox: return Illness;
	case MorgiaRoot: case PepperPetal: case Spenseweed: return Hits;
	case DevilsRose: return Wits;
	case DemonDaisy: return Dexterity;
	default: return Mana;
	}
}

static void use_herb_effect(itemn v) {
	auto effect = get_effect(v);
	if(player->roll(ChanceCorrectlyUseHerb))
		player->minor(effect, 1, true);
	else if(chance(50)) {
		static abilityn effects[] = {Mana, Mana, Hits, Hits, Poison, Illness};
		player->minor(maprnd(effects), 1, true);
	} else
		player->act(PlayerFeelNothingSpecial);
}

static bool eat_herb(item& v, bool run) {
	if(!player->minor(get_effect(v.type), 1, false))
		return false;
	if(run)
		use_herb_effect(v.type);
}

static bool use_enchant(item& it, effectn value, unsigned minutes, bool run) {
	if(!run) // Only test, then enchant with different durations
		return player->apply(value, run);
	player->enchant(value, minutes);
	it.consume();
	return true;
}

static bool rod_use(item& it, bool run) {
	auto power = it.getpower();
	if(!power)
		return false;
	if(power.type == Spell) {
		if(!player->cast((effectn)power.value, 0, 0, run))
			return false;
	} else
		return false;
	if(run) {
		if(chance(40)) // Rods are used longer
			it.consume(ItemUseLastCharge);
		player->wait();
	}
	return true;
}

static bool scroll_use(item& it, bool run) {
	auto power = it.getpower();
	if(!power)
		return false;
	auto magic = it.magic;
	if(run)
		player->act(PlayerReadScroll);
	switch(power.type) {
	case Spell: if(!scroll_effect((effectn)power.type, magic, run)) return false; break;
	case Feat: if(!scroll_effect((featn)power.type, magic, run)) return false; break;
	default: return false;
	}
	if(run) {
		it.clear();
		player->wait();
	}
	return true;
}

bool item::use(bool run) {
	switch(type) {
	case RedPotion: case BluePotion: case GreenPotion:
		return drink_potion(*this, run);
	case Ration: case Apple: case BloodyRemains:
	case Meat: case CoockedMeat: case SaltedMeat:
	case ElvenBread: case SpiderBread: case Bread:
		return eat_edible(*this, run);
	case RedTome: case BlueTome: case GreenTome:
		return read_tome(*this, run);
	case RedRod: case BlueRod: case GreenRod:
		return rod_use(*this, run);
	case ScrollLow: case ScrollMedium: case ScrollHigh:
	case ScrollVeryHigh: case ScrollPowerful:
		return scroll_use(*this, run);
	case Torch: return use_enchant(*this, LightSpell, 30, run);
	default: return false;
	}
}

bool item::use(itemn type, int& need_count) {
	if(need_count <= 0)
		return false;
	if(!is(type))
		return false;
	if(countable()) {
		if(count <= need_count) {
			need_count -= count;
			clear();
		} else {
			count -= need_count;
			need_count = 0;
		}
	} else {
		need_count--;
		clear();
	}
	return true;
}

void creature::enchant(effectn spell, unsigned duration) {
	fixmsg(getnm(spell), 0, GlowGreen);
	add_enchant(getbsi(this), spell, game.minutes + duration);
	update();
}

void creature::heal(int v) {
	if(v <= 0)
		return;
	auto last_hits = hits;
	v += hits;
	if(v >= hits_maximum)
		v = hits_maximum;
	hits = v;
	if(hits > last_hits)
		fixmsg("%1i", hits - last_hits, GlowGreen);
}

void creature::restore(int v) {
	if(v <= 0)
		return;
	auto last = mana;
	v += mana;
	if(v >= mana_maximum)
		v = mana_maximum;
	mana = v;
	if(mana > last)
		fixmsg("%1i", mana - last, GlowBlue);
}

bool creature::damage(int v, featn resistance) {
	if(resistance) {
		auto immunity = get_immunity(resistance);
		if(is(immunity))
			return false;
		if(is(resistance))
			v /= 2;
	}
	// Visual effect
	switch(resistance) {
	case AcidResistance:
		fixact(CorrosionVisual);
		break;
	case FireResistance:
		fixact(FireVisual);
		break;
	case ColdResistance:
		fixact(ColdVisual);
		break;
	default:
		break;
	}
	if(v > 0)
		damage(v);
	return v > 0;
}

void statable::raise(abilityn v, int mode, int min, int max) {
	if(mode == -1)
		abilities[v] += min;
	else if(mode == 1)
		abilities[v] += max;
	else
		abilities[v] += xrand(min, max);
}

void creature::raise(abilityn v, int mode) {
	switch(v) {
	case Level: case Experience:
		break; // Already raised in statistic
	case Strenght: case Dexterity: case Wits:
		basic.raise(v, mode, 3, 5);
		break;
	case Hits: case Mana:
		basic.raise(v, mode, 5, 10);
		break;
	case Damage: case Armor: case Block: case BlockRanged:
		basic.abilities[v]++; // This ability raise only per one points
		break;
	default:
		if(basic.abilities[v])
			basic.raise(v, mode, 4, 8);
		else
			basic.raise(v, mode, 8, 18);
		break;
	}
}

alignmentn creature::getalignment() const {
	if(alignment < -4000)
		return Chaotic;
	else if(alignment >= 2000)
		return Lawful;
	return Neutral;
}

extern const char* ability_increase[];
extern const char* ability_decrease[];

const char* get_feel(abilityn v, int bonus) {
	if(bonus > 0)
		return ability_increase[v];
	if(bonus < 0)
		return ability_decrease[v];
	return nullptr;
}

void add_alignment(int value) {
	value += player->alignment;
	if(value < -10000)
		value = -10000;
	else if(value > 6000)
		value = 6000;
	player->alignment = (short)value;
}

void balance_alignment(int value) {
	if(player->alignment > 0)
		add_alignment(-value);
	else
		add_alignment(value);
}

void creature::examine(item& it) {
	auto type = it.type;
	if(type >= FirstPotion && type <= LastPotion) {
		if(istrain(Alchemy)) {
			auto level = get(AlchemyIdentifyLevel);
			if(level) {
				auto need_level = type - FirstPotion + 1;
				if(level >= need_level)
					it.identified = 1;
			}
		}
	}
}