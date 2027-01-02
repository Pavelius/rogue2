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

#pragma once

// Faith can be used to:
// 1 - When inflict killing blow - you survive with 1-3 hit points.
// 2 - When you are sick, there if 30% that you are healed.

#include "direction.h"
#include "draw_object.h"
#include "draw_floatinfo.h"
#include "effect.h"
#include "item.h"
#include "math.h"
#include "posable.h"
#include "range.h"

const int locale_remove_range = 19;
const int locale_appear_range = locale_remove_range - 2;

const int refresh_per_move = 25;
const int moves_per_minute = 5 * 4;

enum messagen : unsigned char;
enum helpn : unsigned char;
enum visualn : unsigned char;

struct collectiona;
struct creature;
struct sitei;
struct stringset;

enum alignmentn : unsigned char {
	Neutral, Chaotic, Lawful,
};
enum abilityn : unsigned char {
	Level,
	Strenght, Dexterity, Wits,
	WeaponSkill, BalisticSkill, Parry,
	Damage, Armor, Block, BlockRanged,
	ChanceFailSpell, EnemyAttacks,
	Alchemy, Alertness, Backstabbing, Climbing, Cooking, Gemcutting,
	Riding, Dodge, FoodReservation, Thievery, Literacy, Metallurgy,
	Mining, Stealth, Smithing, Survival, Swimming, Haggling, Herbalism, History, Hunting, Religion,
	Woodcutting,
	CarryCapacity,
	Hits, Mana, Faith,
	StrenghtDrained, DexterityDrained, WitsDrained,
	Poison, Illness, Corrosion, Burning, Freezing, Drunk,
	Experience,
	LastAbility = Experience,
	FirstSkill = Alchemy, LastSkill = Woodcutting,
};
enum formulan : unsigned char {
	AdditionalArmor, AdditionalDamageMelee, AdditionalDamageMaximum, HearingDistance, BaseParryBonus,
	BaseHitPoints, AdditionalHitPoints, BaseManaPoints, AdditionalManaPoints,
	AlchemyIdentifyLevel, AlchemyReceiptCount,
	BonusAttackAnimals, BonusDamageAnimals, ChanceGainHuntingTrophy,
	ChanceCriticalHit, ChanceFreeMovement, ChanceClimbPit,
	ChanceGatherInformation, ChanceSurviveWildernessThreat,
	ChanceStealMoney, ChancePickChestLock, PenaltyTheivery,
	ChanceDodgeTraps, ChanceDodgeVisibleTraps, ChanceDodgeBlow,
	ChanceCreatePotion,	ChanceRepairWeapon, ChanceSwimWater,
	ChanceFindTraps, ChanceFindSecretDoor,
	ChanceHitMelee, ChanceHitShooting,
	ChanceRideSafe, ChanceRideGood,
	FaithMaximum, ChanceGodBlessing,
	ChanceGemCutting, ChanceFindGem,
	ChanceCutTree, ChanceFindLags,
	ChanceGainHerb, ChanceCorrectlyUseHerb,
	ChancePreserveFood, BonusGainCorpse,
	ChanceFindOre, ChanceMeldOre,
	ChanceBackstabbing, ChanceReadTome,
	ChanceMineWall, ChanceFindStones, ChanceFindBoulder,
	ChanceFindItems, ChanceLearnForgottenStory,
	BaseDexteritySkill, BaseWitsSkill,
	LastAbilityFormula = BaseWitsSkill,
};
enum monstern : unsigned char {
	Human, HumanFemale, Drakeling, DrakelingFemale, Dwarf, DwarfFemale,
	DarkElf, DarkElfFemale, Elf, ElfFemale, Gnome, GnomeFemale,
	HighElf, HighElfFemale, Hurthling, HurthlingFemale, MistElf, MistElfFemale,
	Ork, OrkFemale, Ratling, RatlingFemale, Troll, TrollFemale,
	Goblin, GoblinFemale, GoblinBerserker, GoblinBerserkerFemale, GoblinChief, GoblinChiefFemale,
	OrkWild, OrkWildFemale, OrkHill, OrkHillFemale, OrkWarrior, OrkWarriorFemale,
	OrkWildLeader, OrkHillLeader, OrkChampion, OrkChampionFemale,
	Lizardman,
	Hobgoblin, HobgoblinFemale,
	Kobold, KoboldFemale, Gnoll, GnollFemale,
	Ogre, OgreFemale, TrollWild, TrollWildFemale, HillGiant, HillGiantFemale, HillGiantChieftain, HillGiantChieftainFemale,
	Bear, Boar, Wolf, DogOld, DogWild, DireBoar, DireWolf,
	FireBeetle, StagBeetle,
	GiantFrog, GiantBat, GiantLizard, LargeSpider, GiantCentipede,
	LargeSnake,
	GiantAnt, GiantAntWarrior, GiantAntQueen, GiantBee, GiantBeeWarrior, GiantBeeQueen,
	Rabbit, RabbitFemale, Racoon, Rat,
	AliveStatue, AliveIronStatue, AliveGranitStatue, AliveIceStatue,
	Skeleton, Zombie, Ghoul, GhoulFemale, Wight,
	PriestOfGod, DwarfSmith, DwarfBartender, DwarfJeweller, Trader, Druid, Elder, Beggar, BeggarFemale,
	EvilNecromancer, EvilNecromancerFemale,
	BarbarianWarrior, BarbarianWarriorFemale, BarbarianLeader, BarbarianLeaderFemale,
	GuardSpearman, GuardSwordman, GuardSwordmanMaster,
	MilitaLeader, Milita, MilitaFemale,
	Theif, TheifFemale, TheifMaster, TheifMasterFemale,
	PeasantMale, PeasantFemale, YoungBoy, YoungGirl, YoungGirlCute,
	FirstRace = Human, LastRace = TrollFemale,
	FirstNpc = PriestOfGod,
	FirstMonster = Goblin, LastMonster = YoungGirlCute,
	RandomPeasant, RandomChild, RandomBeggar, RandomVillager,
	RandomUndeadLow, RandomSwarm,
	RandomFamily, RandomNPC, RandomPredators, RandomHerdAnimals,
	FirstRandomMonster = RandomPeasant, LastRandomMonster = RandomHerdAnimals,
	CurrentDweller,
};
enum backgroundn : unsigned char {
	Commoner,
	Fighter, Rogue, Cleric, Mage,
	LastBackground = Mage,
	RandomBackground,
};
enum namen : unsigned char {
	NoName = 0xFF
};
enum speechn : unsigned char {
	SayHello, SayItsMine, SayIamBusy, SayNothingToSay,
	SayPickPockets, SayCatchTheives, SayThisIsStupid,
	SayRefuseBuy, SayConfirmBuy, SayYouMustLeave, SayDontTrash,
	DietySayRefuse, DietySayHeal, DietySayMana, DietySayCureDisease,
	DietySayRestore, DietySayProtection, DietySayIdentify, DietySayUncurse,
	DietySayBlessItem, DietySayArtifact, DietySayIntervention, DietySaySaveLife,
	DietySayGood, DietySayNeutral, DietySayEvil, DietySayMystery, DietySayMysteryTime, DietySayMysteryStatue,
	NoQuestForYou, YouReturnInQuest, DontPushMePlaceOwner, DontPushMe,
	LastSpeech = DontPushMe,
};
enum tipn : unsigned char {
	TipsAdventure, TipsArmor, TipsBrewing, TipsGem, TipsHealing, TipsMagicItem, TipsRace, TipsWeapon
};
enum helpn : unsigned char {
	HelpHeroRecognize, HelpHeroesCount,
	LastHelp = HelpHeroesCount,
};
enum prayn : unsigned char {
	PrayHits, PrayMana, PraySanity, PrayAbjurance, PrayRestoration, PrayKnowledge, PrayDesecrate,
	PrayDeathward, PraySecrets, PrayRage,
	PrayBlessing, PrayMiracle,
};

