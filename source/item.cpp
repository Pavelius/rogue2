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

#include "area.h"
#include "bsdata.h"
#include "creature.h"
#include "collectiona.h"
#include "itemlay.h"
#include "game.h"
#include "generate.h"
#include "math.h"
#include "print.h"
#include "pushvalue.h"
#include "rand.h"
#include "slice.h"
#include "stringbuilder.h"
#include "stringvar.h"
#include "variant.h"

const int sp = 1;
const int gp = 10;

const int lb = 50;

const int mp = 8;

static_assert(sizeof(item) == 4, "Structure `item` must 2 bytes");

collectionv<itemlay> items;
bool need_update_items;

variant alchemy_potions[10] = {Mana, Hits, AcidImmunity, Poison, ColdImmunity, Illness, PoisonImmunity, Strenght, Dexterity, Wits};

static variant no_powers[mp] = {Variant};
static variant swords_powers[mp] = {Variant, WeaponSkill, Damage, Dexterity, ColdDamage, FireDamage, StrongPoison, VorpalHit};
static variant pierce_melee_weapon_powers[mp] = {Variant, WeaponSkill, Damage, Dexterity};
static variant blue_potion_powers[mp] = {Hits, Mana, Strenght, Dexterity, Wits, Poison, Illness, Drunk};
static variant red_potion_powers[mp] = {WeaponSkill, BalisticSkill, Dodge, Armor, FastMove, FastAttack, Fly, FireImmunity};
static variant green_potion_powers[mp] = {Regenerating, Boosting, Experience, AcidImmunity, ColdImmunity, DeathImmunity, DiseaseImmunity, PoisonImmunity};
static variant red_tome[mp] = {Alchemy, Gemcutting, BalisticSkill, WeaponSkill, Mining, Stealth, History, Religion};
static variant green_tome[mp] = {Mana, Hits, Wits, Dexterity, Strenght, Literacy, Metallurgy, Climbing};
static variant blue_tome[mp] = {CureLightWounds, MageArmor, LightSpell, Mending, Sleep, Web, BurningHands, HorrorScare};
static variant blue_rod[mp] = {CureSeriousWounds, CureDisease, CurePoison, IceSpear, HorrorScare, LightSpell, SummonUndead};
static variant green_rod[mp] = {Sleep, Entaglement, MageArmor, Web};
static variant red_rod[mp] = {BurningHands, FireBolt};
static variant scroll_low[mp] = {MageArmor, Mending, DetectEvilItem, DarknessSpell, LightSpell, SummonUndead, DetectMagicItem, IdentifyItem};
static variant scroll_medium[mp] = {BlessItem, UncurseItem, CureDisease, CureAll};
static variant scroll_high[mp] = {CreateArtifact};
static variant boots_powers[mp] = {Variant, Dexterity, StunImmunity, Dodge, Alertness, Survival, Riding, Mining};

const int gmw = lb / 10;

