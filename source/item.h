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

#include "variant.h"

const unsigned item_count_limit = 0xFFFF;

extern bool need_update_items;

enum messagen : unsigned char;
enum glown : unsigned char;

enum wearn : unsigned char {
	MeleeWeapon, MeleeDefence, RangedWeapon, Ammunition,
	Torso, Head, Neck, Backward, Girdle, Gloves, FingerRight, FingerLeft, Elbows, Legs,
	Backpack, Edible,
};
enum magicn : unsigned char {
	Mundane, Cursed, Blessed, Artifact,
};
enum materialn : unsigned char {
	Organic, Paper, Cloth, Leather, Hide, Wood, Bone, StoneMaterial, Glass, Crystal,
	Iron, Silver, Gold, Mithral, Adamantium,
	LastMaterial = Adamantium
};
enum itemn : unsigned char {
	NoItem, Bite, Claws, Slam, GreatSlam,
	Staff, Spear, Axe, Mace, WarHammer, PickAxe, GreatMace, GreatAxe,
	Dagger, ShortSword, LongSword, Scimitar, GreatSword,
	ShortBow, LongBow, Crossbow, HeavyCrossbow,
	Clothes, ClothesFancy, ClothesUgly, Robe,
	LeatherArmor, StuddedArmor, HideArmor, ScaleMail, ChainMail, PlateMail,
	ShieldSmall, ShieldMedium, ShieldLarge, ShieldTower,
	LeatherBoots, IronBoots,
	LeatherGridle, MetalGridle,
	LeatherBracers, IronBracers,
	LeatherGloves, IronGloves,
	Cloack, CloackHooded, CloackAdorment,
	RingBrass, RingGreen, RingRed, RingBlue,
	BluePotion, GreenPotion, RedPotion,
	BlueTome, GreenTome, RedTome,
	BlueRod, GreenRod, RedRod,
	ScrollLow, ScrollMedium, ScrollHigh, ScrollVeryHigh, ScrollPowerful,
	CookingSet, FletcherySet, Forge, WritingSet, ClimbingSet, TheifTools,
	// Countable items start here
	Ration, IronRation, Apple, Bread, SpiderBread, ElvenBread, Meat, CoockedMeat, SaltedMeat,
	Shell, Bones, BoneSkull, DeadWorm, FrogLegs, LiverRest, TailRest, HornRest, StoneHeart, BloodyRemains,
	Arrow, Bolt, Stone, Boulder,
	Torch,
	Lag, LagBig,
	// Ore
	IronOre, GoldOre, MithralOre, AdamantiumOre,
	IronIngot, GoldIngot, MithralIngot, AdamantiumIngot,
	// Herbs
	AlrauniaAntidote, BurbRoot, CurariaMancox, DemonDaisy, DevilsRose,
	MorgiaRoot, MossOfMareilon, PepperPetal, Spenseweed, Stomacemptia,
	Stomafillia,
	FirstHerb = AlrauniaAntidote, LastHerb = Stomafillia,
	// Mushrooms
	FlyMushroom, MushroomOfEnergy, MushroomOfImmobility, MushroomOfKaboom, MushroomOfLostThoughts,
	MushroomOfMeditation, MushroomOfShivering, MushroomOfTheGlow, MushroomOfTheSwirlyMind,
	MuscleMushroom, MushroomOfEcstasy, MushroomOfHardiness, MushroomOfIndomitabilty, MushroomOfPurity,
	MushroomOfResilience, MushroomOfTheInnerLight,
	FirstMushroom = FlyMushroom, GreatMushrooms = MuscleMushroom, LastMushroom = MushroomOfTheInnerLight,
	// Keys
	KeyDoor, KeyChest, KeyDoorChest, KeyDoorSpecial, KeyChestSpecial,
	// Gems
	WhiteGem, YellowGem, BlueGem, GreenGem, RedGem, // Not identified gems (mostly found in dungeons)
	RockCrystal, MilkyQuartz, WhiteAgate, Moonstone, WhiteOpal, // White gems
	YellowJasper, Citrine, YellowGarnet, GoldenTopaz, Heliodor, // Yellow gems
	Sodalite, LapisLazuli, Aquamarine, Tanzanite, BlueSapphire, // Blue gems
	GreenAventurine, Malachite, Peridot, Jadeite, Emerald, // Green gems
	RedJasper, Carnelian, RedGarnet, RedSpinel, Ruby, // Red gems
	// Coins
	SP, GP,
	FirstPotion = BluePotion, LastPotion = RedPotion,
	LastItem = GP,
	// Random items set
	RandomTreasure, RandomCoins, RandomLoot,
	RandomGem, RandomGemWhite, RandomYellowGem, RandomGemBlue, RandomGemGreen, RandomJewelry,
	RandomBlades, RandomBladesSmall, RandomMartialWeapon, RandomMissileWeapon,
	RandomPotion, RandomScroll, RandomTome, RandomRod,
	RandomHerb, RandomHerbCommon, RandomHerbUncommon, RandomHerbRare,
	RandomMushroom, RandomCommonMushroom, RandomRareMushroom,
	RandomArmor, RandomShield, RandomArmorOrShield, RandomWeapon, RandomFood, RandomKey,
	RandomOre, RandomIgnot, RandomLag,
	LastRandomItem = RandomLag,
};
enum featn : unsigned char {
	BleedingHit, MightyHit, ParalizeHit, SlashingHit, PierceHit, DisarmingHit,
	StunningHit, PushHit, VorpalHit, RetaliateHit, DrainStrenght,
	WeakPoison, StrongPoison, DeathPoison, CauseIllness,
	AcidDamage, ColdDamage, FireDamage,
	AcidResistance, ColdResistance, DeathResistance, DiseaseResist, FireResistance, PoisonResistance, StunResistance,
	AcidImmunity, ColdImmunity, DeathImmunity, DiseaseImmunity, FireImmunity, PoisonImmunity, StunImmunity,
	IgnoreArmorPierce, IgnoreWeb,
	DarkVision, FastAttack, FastMove, Fly, Rage,
	SlowAttack, SlowMove, Undead,
	// Special states
	All, Female, TwoHanded,
	Blooding, Regenerating, Rotting, Boosting, Stunning, Lighted, Paralized,
	BlessOfHits, BlessOfMana, BlessOfDraining, BlessOfRessurection,
	UseUntrained, NpcOnly, HumanOnly, LongTimeAction, ToolRequired,
	NothingToSay, Mirrorred, NeedClimb, Enemy, Local,
	FirstResist = AcidResistance, LastResist = StunResistance,
	FirstImmunity = AcidImmunity, LastImmunity = StunImmunity,
	LastNamedFeat = Undead, LastFeat = Local,
};