struct statable : featable {
	char abilities[Drunk + 1] = {};
	void add(abilityn v, int i) { abilities[v] += i; }
	void raise(abilityn v, int mode, int min, int max);
};
struct formulai {
	formulan	index;
	abilityn	ability;
	int			multiplier = 1;
	int			divider = 1;
	int			base = 0;
};

extern const stringset game_tips[];
extern char levelup_skills[Experience + 1];
extern const char* ability_info[];
extern const char* background_names[LastBackground + 1];
extern const char* creature_names[4 * 50];
extern const char* story_backrgound[];
extern formulai formulas[];

extern creature* human;
extern creature* player;
extern creature* opponent;

extern bool need_update_creatures;
extern bool need_end_turn;

struct racenc {
	unsigned data = 0;
	racenc() = default;
	template<typename... Ts> constexpr racenc(monstern v, Ts... args) : racenc(args...) { set(v); }
	constexpr void clear() { data = 0; }
	constexpr bool is(monstern v) const { return (data & (1 << v)) != 0; }
	constexpr void set(monstern v) { data |= (1 << v); }
};
struct creature : drawable, posable, statable, spellable, wearable {
	directionn		sight; // Sight direction
	namen			custom_name; // Random name seed or 0xFF if no name
	monstern		type; // Character or Monster type
	backgroundn		background; // Character profession (commoner if default)
	statable		basic; // Raw ability before any modification
	spellable		known; // Known spells
	monstern		companion; // If defined, then this creature is player companion. Level depends on player level.
	itemn			inheritance; // Can be found or obtain later. Blessed item.
	unsigned char	story[4]; // Character story. If story[1]==0 then story is not defined.
	short unsigned	fear_id, boss_id, charm_id; // Boss or best fear of this creature.
	short unsigned	site_id; // Current site of 0xFFFF
	short unsigned	move_index, guard_index; // Move to this point
	short			hits, hits_maximum, mana, mana_maximum, alignment;
	int				experience;
	int				wait_refresh;
	constexpr explicit operator bool() const { return hits > 0; }
	const char* name() const;
	creature* getboss() const;
	creature* getfear() const;
	item* nextitem(item* previous) const;
	sitei* getsite() const;
	rangei damage(const item& weapon, const creature* opponent) const;
	alignmentn getalignment() const;
	int	get(abilityn v) const { return (v < sizeof(abilities) / sizeof(abilities[0])) ? abilities[v] : 0; }
	int	get(formulan v) const { auto& e = formulas[v]; return e.base + get(e.ability) * e.multiplier / e.divider; }
	int getitems(itemn type) const;
	int getlos() const;
	int buyprice(int shop_skill) const { return 170 + shop_skill - get(Haggling); }
	int sellprice(int shop_skill) const { return imax(20, 50 - (shop_skill - get(Haggling))); }
	void act(messagen v) const;
	void act(char separator, const char* format, ...) const;
	void add(abilityn v, int i);
	bool apply(abilityn v, magicn magic, bool run);
	bool apply(featn v, magicn magic, bool run);
	bool apply(effectn v, bool run);
	bool apply(prayn v, bool blessing, bool run);
	void applyfail(effectn v);
	bool cando(effectn v) const;
	bool canhear(short unsigned i) const;
	bool canspeak() const { return get(Wits) >= 10; }
	bool canuse(effectn v) const;
	bool cast(effectn spell, int mana_cost, int action_cost, bool run);
	void clear();
	void damage(int v);
	bool damage(int v, featn resistance);
	void enchant(effectn spell, unsigned duration);
	void enchant(featn v, unsigned duration);
	void examine(item& it);
	void fixact() { fixact(sight); }
	void fixact(directionn d);
	void fixact(visualn v);
	void fixmsg(const char* format, int param, glown color);
	void heal(int value);
	void hear(messagen header, const char* format, const char* format_param) const;
	void hear(speechn id) const;
	bool is(abilityn v) const { return abilities[v] > 0; }
	bool is(featn v) const { return featable::is(v); }
	bool is(featn v, const item& m) const { return featable::is(v) || m.is(v) || m.ispower(v); }
	bool is(effectn v) const { return spellable::is(v); }
	bool is(monstern v) const;
	bool is(siten v) const;
	bool isanimal() const;
	bool ischaracter() const { return type <= LastRace; }
	bool isdead() const { return hits <= 0; }
	bool isdefstory() const { return story[1] != 0; }
	bool isenemy(const creature* p) const { return p->is(Enemy) != is(Enemy); }
	bool isfemale() const { return is(Female); }
	bool isguard() const { return guard_index != 0xFFFF; }
	bool ishuman() const { return this == human; }
	bool ismirror() const { return is(Mirrorred); }
	bool isowner() const;
	bool isready() const { return hits > 0 && !is(Paralized); }
	bool istrain(abilityn v) const { return basic.abilities[v] != 0; }
	bool isunaware() const { return wait_refresh >= moves_per_minute * refresh_per_move; }
	bool isvisible() const;
	void kill();
	void logn(messagen v) const {}
	void look(directionn d);
	bool lose(itemn type, int count, bool run);
	bool major(abilityn v, int bonus, bool run);
	bool minor(abilityn v, int bonus, bool run);
	bool move(directionn d);
	bool moveto(short unsigned ni);
	bool moveaway(short unsigned ni);
	void spend(int minutes) { wait(moves_per_minute * refresh_per_move * minutes); }
	void raise(abilityn v, int mode = 0);
	void remove(featn v) { basic.remove(v); featable::remove(v); }
	void remove(effectn v) { spellable::remove(v); }
	bool resist(featn resistane, featn immunity) const;
	bool resist(featn resistane) const;
	void restore(int v);
	bool roll(abilityn v, int bonus = 0) const;
	bool roll(formulan v) const;
	bool roll(formulan v, int bonus) const;
	bool rollt(formulan v) const;
	void say(speechn v) const;
	void say(tipn v) const;
	void say(const char* format, ...) const;
	void set(abilityn v, int i) { if(v <= Drunk) abilities[v] = (char)i; }
	void set(featn v) { basic.set(v); }
	void setindex(short unsigned i);
	void update();
	void wait(int v) { wait_refresh += v; need_end_turn = true; }
	void wait() { wait(100); }
};