itemi item_data[LastItem + 1] = {
	{Backpack, NoItem, Organic, 0, 0, "item-1", {}, {0, 2, 0, 0}},
	{MeleeWeapon, Bite, Organic, 0, 0, "item-1", {PierceHit}, {5, 5, 7, 0}},
	{MeleeWeapon, Claws, Organic, 0, 0, "item-1", {SlashingHit}, {0, 4, 8, 5}},
	{MeleeWeapon, Slam, Organic, 0, 0, "item-1", {MightyHit}, {0, 8, 5, 0}},
	{MeleeWeapon, Slam, Organic, 0, 0, "item-1", {StunningHit, MightyHit}, {0, 10, 2, 0}},
	{MeleeWeapon, Staff, Wood, 4 * lb, 2 * gp, "item6", {StunningHit, TwoHanded}, {2, 6, 7, 5}, swords_powers},
	{MeleeWeapon, Spear, Wood, 4 * lb, 2 * gp, "item60", {PierceHit, RetaliateHit, TwoHanded}, {0, 6, 6, 3}, pierce_melee_weapon_powers},
	{MeleeWeapon, Axe, Iron, 2 * lb, 5 * gp, "item3", {MightyHit}, {0, 6, 5, 0}, swords_powers},
	{MeleeWeapon, Mace, Iron, 5 * lb, 1 * gp, "item7", {StunningHit}, {0, 6, 4, 0}, swords_powers},
	{MeleeWeapon, WarHammer, Iron, 5 * lb, 4 * gp, "item42", {StunningHit}, {0, 7, 4, 1}, swords_powers},
	{MeleeWeapon, PickAxe, Iron, 5 * lb, 4 * gp, "item195", {PierceHit}, {0, 6, 4, 0}, swords_powers},
	{MeleeWeapon, Mace, Iron, 10 * lb, 20 * gp, "item24", {StunningHit, TwoHanded}, {-2, 10, 2, 0}, swords_powers},
	{MeleeWeapon, Axe, Iron, 7 * lb, 30 * gp, "item189", {MightyHit, TwoHanded}, {0, 11, 2, 0}, swords_powers},
	{MeleeWeapon, Dagger, Iron, 1 * lb, 5 * gp, "item0", {PierceHit}, {5, 4, 10, 3}, swords_powers},
	{MeleeWeapon, ShortSword, Iron, 2 * lb, 5 * gp, "item2", {SlashingHit}, {3, 6, 6, 2}, swords_powers},
	{MeleeWeapon, ShortSword, Iron, 3 * lb, 5 * gp, "item4", {SlashingHit}, {2, 8, 5, 3}, swords_powers},
	{MeleeWeapon, ShortSword, Iron, 2 * lb, 6 * gp, "item36", {SlashingHit}, {1, 7, 6, 2}, swords_powers},
	{MeleeWeapon, ShortSword, Iron, 10 * lb, 40 * gp, "item190", {SlashingHit, BleedingHit, TwoHanded}, {-3, 12, 2, 0}, swords_powers},
	{RangedWeapon, ShortBow, Wood, 1 * lb, 10 * gp, "item50", {TwoHanded}, {0, 6, 2, 0, 0, 0, Arrow}, pierce_melee_weapon_powers},
	{RangedWeapon, ShortBow, Wood, 2 * lb, 20 * gp, "item76", {TwoHanded}, {0, 7, 2, 0, 0, 0, Arrow}, pierce_melee_weapon_powers},
	{RangedWeapon, Crossbow, Wood, 3 * lb, 20 * gp, "item67", {TwoHanded}, {0, 7, 1, 0, 0, 0, Bolt}, pierce_melee_weapon_powers},
	{RangedWeapon, Crossbow, Wood, 5 * lb, 30 * gp, "item77", {TwoHanded}, {0, 10, 1, 0, 0, 0, Bolt}, pierce_melee_weapon_powers},
	{Torso, Clothes, Cloth, 2 * lb, 5 * gp, "item9", {}, {0, 0, 0, 0, 0}},
	{Torso, Clothes, Cloth, 1 * lb, 25 * gp, "item662", {}, {0, 0, 0, 0, 0}},
	{Torso, Clothes, Cloth, 3 * lb, 1 * gp, "item663", {}, {0, 0, 0, 0, 0}},
	{Torso, Robe, Cloth, 10 * lb, 5 * gp, "item8", {}, {0, 0, 0, 0, 0}},
	{Torso, LeatherArmor, Leather, 15 * lb, 10 * gp, "item10", {}, {0, 0, 0, 0, 1, 0}},
	{Torso, StuddedArmor, Leather, 25 * lb, 15 * gp, "item43", {}, {0, 0, -1, 0, 1, 1}},
	{Torso, HideArmor, Hide, 30 * lb, 30 * gp, "item29", {}, {-1, 0, -2, 2, 1, 2}},
	{Torso, ScaleMail, Iron, 45 * lb, 70 * gp, "item11", {}, {-2, 0, -4, 4, 2, 1}},
	{Torso, ChainMail, Iron, 35 * lb, 100 * gp, "item12", {}, {0, 0, -4, 4, 2}},
	{Torso, PlateMail, Iron, 50 * lb, 300 * gp, "item13", {}, {-3, 0, -6, 5, 3}},
	{MeleeDefence, ShieldMedium, Iron, 5 * lb, 10 * gp, "item16", {}, {0, 0, 0, 2, 0, 1}},
	{MeleeDefence, ShieldMedium, Iron, 10 * lb, 10 * gp, "item17", {}, {0, 0, 0, 3, 0, 2}},
	{MeleeDefence, ShieldMedium, Iron, 15 * lb, 10 * gp, "item18", {}, {-1, 0, 0, 4, 0, 3}},
	{MeleeDefence, ShieldMedium, Iron, 20 * lb, 10 * gp, "item19", {}, {-2, -1, 0, 5, 1, 3}},
	{Legs, LeatherBoots, Wood, 3 * lb, 10 * gp, "item40", {}, {0, 0, 0, 1}, boots_powers},
	{Legs, LeatherBoots, Wood, 7 * lb, 10 * gp, "item58", {}, {0, 0, -1, 0}, boots_powers},
	{Girdle, LeatherGridle, Leather, 3 * lb, 10 * gp, "item112", {}, {0, 0, 0, 2, 0, 0}},
	{Girdle, LeatherGridle, Iron, 7 * lb, 10 * gp, "item109", {}, {0, 0, 0, 3, 0, 1}},
	{Elbows, LeatherBracers, Leather, 5 * lb, 5 * gp, "item15", {}, {0, 0, 0, 2, 0, 0}},
	{Elbows, LeatherBracers, Iron, 15 * lb, 10 * gp, "item14", {}, {0, 0, 0, 3, 0, 1}},
	{Gloves, LeatherGloves, Leather, 2 * lb, 2 * gp, "item32", {}, {0, 0, 0, 1, 0, 0}},
	{Gloves, LeatherGloves, Iron, 5 * lb, 5 * gp, "item31", {}, {0, 0, 0, 1, 0, 1}},
	{Backward, Cloack, Cloth, 4 * lb, 10 * gp, "item38", {}, {0, 0, 0, 2, 0, 1}},
	{Backward, Cloack, Cloth, 5 * lb, 15 * gp, "item75", {}, {0, 0, 0, 4, 0, 1}},
	{Backward, Cloack, Cloth, 3 * lb, 30 * gp, "item314", {}, {0, 0, 0, 4, 0, 0}},
	{FingerLeft, RingBrass, Iron, lb / 20, 10 * gp, "item164", {}, {}},
	{FingerLeft, RingBrass, Iron, lb / 20, 20 * gp, "item44", {}, {}},
	{FingerLeft, RingBrass, Iron, lb / 20, 40 * gp, "item204", {}, {}},
	{FingerLeft, RingBrass, Silver, lb / 20, 100 * gp, "item234", {}, {}},
	{Backpack, BluePotion, Glass, 1 * lb, 10 * gp, "item488", {}, {}, blue_potion_powers},
	{Backpack, BluePotion, Glass, 1 * lb, 10 * gp, "item482", {}, {}, green_potion_powers},
	{Backpack, BluePotion, Glass, 1 * lb, 10 * gp, "item567", {}, {}, red_potion_powers},
	{Backpack, BlueTome, Paper, 2 * lb, 10 * gp, "item682", {}, {}, blue_tome},
	{Backpack, BlueTome, Paper, 3 * lb, 10 * gp, "item450", {}, {}, green_tome},
	{Backpack, BlueTome, Paper, 3 * lb, 10 * gp, "item88", {}, {}, red_tome},
	{Backpack, BlueRod, Wood, 1 * lb, 10 * gp, "item230", {}, {}, blue_rod},
	{Backpack, BlueRod, Bone, 1 * lb, 10 * gp, "item364", {}, {}, green_rod},
	{Backpack, BlueRod, Wood, 1 * lb, 10 * gp, "item231", {}, {}, red_rod},
	// Scrolls
	{Backpack, ScrollMedium, Paper, lb / 10, 10 * gp, "item491", {}, {}, scroll_low},
	{Backpack, ScrollMedium, Paper, lb / 10, 20 * gp, "item505", {}, {}, scroll_low},
	{Backpack, ScrollMedium, Paper, lb / 10, 40 * gp, "item493", {}, {}, scroll_low},
	{Backpack, ScrollMedium, Paper, lb / 10, 80 * gp, "item506", {}, {}, scroll_low},
	{Backpack, ScrollMedium, Paper, lb / 10, 100 * gp, "item551", {}, {}, scroll_low},
	// Tools
	{Backpack, CookingSet, Iron, 20 * lb, 10 * gp, "item463"},
	{Backpack, FletcherySet, Wood, 20 * lb, 10 * gp, "item468"},
	{Backpack, Forge, Iron, 50 * lb, 50 * gp, "item72"},
	{Backpack, WritingSet, Wood, 1 * lb, 3 * gp, "item679"},
	{Backpack, ClimbingSet, Wood, 20 * lb, 30 * gp, "item522"},
	{Backpack, TheifTools, Leather, 5 * lb, 25 * gp, "item23"},
	// Countable
	{Backpack, Ration, Organic, 1 * lb, gp, "item21"},
	{Backpack, IronRation, Organic, 1 * lb, 3 * gp, "item444"},
	{Backpack, Apple, Organic, lb / 5, 3 * sp, "item55"},
	{Backpack, Bread, Organic, 1 * lb, 10 * gp, "item240"},
	{Backpack, SpiderBread, Organic, 1 * lb, 5 * gp, "item57"},
	{Backpack, ElvenBread, Organic, 1 * lb, 15 * gp, "item56"},
	{Backpack, Meat, Organic, 1 * lb, 5 * sp, "item22"},
	{Backpack, Meat, Organic, 1 * lb, 2 * gp, "item464"},
	{Backpack, Meat, Organic, 1 * lb, 3 * gp, "item458"},
	{Backpack, Shell, Bone, 1 * lb, 10 * gp, "item258"},
	{Backpack, Bones, Bone, 1 * lb, sp, "items383"},
	{Backpack, BoneSkull, Bone, 1 * lb, sp, "item564"},
	{Backpack, DeadWorm, Organic, lb / 4, sp, "item256"},
	{Backpack, FrogLegs, Organic, lb / 4, sp, "item476"},
	{Backpack, LiverRest, Organic, lb / 4, 2 * gp, "item714"},
	{Backpack, TailRest, Organic, lb / 2, gp, "item257"},
	{Backpack, HornRest, Organic, lb, gp, "item836"},
	{Backpack, StoneHeart, Organic, lb, gp, "item827"},
	{Backpack, BloodyRemains, Organic, 1 * lb, 10 * gp, "item103"},
	{Ammunition, Arrow, Wood, lb / 10, 5 * sp, "item51"},
	{Ammunition, Bolt, Wood, lb / 10, 5 * sp, "item68"},
	{Ammunition, Stone, StoneMaterial, lb / 3, 0 * sp, "items53"},
	{Ammunition, Boulder, StoneMaterial, 20 * lb, 0 * sp, "item580"},
	{Backpack, Torch, Wood, lb / 2, 0 * sp, "item59"},
	{Backpack, Lag, Wood, 5 * lb, 5 * sp, "item452"},
	{Backpack, Lag, Wood, 20 * lb, 25 * sp, "item467"},
	// Ore
	{Backpack, IronOre, Iron, lb * 2, 5 * sp, "item357"},
	{Backpack, GoldOre, Gold, lb * 2, 5 * gp, "item360"},
	{Backpack, MithralOre, Mithral, lb * 2, 10 * gp, "item358"},
	{Backpack, AdamantiumOre, Adamantium, lb * 2, 20 * gp, "item359"},
	{Backpack, IronIngot, Iron, lb, gp, "item73"},
	{Backpack, GoldIngot, Gold, lb, 10 * gp, "item317"},
	{Backpack, MithralIngot, Mithral, lb, 20 * gp, "item74"},
	{Backpack, AdamantiumIngot, Adamantium, lb, 50 * gp, "item317"},
	// Herbs
	{Backpack, AlrauniaAntidote, Organic, lb / 10, 25 * sp, "item183"},
	{Backpack, BurbRoot, Organic, lb / 10, 25 * sp, "item178"},
	{Backpack, CurariaMancox, Organic, lb / 10, 25 * sp, "item179"},
	{Backpack, DemonDaisy, Organic, lb / 10, 25 * sp, "item184"},
	{Backpack, DevilsRose, Organic, lb / 10, 25 * sp, "item181"},
	{Backpack, MorgiaRoot, Organic, lb / 10, 25 * sp, "item194"},
	{Backpack, MossOfMareilon, Organic, lb / 10, 25 * sp, "item193"},
	{Backpack, PepperPetal, Organic, lb / 10, 25 * sp, "item182"},
	{Backpack, Spenseweed, Organic, lb / 10, 25 * sp, "item192"},
	{Backpack, Stomacemptia, Organic, lb / 10, 25 * sp, "item180"},
	{Backpack, Stomafillia, Organic, lb / 10, 25 * sp, "item177"},
	// Mushrooms
	{Backpack, FlyMushroom, Organic, lb / 10, 25 * sp, "item838"},
	{Backpack, MushroomOfEnergy, Organic, lb / 10, 25 * sp, "item844"},
	{Backpack, MushroomOfImmobility, Organic, lb / 10, 25 * sp, "item839"},
	{Backpack, MushroomOfKaboom, Organic, lb / 10, 25 * sp, "item845"},
	{Backpack, MushroomOfLostThoughts, Organic, lb / 10, 25 * sp, "item852"},
	{Backpack, MushroomOfMeditation, Organic, lb / 10, 25 * sp, "item849"},
	{Backpack, MushroomOfShivering, Organic, lb / 10, 25 * sp, "item851"},
	{Backpack, MushroomOfTheGlow, Organic, lb / 10, 25 * sp, "item843"},
	{Backpack, MushroomOfTheSwirlyMind, Organic, lb / 10, 25 * sp, "item837"},
	{Backpack, MuscleMushroom, Organic, lb / 10, 25 * sp, "item842"},
	{Backpack, MushroomOfEcstasy, Organic, lb / 10, 25 * sp, "item847"},
	{Backpack, MushroomOfHardiness, Organic, lb / 10, 25 * sp, "item841"},
	{Backpack, MushroomOfIndomitabilty, Organic, lb / 10, 25 * sp, "item840"},
	{Backpack, MushroomOfPurity, Organic, lb / 10, 25 * sp, "item848"},
	{Backpack, MushroomOfResilience, Organic, lb / 10, 25 * sp, "item846"},
	{Backpack, MushroomOfTheInnerLight, Organic, lb / 10, 25 * sp, "item850"},
	// Keys
	{Backpack, KeyDoor, Iron, lb / 10, 2 * gp, "item350"}, // Key, that open locked door
	{Backpack, KeyChest, Iron, lb / 10, 3 * gp, "item351"}, // Key, that open locked chest
	{Backpack, KeyDoorChest, Iron, lb / 10, 10 * gp, "item352"}, // Universal key, that open any door or chest
	{Backpack, KeyDoorSpecial, Iron, lb / 10, 20 * gp, "item353"}, // Key, that open special locked door
	{Backpack, KeyChestSpecial, Iron, lb / 10, 20 * gp, "item354"}, // Key, that open special locked chest
	// Gems
	{Backpack, WhiteGem, Crystal, gmw, 5 * gp, "item402"},
	{Backpack, YellowGem, Crystal, gmw, 15 * gp, "item406"},
	{Backpack, BlueGem, Crystal, gmw, 30 * gp, "item404"},
	{Backpack, GreenGem, Crystal, gmw, 60 * gp, "item405"},
	{Backpack, RedGem, Crystal, gmw, 120 * gp, "item403"},
	{Backpack, WhiteGem, Crystal, gmw, 5 * gp, "item401"},
	{Backpack, WhiteGem, Crystal, gmw, 8 * gp, "item401"},
	{Backpack, WhiteGem, Crystal, gmw, 10 * gp, "item401"},
	{Backpack, WhiteGem, Crystal, gmw, 15 * gp, "item401"},
	{Backpack, WhiteGem, Crystal, gmw, 20 * gp, "item401"},
	{Backpack, YellowGem, Crystal, gmw, 15 * gp, "item399"},
	{Backpack, YellowGem, Crystal, gmw, 20 * gp, "item399"},
	{Backpack, YellowGem, Crystal, gmw, 25 * gp, "item399"},
	{Backpack, YellowGem, Crystal, gmw, 35 * gp, "item400"},
	{Backpack, YellowGem, Crystal, gmw, 50 * gp, "item400"},
	{Backpack, BlueGem, Crystal, gmw, 30 * gp, "item393"},
	{Backpack, BlueGem, Crystal, gmw, 40 * gp, "item393"},
	{Backpack, BlueGem, Crystal, gmw, 60 * gp, "item393"},
	{Backpack, BlueGem, Crystal, gmw, 80 * gp, "item396"},
	{Backpack, BlueGem, Crystal, gmw, 120 * gp, "item396"},
	{Backpack, GreenGem, Crystal, gmw, 60 * gp, "item394"},
	{Backpack, GreenGem, Crystal, gmw, 80 * gp, "item394"},
	{Backpack, GreenGem, Crystal, gmw, 100 * gp, "item394"},
	{Backpack, GreenGem, Crystal, gmw, 150 * gp, "item394"},
	{Backpack, GreenGem, Crystal, gmw, 250 * gp, "item394"},
	{Backpack, RedGem, Crystal, gmw, 120 * gp, "item392"},
	{Backpack, RedGem, Crystal, gmw, 150 * gp, "item392"},
	{Backpack, RedGem, Crystal, gmw, 200 * gp, "item392"},
	{Backpack, RedGem, Crystal, gmw, 300 * gp, "item392"},
	{Backpack, RedGem, Crystal, gmw, 500 * gp, "item392"},
	// Coins
	{Backpack, SP, Silver, 1 * lb, 1 * sp, "items37"},
	{Backpack, SP, Gold, 1 * lb, 1 * gp, "items37"},
};