extern const char* power_names[];
extern const char* feat_power_names[];
extern const char* feat_info[];
extern const char* item_state_names[4 * 2]; // Status: used and damaged

struct creature;

struct featable {
	unsigned data[1 + LastFeat / 32] = {};
	featable() = default;
	template<typename... Ts> constexpr featable(Ts... args) { (set(args), ...); }
	constexpr void add(const featable& e) { for(unsigned i = 0; i < sizeof(data) / sizeof(data[0]); i++) data[i] |= e.data[i]; }
	constexpr void clear() { for(unsigned i = 0; i < sizeof(data) / sizeof(data[0]); i++) data[i] = 0; }
	constexpr bool is(featn v) const { return (data[v / 32] & (1 << (v % 32))) != 0; }
	constexpr void remove(featn v) { data[v / 32] &= ~(1 << (v % 32)); }
	constexpr void set(featn v) { data[v / 32] |= (1 << (v % 32)); }
};
struct attacki {
	char		attack, damage, speed, parry, armor, block;
	itemn		ammo;
};
struct itemi {
	wearn		wear;
	itemn		basic; // Basic item type
	materialn	material; // Material of this item
	int			weight, cost;
	const char* id; // Avatar
	featable	feats;
	attacki		combat;
	variant*	powers;
};
extern itemi item_data[LastItem + 1];
struct item {
	itemn		type;
	union {
		unsigned short count;
		struct {
			unsigned char power; // Item magical power index or 0 - if no magical power
			unsigned char identified : 1; // Identified item
			unsigned char identified_cba : 1; // Identified Cursed/Blessed/Artifact status
			unsigned char hits : 2; // 0-1 undamaged, 2 used, 3 damaged
			magicn magic : 2; // Mundane, Cursed, Blessed, Artifact
		};
	};
	constexpr item() : type((itemn)0), count(0) {}
	constexpr item(itemn v) : type(v), count(countable() ? 1 : 0) {}
	constexpr item(itemn v, unsigned short count) : type(v), count(count) {}
	explicit operator bool() const { return type != (itemn)0; }
	constexpr bool countable() const { return type >= Ration; }
	constexpr const itemi& geti() const { return item_data[type]; }
	constexpr itemn ammo() const { return geti().combat.ammo; }
	constexpr wearn wear() const { return geti().wear; }
	constexpr int armor() const { return geti().combat.armor; }
	constexpr int attack() const { return geti().combat.attack; }
	constexpr int block() const { return geti().combat.block; }
	constexpr int cost() const { return geti().cost * getcount(); }
	constexpr int damage() const { return geti().combat.damage; }
	constexpr int parry() const { return geti().combat.parry; }
	constexpr int price() const { return geti().cost; }
	constexpr int speed() const { return geti().combat.speed; }
	constexpr int weight() const { return geti().weight * getcount(); }
	constexpr int getcount() const { return countable() ? count : 1; }
	constexpr variant* powers() const { return geti().powers; }
	int price(int skill, int shop_owner_skill) const;
	creature* owner() const;
	wearn equiped() const;
	const char* description() const;
	const char* name() const;
	const char* namefull() const;
	variant getpower() const;
	void act(messagen v, glown glow = (glown)0) const;
	bool apply(effectn v, bool run = true);
	void applyfail(effectn spell);
	void clear() { count = 0; type = (itemn)0; need_update_items = true; }
	void consume(messagen msg = (messagen)0);
	void create(int chance_blessed = 10, int chance_cursed = 5, int chance_power = 10);
	bool is(magicn v) const { return magic == v; }
	bool is(wearn v) const;
	bool is(featn v) const;
	bool is(itemn v) const;
	bool iscoins() const { return type >= SP && type <= GP; }
	bool isherb() const { return type >= FirstHerb && type <= LastHerb; }
	bool ismagical() const;
	bool isnatural() const { return type <= GreatSlam; }
	bool ispower(variant v) const;
	void join(item& v);
	void loot();
	void setslot(item& v);
	bool setpower();
	bool setpower(variant v);
	bool unequip();
	bool use(bool run);
	bool use(itemn type, int& count);
};

struct wearable {
	item wears[Legs + 1];
	int	money;
	creature* owner() const;
	void additem(item& v, bool try_equip = false);
	void additem(itemn type, unsigned char count = 0);
	bool equip(item& v);
	bool equip(const item& v) { item it = v; return equip(it); }
	bool is(itemn v) const { for(auto& e : wears) if(e && e.type == v) return true; return false; }
	bool iswear(const void* p) const { return p >= wears && p <= wears + Legs; }
	item* getwear(wearn id) { return wears + id; }
	const item* getwear(const void* data) const;
	int totalweight() const;
};

const char* get_power_name(variant v);

item* choose_backpack();
item* choose_backpack(wearn wear);
item* choose_ground();
item* choose_inventory();
item* next_item(item* previous, creature* owner);

extern variant alchemy_potions[10];

int decoy_chance(itemn v);
int area_count(short unsigned area_index, short unsigned index, itemn type);

void add_item(short unsigned area_index, short unsigned index, item& v);
void area_use(short unsigned area_index, short unsigned index, itemn type, int need_count);
void drop_item(short unsigned index, item& v);
void drop_item(short unsigned index, itemn v);
void drop_item(short unsigned index, itemn v, int count);
void set_item_color(const item& it);
void update_items();