abilityn choose_levelup_skill(int times);
abilityn get_skill_base(abilityn v);
directionn lookat(point from, point to);

creature* find_creature(short unsigned i);
creature* find_hidden_creature();

const char* get_avatar(monstern v);
const char* get_feel(abilityn v, int bonus);

itemn get_remains(monstern type);

monstern get_female(monstern type);
monstern get_leader(monstern type);
monstern get_minions(monstern type);
monstern get_race(monstern type);
monstern get_tough(monstern type);

point i2s(short unsigned i);

int get_encounter_level(monstern type);
int get_experience_need(int level);
int get_heroes_count();

void add_alignment(int value);
void add_equipment(itemn type, bool add_to_inventiry = true);
void add_value(abilityn v, int value, int minimum = -120, int maximum = 120);
void balance_alignment(int value);
void check_human_turn();
void check_level_up();
void create_creature(monstern type);
void create_creature(monstern race, backgroundn background, int level);
void create_creature(short unsigned index_position, monstern type);
void create_finish();
void create_monster(short unsigned index_position, monstern type, bool enemy = true, bool only_if_no_other = false);
void create_minion(short unsigned index_position, monstern type);
void creature_every_minute();
void creature_every_5_minutes();
void creature_every_10_minutes();
void creature_every_hour();
void illness_attack(creature* player, int value, bool feel);
bool is_creature_hidden(const void* object);
bool is_present(short unsigned i, int radius, monstern type);
bool is_female(monstern type);
bool is_female(monstern type, monstern candidat);
bool is_free(short unsigned i);
bool is_free_no_creature(short unsigned index);
bool is_skill(unsigned char v);
void logs(messagen v);
void logs(char separator, const char* format, ...);
void make_move();
void player_apply(monstern type, int mode = 0);
void player_apply(backgroundn type);
void player_move(directionn d);
void player_shoot();
void poison_attack(creature* player, int value);
void random_name();
bool ready_skills();
void select_heroes(collectiona& source);
void update_creatures();
void update_player();
void update_player_full_hits();
void use_action(effectn spell);
bool use_action_by_tool(short unsigned index);
void use_random_action();