template<> slice<itemn> random_group<itemn>(itemn v) {
	static itemn random_armor[] = {
		Robe, Robe, Robe, Robe,
		LeatherArmor, LeatherArmor, LeatherArmor, LeatherArmor, LeatherArmor, LeatherArmor,
		StuddedArmor, StuddedArmor, StuddedArmor,
		HideArmor, HideArmor,
		ScaleMail, ScaleMail,
		ChainMail,
		PlateMail
	};
	static itemn random_armor_or_shield[] = {
		RandomArmor, RandomArmor, RandomArmor,
		RandomShield
	};
	static itemn random_coins[] = {SP, SP, SP, GP};
	static itemn random_food[] = {
		Ration,
		Bread, Bread, SpiderBread, ElvenBread,
		Apple, Meat, SaltedMeat,
	};
	static itemn random_gem[] = {
		WhiteGem, WhiteGem, WhiteGem, WhiteGem, WhiteGem, WhiteGem, WhiteGem, WhiteGem,
		YellowGem, YellowGem, YellowGem, YellowGem, YellowGem,
		BlueGem, BlueGem, BlueGem, BlueGem,
		GreenGem, GreenGem,
		RedGem
	};
	static itemn random_gem_blue[] = {
		Sodalite, Sodalite, Sodalite, Sodalite, Sodalite, Sodalite, Sodalite, Sodalite, Sodalite,
		LapisLazuli, LapisLazuli, LapisLazuli, LapisLazuli, LapisLazuli,
		Aquamarine, Aquamarine, Aquamarine,
		Tanzanite, Tanzanite,
		BlueSapphire
	};
	static itemn random_gem_green[] = {
		GreenAventurine, GreenAventurine, GreenAventurine, GreenAventurine, GreenAventurine, GreenAventurine, GreenAventurine, GreenAventurine, GreenAventurine,
		Malachite, Malachite, Malachite, Malachite, Malachite,
		Peridot, Peridot, Peridot,
		Jadeite, Jadeite,
		Emerald
	};
	static itemn random_gem_red[] = {
		RedJasper, RedJasper, RedJasper, RedJasper, RedJasper, RedJasper, RedJasper, RedJasper,
		Carnelian, Carnelian, Carnelian, Carnelian, Carnelian,
		RedGarnet, RedGarnet, RedGarnet,
		RedSpinel, RedSpinel,
		Ruby};
	static itemn random_gem_yellow[] = {
		YellowJasper, YellowJasper, YellowJasper, YellowJasper, YellowJasper, YellowJasper, YellowJasper, YellowJasper, YellowJasper,
		Citrine, Citrine, Citrine, Citrine, Citrine,
		YellowGarnet, YellowGarnet, YellowGarnet,
		GoldenTopaz, GoldenTopaz,
		Heliodor
	};
	static itemn random_gem_white[] = {
		RockCrystal, RockCrystal, RockCrystal, RockCrystal, RockCrystal, RockCrystal, RockCrystal, RockCrystal, RockCrystal,
		MilkyQuartz, MilkyQuartz, MilkyQuartz, MilkyQuartz, MilkyQuartz,
		WhiteAgate, WhiteAgate, WhiteAgate,
		Moonstone, Moonstone,
		WhiteOpal
	};
	static itemn random_herbs[] = {
		RandomHerbCommon, RandomHerbCommon, RandomHerbCommon, RandomHerbCommon, RandomHerbCommon, RandomHerbCommon,
		RandomHerbUncommon, RandomHerbUncommon, RandomHerbUncommon,
		RandomHerbRare
	};
	static itemn random_ignot[] = {
		IronIngot, IronIngot, IronIngot, IronIngot, IronIngot, IronIngot, IronIngot, IronIngot,
		GoldIngot, GoldIngot, GoldIngot, GoldIngot,
		MithralIngot, MithralIngot,
		AdamantiumIngot
	};
	static itemn random_jewelry[] = {
		RandomGemWhite, RandomGemWhite, RandomGemWhite, RandomGemWhite, RandomGemWhite, RandomGemWhite, RandomGemWhite, RandomGemWhite,
		RandomYellowGem, RandomYellowGem, RandomYellowGem, RandomYellowGem, RandomYellowGem,
		RandomGemBlue, RandomGemBlue, RandomGemBlue, RandomGemBlue,
		RandomGemGreen, RandomGemGreen
	};
	static itemn random_loot[] = {
		RandomArmorOrShield, RandomWeapon, RandomFood, RandomPotion, RandomTome, RandomKey, RandomScroll,
	};
	static itemn random_ore[] = {
		IronOre, IronOre, IronOre, IronOre, IronOre, IronOre, IronOre, IronOre, IronOre, IronOre,
		GoldOre, GoldOre, GoldOre, GoldOre, GoldOre,
		MithralOre, MithralOre,
		AdamantiumOre,
	};
	static itemn random_potion[] = {
		BluePotion, BluePotion, BluePotion, BluePotion, BluePotion, BluePotion, BluePotion, BluePotion,
		GreenPotion, GreenPotion, GreenPotion, GreenPotion,
		RedPotion
	};
	static itemn random_scroll[] = {
		ScrollLow, ScrollLow, ScrollLow, ScrollLow, ScrollLow, ScrollLow, ScrollLow, ScrollLow,
		ScrollMedium, ScrollMedium, ScrollMedium, ScrollMedium, ScrollMedium,
		ScrollHigh, ScrollHigh, ScrollHigh, ScrollHigh,
		ScrollVeryHigh, ScrollVeryHigh,
		ScrollPowerful
	};
	static itemn random_tome[] = {
		BlueTome, BlueTome, BlueTome, BlueTome, BlueTome, BlueTome, BlueTome, BlueTome,
		GreenTome, GreenTome, GreenTome, GreenTome,
		RedTome,
	};
	static itemn random_keys[] = {
		KeyDoor, KeyDoor, KeyDoor, KeyChest, KeyChest, KeyChest, KeyDoorChest
	};
	static itemn random_lags[] = {Lag, Lag, Lag, Lag, LagBig};
	static itemn random_treasure[] = {RandomCoins, RandomCoins, RandomCoins, RandomCoins, RandomCoins, RandomCoins, RandomCoins, RandomCoins, RandomCoins, RandomGem};
	static itemn random_small_blades[] = {Dagger, Dagger, ShortSword, Scimitar};
	static itemn random_blades[] = {ShortSword, LongSword, GreatSword};
	static itemn random_martial_weapons[] = {Staff, Spear, Spear, Axe, Axe, Mace, Mace, WarHammer, WarHammer, GreatMace, GreatAxe};
	static itemn random_missile_weapons[] = {ShortBow, ShortBow, LongBow, Crossbow, HeavyCrossbow};
	static itemn random_shield[] = {ShieldSmall, ShieldMedium, ShieldMedium, ShieldMedium, ShieldLarge, ShieldLarge, ShieldTower};
	static itemn random_weapon[] = {RandomBladesSmall, RandomBlades, RandomMartialWeapon, RandomMartialWeapon, RandomMissileWeapon};
	static itemn common_herbs[] = {BurbRoot, PepperPetal, Stomafillia, Stomacemptia};
	static itemn uncommon_herbs[] = {AlrauniaAntidote, MorgiaRoot, MossOfMareilon, Spenseweed};
	static itemn rare_herbs[] = {CurariaMancox, DemonDaisy, DevilsRose};
	static itemn random_mushroom[] = {RandomCommonMushroom, RandomCommonMushroom, RandomCommonMushroom, RandomCommonMushroom, RandomCommonMushroom, RandomCommonMushroom, RandomRareMushroom};
	static itemn random_common_mushroom[] = {FlyMushroom, MushroomOfEnergy, MushroomOfImmobility, MushroomOfKaboom, MushroomOfLostThoughts, MushroomOfMeditation, MushroomOfShivering, MushroomOfTheGlow, MushroomOfTheSwirlyMind};
	static itemn random_rare_mushroom[] = {MuscleMushroom, MushroomOfEcstasy, MushroomOfHardiness, MushroomOfIndomitabilty, MushroomOfPurity, MushroomOfResilience, MushroomOfTheInnerLight};
	static itemn random_rod[] = {BlueRod, GreenRod, RedRod};
	switch(v) {
	case RandomArmor: return random_armor;
	case RandomArmorOrShield: return random_armor_or_shield;
	case RandomBlades: return random_blades;
	case RandomBladesSmall: return random_small_blades;
	case RandomCoins: return random_coins;
	case RandomCommonMushroom: return random_common_mushroom;
	case RandomFood: return random_food;
	case RandomGem: return random_gem;
	case RandomGemBlue: return random_gem_blue;
	case RandomGemGreen: return random_gem_green;
	case RandomGemWhite: return random_gem_white;
	case RandomHerb: return random_herbs;
	case RandomHerbCommon: return common_herbs;
	case RandomHerbRare: return rare_herbs;
	case RandomHerbUncommon: return uncommon_herbs;
	case RandomIgnot: return random_ignot;
	case RandomJewelry: return random_jewelry;
	case RandomKey: return random_keys;
	case RandomLag: return random_lags;
	case RandomLoot: return random_loot;
	case RandomMartialWeapon: return random_martial_weapons;
	case RandomMissileWeapon: return random_missile_weapons;
	case RandomMushroom: return random_mushroom;
	case RandomOre: return random_ore;
	case RandomPotion: return random_potion;
	case RandomRareMushroom: return random_rare_mushroom;
	case RandomRod: return random_rod;
	case RandomScroll: return random_scroll;
	case RandomShield: return random_shield;
	case RandomTome: return random_tome;
	case RandomTreasure: return random_treasure;
	case RandomWeapon: return random_weapon;
	case RandomYellowGem: return random_gem_yellow;
	default: return {};
	}
}

static int get_power_count(const variant* source) {
	if(!source)
		return 0;
	for(auto i = 0; i < 8; i++) {
		if(!source[i])
			return i;
	}
	return 8;
}

variant item::getpower() const {
	if(countable())
		return Variant;
	auto pv = powers();
	if(!pv)
		return variant();
	return pv[power];
}

static int find_power(const variant* source, variant v) {
	for(auto i = 0; i < 8; i++) {
		if(source[i] == v)
			return i;
	}
	return -1;
}

bool item::setpower(variant v) {
	if(countable())
		return false;
	auto n = find_power(powers(), v);
	if(n == -1)
		return false;
	power = n;
	return true;
}

bool item::setpower() {
	if(countable())
		return false;
	auto source = powers();
	if(!source)
		return false;
	auto is_magical = source[0].operator bool();
	if(!is_magical) {
		// If first item is empthy power, then this is item, that can be powerless.
		// Exclude this case.
		auto count = get_power_count(source + 1);
		if(!count)
			return false;
		power = 1 + xrand(count);
	} else
		power = xrand(get_power_count(source));
	return true;
}

bool item::ispower(variant v) const {
	if(!v)
		return false;
	return getpower() == v;
}

static itemn get_ammo(itemn v) {
	switch(v) {
	case LongBow: case ShortBow: return Arrow;
	case Crossbow: return Bolt;
	default: return (itemn)0;
	}
}

int decoy_chance(itemn v) {
	switch(v) {
	case BloodyRemains: return 30;
	case Meat: return 20;
	case Bread: case SpiderBread: return 10;
	case Apple: case ElvenBread: return 5;
	default: return 0;
	}
}

bool item::ismagical() const {
	// Item is magical if is not mudane, if power filled and if power zero and no empty power.
	if(magic != Mundane)
		return true;
	if(power)
		return true;
	auto source = powers();
	if(!source)
		return false;
	return source[0].u != 0;
}

bool item::is(wearn v) const {
	switch(v) {
	case FingerLeft: case FingerRight:
		return wear() == FingerRight;
	default:
		return wear() == v;
	}
}

void item::consume(messagen msg_broke_away) {
	if(isnatural())
		return;
	if(countable()) {
		if(msg_broke_away)
			act(msg_broke_away, GlowBlack);
		if(count)
			count--;
		else
			clear();
	} else {
		switch(magic) {
		case Blessed:
			// RULE: Blessed don't always use charge
			if(chance(40))
				return;
			break;
		case Artifact:
			// RULE: Artifact don't always use charge
			if(chance(90))
				return;
			break;
		default:
			// RULE: Mundane item don't always use charge
			if(chance(20))
				return;
			break;
		}
		if(hits == 3) {
			if(msg_broke_away)
				act(msg_broke_away);
			clear();
		} else
			hits++;
	}
}

bool item::is(featn v) const {
	return item_data[type].feats.is(v);
}

void item::setslot(item& v) {
	auto s = equiped();
	if(s == Ammunition || s >= Backpack)
		join(v);
	else {
		iswap(*this, v);
		need_update_items = true;
	}
}

void item::join(item& v) {
	if(!type) {
		*this = v;
		v.clear();
		need_update_items = true;
	} else {
		if(type != v.type || !v.countable())
			return;
		if(count >= item_count_limit)
			return;
		int new_count = count + v.count;
		if(new_count > item_count_limit) {
			v.count = new_count - item_count_limit;
			count = item_count_limit;
		} else {
			count = (unsigned char)new_count;
			v.clear();
		}
		need_update_items = true;
	}
}

const char* get_power_name(variant v) {
	switch(v.type) {
	case Ability: return power_names[v.value];
	// case Feat: return feat_power_names[v.value];
	case Spell: return spell_power_names[v.value];
	default: return power_names[0];
	}
}

static void add_weapon_info(stringbuilder& sb, const item& it) {
	sb.adds("(%1i/%2i/%3i)", it.attack(), it.parry(), it.damage());
	if(it.is(TwoHanded))
		sb.adds(getnm(MsgTwoHands));
}

static void add_info(stringbuilder& sb, int v1, int v2, int v3, int v4) {
	sb.adds("(%1i/%2i)[%3i,%4i]", v1, v2, v3, v4);
}

const char* item::description() const {
	static char temp[160];
	stringbuilder sb(temp); sb.clear();
	auto w = wear();
	switch(w) {
	case MeleeWeapon: case MeleeDefence: case RangedWeapon:
		if(type >= ShieldSmall && type <= ShieldTower)
			add_info(sb, attack(), parry(), armor(), block());
		else
			add_weapon_info(sb, *this);
		break;
	case Torso: case Head: case Neck: case Girdle:
	case Backward: case Gloves: case Elbows:
	case Legs:
		add_info(sb, attack(), parry(), armor(), block());
		break;
	default:
		break;
	}
	sb.lower();
	return temp;
}

const char* item::name() const {
	return getnm(type);
}

const char* item::namefull() const {
	static char temp[160];
	stringbuilder sb(temp);
	auto pn = getnm(type);
	auto gi = gender_by_name(pn);
	if(countable()) {
		sb.adds(pn);
		if(countable() && count > 1)
			sb.adds("x%1i", count);
	} else {
		if(identified_cba) {
			if(magic)
				sb.adds(getnm((magicn)(gi * 4 + magic)));
		} else
			sb.adds(getnm((magicn)(gi * 4)));
		sb.adds(pn);
		if(identified) {
			auto pw = getpower();
			if(pw)
				sb.adds(get_power_name(pw));
		}
	}
	sb.lower();
	return temp;
}

bool wearable::equip(item& it) {
	auto w = it.wear();
	if(w == Backpack || wears[w])
		return false;
	wears[w].setslot(it);
	return true;
}

void wearable::additem(item& it, bool try_equip) {
	if(it.iscoins()) {
		money += it.cost();
		it.clear();
		need_update_items = true;
		return;
	}
	if(try_equip && equip(it))
		return;
	auto pc = owner();
	if(pc) {
		pc->examine(it);
		add_item(0xFFFF, getbsi(pc), it);
	}
}

void wearable::additem(itemn type, unsigned char count) {
	item it(random(type));
	it.loot();
	if(it.countable()) {
		it.count = count;
		if(!it.count)
			it.count = 1;
	}
	additem(it, false);
}

int wearable::totalweight() const {
	auto r = 0;
	for(auto& v : wears) {
		if(v)
			r += v.weight();
	}
	return r;
}

void add_item(short unsigned area_index, short unsigned index, item& v) {
	if(!v || index==0xFFFF)
		return;
	for(auto& e : bsdata<itemlay>()) {
		if(e.area_index == area_index && e.index == index)
			e.join(v);
	}
	if(!v) {
		need_update_items = true;
		return;
	}
	auto p = bsdata<itemlay>::addz();
	if(!p)
		return;
	p->area_index = area_index;
	p->index = index;
	p->join(v);
	need_update_items = true;
}

void update_items() {
	if(!need_update_items)
		return;
	need_update_items = false;
	items.clear();
	for(auto& e : bsdata<itemlay>()) {
		if(e && e.ispresent())
			items.add(&e);
	}
}

int area_count(short unsigned area_index, short unsigned index, itemn type) {
	auto result = 0;
	for(auto& e : bsdata<itemlay>()) {
		if(!e || e.area_index != area_index || e.index != index || !e.is(type))
			continue;
		result += e.getcount();
	}
	return result;
}

void area_use(short unsigned area_index, short unsigned index, itemn type, int need_count) {
	for(auto& e : bsdata<itemlay>()) {
		if(!e || e.area_index != area_index || e.index != index)
			continue;
		e.use(type, need_count);
	}
}

bool item::unequip() {
	auto p = owner();
	if(!p)
		return false;
	if(is(Cursed)) {
		identified = 1;
		p->say(SayItsMine);
		return false;
	}
	add_item(0xFFFF, getbsi(p), *this);
	return operator bool();
}

void item::act(messagen v, glown glow) const {
	auto p = owner();
	if(!p || !p->ispresent() || !area_is(p->index, Visible))
		return;
	pushvalue<stringvar_name> push(getnm(type));
	pushvalue<stringvar_gender> push_gender(gender_by_name(stringvar_name));
	print(getnm(v), getnm(glow));
}

void item::create(int chance_blessed, int chance_cursed, int chance_power) {
	if(countable())
		return;
	auto ps = powers();
	if(ps && (ps[0] || chance(chance_power)))
		setpower();
	if(chance(chance_cursed))
		magic = Cursed;
	else if(chance(chance_blessed)) {
		magic = Blessed;
		if(chance(chance_blessed / 3))
			magic = Artifact; // Very rare item
	}
}

void item::loot() {
	switch(type) {
	case Arrow: case Bolt: count = xrand(3, 18); break;
	case GP: case SP: count = xrand(4, 24); break;
	case Torch: count = xrand(1, 3); break;
	default: break;
	}
}

int item::price(int skill, int shop_skill) const {
	return price() * (160 + shop_skill - skill) / 100;
}

void add_equipment(itemn type, bool add_to_inventory) {
	type = random(type);
	item it(type);
	it.loot();
	it.create();
	player->equip(it);
	if(add_to_inventory) {
		if(it)
			add_item(0xFFFF, getbsi(player), it);
	}
	auto ammo = get_ammo(type);
	if(ammo)
		add_equipment(ammo, add_to_inventory);
}

bool item::is(itemn v) const {
	if(type == v || item_data[type].basic == v)
		return true;
	if(v >= LastItem + 1 && (is_inside(type, v) || is_inside(item_data[type].basic, v)))
		return true;
	return false;
}