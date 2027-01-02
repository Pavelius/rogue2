#include "area.h"
#include "answers.h"
#include "bsdata.h"
#include "collectiona.h"
#include "collection.h"
#include "creature.h"
#include "creaturea.h"
#include "draw_effect.h"
#include "effect.h"
#include "enchant.h"
#include "game.h"
#include "generate.h"
#include "print.h"
#include "pushvalue.h"
#include "quest.h"
#include "rand.h"
#include "slice.h"
#include "stringbuilder.h"
#include "stringset.h"
#include "variant.h"

collection actions;
extern const char* statue_history[100];

static void apply_effect(void* object, effectn spell);

struct crafti {
	itemn		type;
	variant		power;
	itemn		consume[4]; // Consume this distinct raw materials.
};
struct spelli {
	effectn		id;
	variantn	target;
	int			mana;
	featable	flags;
	formulan	check;
	itemn		tool;
	formulan	penalty;
};
static spelli spell_data[] = {
	{CureLightWounds, Monster, 5, {Local}},
	{CureSeriousWounds, Monster, 8, {Local}},
	{CureCriticalWounds, Monster, 11, {Local}},
	{CureAll, Monster, 30, {Local}},
	{CureDisease, Monster, 20, {Local}},
	{CurePoison, Monster, 20, {Local}},
	{CureDraining, Monster, 20, {Local}},
	{RestoreMana, Monster, 0, {Local}},
	{MageArmor, Spell, 10},
	{MageShield, Monster, 5},
	{BloodLust, Monster, 4},
	{LightSpell, Spell, 3},
	{Mending, Item, 10},
	{Sleep, Monster, 7, {All, Enemy}},
	{Web, Tile, 7},
	{SummonAnimals, Spell, 20},
	{SummonMinions, Spell, 8},
	{SummonUndead, Spell, 15},
	{DarknessSpell, Spell, 5},
	{BlessItem, Item, 100},
	{CurseItem, Item, 50},
	{DetectEvilItem, Item, 10},
	{DetectMagicItem, Item, 10},
	{IdentifyItem, Item, 10},
	{UncurseItem, Item, 20},
	{EnchantItem, Item, 300},
	{CreateArtifact, Item, 1000},
	{BurningHands, Monster, 4, {All, Enemy, Local}},
	{FireBolt, Monster, 8, {Enemy}},
	{IceSpear, Monster, 8, {Enemy}},
	{MagicMissile, Monster, 4, {Enemy}},
	{Entaglement, Tile, 5, {Enemy}},
	{HorrorScare, Monster, 6, {All, Enemy, Local}},
	{TurnUndead, Monster, 7, {All, Enemy}},
	{MindBurn, Monster, 5, {Enemy}},
	{CharmPerson, Monster, 20},
	{Gate, Tile, 50},
	{Teleport, Tile, 40},
	// Actions
	{StealCoins, Monster, 0, {Local}, ChanceStealMoney},
	{OpenChestLock, Feature, 0, {Local, LongTimeAction}, ChancePickChestLock},
	{CreatePotion, Feature, 0, {LongTimeAction}, ChanceCreatePotion},
	{RepairWeapon, Item, 0, {LongTimeAction}, ChanceRepairWeapon},
	{CraftWeapon, Spell, 0, {LongTimeAction}, ChanceRepairWeapon},
	{Donate, Feature, 0, {Local}},
	{Pray, Feature, 0, {Local, LongTimeAction, UseUntrained}, ChanceGodBlessing},
	{GemCutting, Item, 0, {LongTimeAction}},
	{CutWoods, Feature, 0, {Local, LongTimeAction, ToolRequired, UseUntrained}, ChanceCutTree, Axe},
	{GainHerbs, Feature, 0, {Local, LongTimeAction}, ChanceGainHerb},
	{MineCave, Tile, 0, {Local, LongTimeAction, ToolRequired, UseUntrained}, ChanceMineWall, PickAxe},
	{MeldOre, Item, 0, {LongTimeAction}, ChanceMeldOre},
	{KillInnocent, Monster, 0, {Local}, ChanceBackstabbing},
	{SearchRoom, Site, 0, {LongTimeAction, HumanOnly}, ChanceFindItems},
	{LearnStatue, Feature, 0, {Local, LongTimeAction}, ChanceLearnForgottenStory},
	{TalkQuest, Monster, 0, {Local, HumanOnly}},
	{TalkToNpc, Monster, 0, {Local, HumanOnly}, ChanceGatherInformation},
	{TalkToPlayer, Monster, 0, {Local, NpcOnly}},
}; static_assert(sizeof(spell_data) / sizeof(spell_data[0]) == LastEffect + 1, "Invalid spells description count");

struct prayi {
	prayn		id;
	int			cost;
	featuren	altar;
	abilityn	feel;
	speechn		success;
};
static prayi prayers[] = {
	{PrayHits, 1, NoFeature, Hits, DietySayHeal},
	{PrayMana, 1, NoFeature, Mana, DietySayMana},
	{PraySanity, 1, NoFeature, Illness, DietySayCureDisease},
	{PrayAbjurance, 1, NoFeature, Armor, DietySayProtection},
	{PrayRestoration, 1, NoFeature, StrenghtDrained, DietySayRestore},
	{PrayKnowledge, 1, NoFeature, {}, DietySayIdentify},
	{PrayDesecrate, 1, NoFeature, {}, DietySayUncurse},
	{PrayDeathward, 2, AltarGood, {}, {}},
	{PraySecrets, 2, AltarNeutral, {}, {}},
	{PrayRage, 2, AltarEvil, {}, {}},
	{PrayBlessing, 3, NoFeature, {}, DietySayBlessItem},
	{PrayMiracle, 6, NoFeature, {}, DietySayArtifact},
}; static_assert(lenghtof(prayers) == PrayMiracle + 1);

int get_mana(effectn v) {
	return spell_data[v].mana;
}

int get_action_cost(effectn v) {
	return 100;
}

variantn get_target(effectn v) {
	return spell_data[v].target;
}

static bool is_near(short unsigned index, featuren v) {
	return area_nearest(index, v, 1) != 0xFFFF;
}

bool is_spell_hostile(unsigned char v) {
	return spell_data[v].flags.is(Enemy);
}

bool is_spell_combat(unsigned char v) {
	switch(v) {
	case SummonAnimals: case SummonMinions: case SummonUndead:
		return true;
	default:
		return is_spell_hostile(v);
	}
}

static bool feature_is_trap(short unsigned n) {
	return is_trap(area->features[n]);
}

static bool feature_is_hidden_trap(short unsigned n) {
	return is_trap(area->features[n]) && area_is(n, Hidden);
}

static bool feature_is_hidden_door(short unsigned n) {
	return area->features[n] == DoorHidden && area_is(n, Hidden);
}

static bool is_close(unsigned char v) {
	return spell_data[v].flags.is(Local);
}

static bool is_kickable(effectn spell) {
	if(!spell_data[spell].tool)
		return false; // Only action with tool is valid
	if(!spell_data[spell].flags.is(ToolRequired))
		return false; // Tool must be required
	auto target = get_target(spell);
	if(target != Tile && target != Feature)
		return false; // Only area target is valid
	return true;
}

static int get_penalty(variantn target, void* object, formulan formula) {
	if(!formula)
		return 0;
	switch(target) {
	case Monster: return ((creature*)object)->get(formula);
	default: return 0;
	}
}

static void area_set_near(short unsigned i, areafn v, int maximum) {
	directionn source[] = {North, South, East, West, NorthEast, SouthEast, NorthWest, SouthWest};
	zshuffle(source, lenghtof(source));
	if(maximum > lenghtof(source))
		maximum = lenghtof(source);
	for(auto i = 0; i < maximum; i++)
		area_set(to(i, source[i], i), v);
}

static bool summon_monsters(monstern monster, short unsigned index, bool check_presence, bool is_hostile, bool run) {
	if(!monster)
		return false; // You don't have any minions
	pushvalue<player> push;
	auto master = getbsi(player);
	if(check_presence) {
		if(is_present(index, 3, monster))
			return false; // Your minions already present in the sight.
	}
	if(run) {
		for(auto i = xrand(1, 3); i > 0; i--)
			create_minion(index, monster);
	}
	return true;
}

static void consume_tool(itemn type, int chance_degrade = 15) {
	if(chance(chance_degrade)) {
		auto wear = item_data[type].wear;
		if(player->wears[wear])
			player->wears[wear].consume(ItemCrushingOut);
	}
}

static itemn get_ingot(itemn ore) {
	switch(ore) {
	case IronOre: return IronIngot;
	case GoldOre: return GoldIngot;
	case MithralOre: return MithralIngot;
	case AdamantiumOre: return AdamantiumIngot;
	default: return NoItem;
	}
}

static unsigned char craft_item(formulan id) {
	unsigned char result = 0;
	if(player->roll(id)) {
		result++;
		if(player->roll(id, -10)) {
			result++;
			if(player->roll(id, -20)) {
				result++;
				if(player->roll(id, -30))
					result++;
			}
		}
	}
	return result;
}

static bool speech_help(creature* player, helpn type, bool run) {
	collectiona source;
	switch(type) {
	case HelpHeroesCount:
		select_heroes(source);
		if(!source)
			return false;
		if(run)
			player->say(str(getnm(type), source.count));
		break;
	case HelpHeroRecognize:
		select_heroes(source);
		if(!source)
			return false;
		if(run) {
			auto p = (creature*)source.random();
			player->say(str(getnm(type), p->name(), getnm(get_race(p->type)), getnm(p->background)));
		}
		break;
	default:
		return false;
	}
	return true;
}

static bool speech_help(creature* player) {
	collection source;
	for(auto n = (helpn)0; n <= LastHelp; n = helpn(n + 1)) {
		if(speech_help(player, n, false))
			source.add(n);
	}
	if(!source)
		return false;
	auto n = (helpn)source.random();
	return speech_help(player, n, true);
}

static slice<tipn> get_tips(monstern type) {
	static tipn dwarven_smith_tips[] = {TipsArmor, TipsMagicItem, TipsWeapon};
	static tipn beggar_tips[] = {TipsAdventure, TipsRace};
	switch(player->type) {
	case DwarfSmith: return dwarven_smith_tips;
	case Beggar: case BeggarFemale: return beggar_tips;
	default: return {};
	}
}

static bool speak_tips(creature* player) {
	auto source = get_tips(player->type);
	if(!source)
		return false;
	player->say(source.data[xrand() % source.count]);
	return true;
}

static void learn_statue_text(bool pass_test) {
	player->act(' ', getnm(PlayerLearnStatue));
	if(pass_test) {
		static abilityn effect[] = {History, Mana, Wits, Experience};
		player->major(maprnd(effect), 1, true);
	}
	player->act('\n', "[%1]", statue_history[game.statues++]);
	if(game.statues >= lenghtof(statue_history))
		end_game(WinStatuesHistory);
}

static unsigned char choose_human(const char* cancel, const char* header, int menu_Width = -1) {
	pushvalue<answers::header> push_header(header);
	if(player->ishuman())
		return (unsigned char)choose_menu(getnm(Cancel), 0, menu_Width, -1, false, 0xFF);
	else {
		auto result = (unsigned char)an.random();
		an.clear();
		return result;
	}
}

static void pray_effect(bool success, featuren altar) {
	auto faith = player->get(Faith);
	for(auto& e : prayers) {
		if(e.cost > faith)
			continue;
		if(e.altar && e.altar != altar)
			continue;
		if(e.id == PraySecrets && !player->ishuman())
			continue; // Traps and secret doors not revealed by npc.
		if(!player->apply(e.id, success, false))
			continue;
		an.add(e.id, getnm(e.id));
	}
	if(!an) {
		player->act(DietyNotAnswer);
		return;
	}
	auto pray = (prayn)choose_human(getnm(Cancel), getnm(WhatPray));
	if(pray == 0xFF)
		return;
	auto& e = prayers[pray];
	if(e.feel) {
		auto b = 1;
		if(e.feel == Illness || e.feel == StrenghtDrained)
			b = -1;
		player->act(' ', get_feel(e.feel, b));
	}
	if(success) {
		if(e.success && chance(60))
			player->hear(e.success);
		else if(chance(90)) {
			switch(altar) {
			case AltarEvil: player->hear(DietySayEvil); break;
			case AltarGood: player->hear(DietySayGood); break;
			default: player->hear(DietySayNeutral); break;
			}
		} else {
			static speechn mystery[] = {DietySayMystery, DietySayMysteryTime, DietySayMysteryStatue};
			player->hear(maprnd(mystery));
		}
	}
	player->apply(e.id, success, true);
	player->add(Faith, -e.cost);
	update_player();
	if(success)
		player->experience += 20;
}

static int get_duration(magicn magic) {
	switch(magic) {
	case Blessed: return Hour * 6;
	case Artifact: return Hour * 24 * 2;
	default: return Hour;
	}
}

static int get_radius(magicn magic) {
	switch(magic) {
	case Blessed: return 6;
	case Artifact: return 20;
	default: return 3;
	}
}

static void set_darkness(short unsigned i) {
	if(i >= mps * mps)
		return;
	if(is_wall(area->tiles[i]))
		return;
	area_set(i, Darkened);
}

static void remove_darkness(short unsigned i) {
	if(i >= mps * mps)
		return;
	area_remove(i, Darkened);
}

static bool set_area_flags(fnareais filter, bool keep, areafn value, bool apply, bool run) {
	for(short unsigned i = 0; i < mps * mps; i++) {
		if(filter(i) != keep)
			continue;
		if(run) {
			if(apply)
				area_set(i, value);
			else
				area_remove(i, value);
		} else
			return true;
	}
	return run;
}

static itemn get_basic_ingridient(itemn craft) {
	switch(craft) {
	case BluePotion: return Stomafillia;
	case GreenPotion: return Stomacemptia;
	case RedPotion: return MorgiaRoot;
	default: return NoItem;
	}
}

static itemn get_item_by_power(const slice<itemn>& items, variant power) {
	for(auto v : items) {
		auto powers = item_data[v].powers;
		if(!powers)
			continue;
		for(auto i = 0; i < 8; i++) {
			if(powers[i] == power)
				return v;
		}
	}
	return NoItem;
}

static void craft_items(const char* header, messagen action, abilityn skill, formulan receipt_count, itemn items, variant* powers, bool success) {
	auto count = player->get(receipt_count);
	if(count > 10)
		count = 10;
	if(!count)
		return;
	auto group = random_group(items);
	if(!group)
		return;
	for(auto i = 0; i < count; i++) {
		auto type = get_item_by_power(group, powers[i]);
		auto ingridient = get_basic_ingridient(type);
		if(ingridient) {
			// Not enough ingredients
			if(!player->getitems(ingridient))
				continue;
		}
		an.add(i, "%1 %-2", getnm(type), get_power_name(powers[i]));
	}
	pushvalue<answers::header> push(header);
	auto result = choose_menu(getnm(Cancel), 0, 240, -1, false, -1);
	if(result == -1)
		return;
	auto power = powers[result];
	auto type = get_item_by_power(group, power);
	auto magic = Mundane;
	auto skill_level = player->get(skill);
	if(success) {
		if(skill_level >= 40 && chance(skill_level / 2)) {
			magic = Blessed;
			if(skill_level >= 80 && chance(skill_level / 3))
				magic = Artifact;
		}
	} else {
		if(!chance(skill_level))
			magic = Cursed;
	}
	item it(type);
	it.magic = magic;
	it.setpower(power);
	player->examine(it);
	player->act(' ', getnm(action), it.namefull());
	player->additem(it, false);
}

bool creature::canuse(effectn v) const {
	switch(v) {
	case RepairWeapon: case CraftWeapon: return is_near(index, Furnance);
	case LearnStatue: return is_near(index, Statue);
	case CreatePotion: return is_near(index, AlchemyTable);
	default: return true;
	}
}

bool creature::cando(effectn v) const {
	auto& ei = spell_data[v];
	if(!ei.flags.is(UseUntrained) && !istrain(formulas[spell_data[v].check].ability))
		return false;
	if(ei.flags.is(ToolRequired)) {
		if(!ei.tool)
			return false;
		if(!wears[item_data[ei.tool].wear].is(ei.tool))
			return false;
	}
	if(ei.flags.is(HumanOnly) && !ishuman())
		return false;
	if(ei.flags.is(NpcOnly) && player->ishuman())
		return false;
	if(!player->canuse(v))
		return false;
	return true;
}

bool creature::apply(effectn v, bool run) {
	if(is(v))
		return false;
	switch(v) {
	case CureLightWounds:
		if(hits >= hits_maximum)
			return false;
		if(run)
			heal(xrand(1, 6) + 1);
		break;
	case CureSeriousWounds:
		if(hits >= hits_maximum)
			return false;
		if(run)
			heal(xrand(2, 12) + 3);
		break;
	case CureCriticalWounds:
		if(hits >= hits_maximum)
			return false;
		if(run)
			heal(xrand(3, 18) + 5);
		break;
	case CureAll:
		if(hits >= hits_maximum)
			return false;
		if(run)
			heal(10000);
		break;
	case CurePoison:
		if(abilities[Poison] <= 0)
			return false;
		if(run) {
			fixmsg(getnm(MsgCurePoison), abilities[Poison], GlowGreen);
			abilities[Poison] = 0;
		}
		break;
	case CureDisease:
		if(abilities[Illness] <= 0)
			return false;
		if(run) {
			fixmsg(getnm(MsgCurePoison), abilities[Illness], GlowGreen);
			abilities[Illness] = 0;
		}
		break;
	case CureDraining:
		if(abilities[StrenghtDrained] == 0 && abilities[DexterityDrained] == 0 && abilities[WitsDrained] == 0)
			return false;
		if(run) {
			fixmsg(getnm(MsgUndrain), 0, GlowGreen);
			abilities[StrenghtDrained] = 0;
			abilities[DexterityDrained] = 0;
			abilities[WitsDrained] = 0;
		}
		break;
	case RestoreMana:
		if(mana >= mana_maximum)
			return false;
		if(run)
			restore(10000);
		break;
	case MageArmor:
		if(run)
			enchant(MageArmor, (xrand(3, 5) + player->get(Level) / 3) * Hour);
		break;
	case MageShield:
		if(run)
			enchant(MageShield, (1 + player->get(Level) / 3) * 10 * Minute);
		break;
	case BloodLust:
		if(run)
			enchant(BloodLust, (2 + player->get(Level) / 2) * 5 * Minute);
		break;
	case Web:
		if(area_is(index, Webbed))
			return false;
		if(run) {
			area_set(index, Webbed);
			area_set_near(index, Webbed, 1 + player->get(Level) / 4);
		}
		break;
	case MindBurn:
		if(get(Wits) < 5)
			return false;
		if(run) {
			auto v = xrand(1, 10) + player->get(Level) / 3;
			if(v > mana) {
				v -= mana;
				damage(v);
			} else {
				mana -= v;
				fixmsg("%1i", v, GlowBlue);
			}
		}
		break;
	case BurningHands:
		if(is(FireImmunity))
			return false;
		if(run)
			damage(xrand(2, 5) + player->get(Level) / 5, FireResistance);
		break;
	case FireBolt:
		if(is(FireImmunity))
			return false;
		if(run)
			damage(xrand(1, 6) + player->get(Level) / 3, FireResistance);
		break;
	case IceSpear:
		if(is(ColdImmunity))
			return false;
		if(run)
			damage(xrand(1, 8) + player->get(Level) / 2, ColdResistance);
		break;
	case LightSpell:
		if(area->darkness() < 2)
			return false;
		if(run)
			enchant(LightSpell, (1 + get(Level)) * 10 * Minute);
		break;
	case DarknessSpell:
		if(run)
			area_set(index, set_darkness, 2 + get(Level) / 3);
		break;
	case TurnUndead:
		if(!is(Undead))
			return false;
		if(run) {
			fixact(SearchVisual);
			damage(xrand(2, 8));
		}
		break;
	case SummonMinions:
		return summon_monsters(get_minions(type), index, true, is(Enemy), run);
	case SummonUndead:
		return summon_monsters(RandomUndeadLow, index, false, is(Enemy), run);
	case SummonAnimals:
		break;
	case StealCoins:
		if(money <= 0 || this == player)
			return false;
		if(run) {
			player->say(SayPickPockets);
			auto steal_coins = xrand(6, 36);
			if(steal_coins > money)
				steal_coins = money;
			money -= steal_coins;
			player->money += steal_coins;
		}
		break;
	case TalkToNpc:
		if(!canspeak() || player == this)
			return false;
		if(run) {
			if(isunaware()) {
				say(SayIamBusy);
				break;
			}
			auto alg = getalignment();
			if((alg == Lawful && player->getalignment() == Chaotic)
				|| (alg == Chaotic && player->getalignment() == Lawful)) {
				say(SayYouMustLeave);
				break;
			}
			if(is(NothingToSay)) {
				say(SayNothingToSay);
				break;
			}
			if(type >= FirstMonster && type <= LastMonster) {
				// TODO: Monster speak and help
			} else {
				if(speak_tips(this))
					break;
				if(chance(40) && speech_help(this))
					break;
			}
			say(SayHello);
		}
		break;
	case TalkQuest:
		if(!canspeak() || !isowner() || player == this)
			return false;
		if(run) {
			auto p = find_job(getbsi(this));
			auto pretender = getbsi(player);
			if(!p)
				say(NoQuestForYou);
			else if(p->is(QuestKnown) && p->pass(pretender, true)) {
				say(quest_finish[p->type], p->counter, p->reward);
				add_history(p->type, PassedQuest, p->owner, pretender);
				p->clear();
			} else {
				say(quest_intro[p->type], p->counter, p->reward);
				p->flags.set(QuestKnown);
			}
		}
		break;
	case CraftWeapon:
		break;
	default:
		return false;
	}
	return true;
}

void creature::applyfail(effectn v) {
	switch(v) {
	case StealCoins:
		player->say(SayPickPockets);
		if(chance(25)) {
			say(SayCatchTheives);
			set(Enemy);
		} else
			say(SayThisIsStupid);
		break;
	case TalkToNpc:
		apply(v, true);
		set(NothingToSay);
		break;
	default:
		break;
	}
}

bool item::apply(effectn v, bool run) {
	switch(v) {
	case BlessItem:
		if(countable() || !identified_cba || magic != Mundane)
			return false;
		if(run) {
			act(ItemGrowColor, GlowGreen);
			magic = Blessed;
		}
		break;
	case CreateArtifact:
		if(countable() || !identified_cba || !getpower() || magic != Blessed)
			return false;
		if(run) {
			act(ItemGrowColor, GlowYellow);
			magic = Artifact;
		}
		break;
	case DetectEvilItem:
		if(countable() || identified_cba || magic != Cursed)
			return false;
		if(run)
			identified_cba = 1;
		break;
	case DetectMagicItem:
		if(countable() || identified_cba)
			return false;
		if(run)
			identified_cba = 1;
		break;
	case EnchantItem:
		if(countable() || power || !identified)
			return false;
		if(run) {
		}
		break;
	case IdentifyItem:
		if(countable() || (identified && identified_cba))
			return false;
		if(run) {
			identified = 1; identified_cba = 1;
			act(ItemGrowColor, GlowWhite);
		}
		break;
	case UncurseItem:
		if(countable() || !identified_cba || magic != Cursed)
			return false;
		if(run) {
			act(ItemGrowColor, GlowBlue);
			magic = Mundane;
		}
		break;
	case GemCutting:
		if(type < WhiteGem || type > RedGem)
			return false;
		if(run) {
			auto item_type = type;
			auto item_count = count;
			clear();
			unsigned char results[5] = {};
			for(unsigned char i = 0; i < item_count; i++)
				results[craft_item(ChanceGemCutting)]++;
			for(unsigned i = 0; i < 5; i++) {
				if(!results[i])
					continue;
				auto result = (itemn)(WhiteGem + (item_type - WhiteGem + 1) * 5 + i);
				item v(result);
				v.count = results[i];
				player->additem(v);
				player->act(' ', getnm(PlayerCutGems), getnm(result));
				player->experience += 5 * (i + 1) * v.count;
			}
		}
		break;
	case MeldOre:
		if(!get_ingot(type))
			return false;
		if(run) {
			auto ignot_type = get_ingot(type);
			item ingot(ignot_type, count);
			clear();
			player->additem(ingot);
			player->experience += 4 * ingot.getcount();
		}
		break;
	default:
		return false;
	}
	return true;
}

void item::applyfail(effectn spell) {
	switch(spell) {
	case MeldOre:
		if(!type)
			return;
		if(getcount() <= 1)
			clear(); // One ore just destroyed
		else {
			item ingot(get_ingot(type), count / 2);
			clear();
			player->additem(ingot);
			player->experience += 2 * ingot.getcount();
		}
		break;
	default:
		break;
	}

}

static void add_alignment(featuren type, int value) {
	switch(type) {
	case AltarGood: add_alignment(value); break;
	case AltarEvil: add_alignment(-value); break;
	case AltarNeutral: add_alignment((player->alignment > 0) ? -value : value); break;
	default: break;
	}
}

static void area_apply_fail(short unsigned index, effectn spell) {
	auto f = area->features[index];
	auto t = area->tiles[index];
	switch(spell) {
	case GainHerbs:
		area->features[index] = HerbsEmpty;
		break;
	case OpenChestLock:
		player->act(PlayerFailOpenLock);
		break;
	case Donate:
		add_value(Faith, 1, 0, player->get(FaithMaximum));
		add_alignment(f, 50);
		break;
	case Pray:
		pray_effect(false, f);
		break;
	case CreatePotion:
		craft_items(getnm(CreatePotion), PlayerCraftPotion, Alchemy, AlchemyReceiptCount, RandomPotion, alchemy_potions, false);
		break;
	default:
		break;
	}
}

static bool area_apply(short unsigned index, effectn spell, bool run) {
	auto f = area->features[index];
	auto t = area->tiles[index];
	switch(spell) {
	case CutWoods:
		if(f != Tree && f != TreePalm)
			return false;
		if(run) {
			area->features[index] = NoFeature;
			player->experience += 4;
			if(player->roll(ChanceFindLags)) {
				drop_item(index, Lag);
				player->experience += 5;
			}
		}
		break;
	case GainHerbs:
		if(f != HerbsFew && f != HerbsMany)
			return false;
		if(run) {
			if(f == HerbsFew)
				player->additem(RandomHerb);
			else {
				player->additem(RandomHerb);
				if(chance(60))
					player->additem(RandomHerb);
			}
			player->experience += 10;
			area_apply_fail(index, spell);
		}
		break;
	case MineCave:
		if(t != WallCave)
			return false;
		if(run) {
			auto floor = floor_tile();
			area_set(index, floor);
			area_correct_tiles();
			player->experience += 2;
			if(player->roll(ChanceFindOre)) {
				drop_item(index, RandomOre, 1);
				player->experience += 10;
			}
			if(player->roll(ChanceFindGem)) {
				drop_item(index, RandomGem, 1);
				player->experience += 10;
			}
			if(player->roll(ChanceFindStones)) {
				drop_item(index, Stone, xrand(1, 3));
				player->experience += 5;
			}
			if(player->roll(ChanceFindBoulder)) {
				drop_item(index, Boulder, 1);
				player->experience += 5;
			}
		}
		break;
	case Donate:
		if(player->money < 500)
			return false;
		if(f != AltarGood && f != AltarEvil && f != AltarNeutral)
			return false;
		if(player->get(Faith) >= player->get(FaithMaximum))
			return false;
		if(run) {
			player->money -= 500;
			add_value(Faith, 2, 0, player->get(FaithMaximum));
			add_alignment(f, 100);
		}
		break;
	case Pray:
		if(!player->get(Faith) || (f != AltarGood && f != AltarEvil && f != AltarNeutral))
			return false;
		if(run)
			pray_effect(true, f);
		break;
	case OpenChestLock:
		if(f != ChestLocked)
			return false;
		if(run) {
			player->experience += 10;
			area_set(index, ChestOpen);
		}
		break;
	case CreatePotion:
		if(f != AlchemyTable)
			return false;
		if(run)
			craft_items(getnm(CreatePotion), PlayerCraftPotion, Alchemy, AlchemyReceiptCount, RandomPotion, alchemy_potions, true);
		break;
	default:
		return false;
	}
	return true;
}

bool sitei::apply(effectn spell, bool run) {
	switch(spell) {
	case SearchRoom:
		if(flags.is(SiteSearched))
			return false;
		if(!sites[type].items)
			return false;
		if(owner != 0xFFFF)
			return false;
		if(run) {
			set(SiteSearched);
			player->experience += 50;
			auto item_type = random(sites[type].items);
			player->act(' ', getnm(PlayerFoundItem), getnm(item_type));
			drop_item(player->index, item_type);
		}
		break;
	case LearnStatue:
		if(type != StatueRoom || is(SiteLearned) || game.statues >= lenghtof(statue_history))
			return false;
		if(run) {
			flags.set(SiteLearned);
			learn_statue_text(true);
			player->experience += 50;
		}
		break;
	default:
		return false;
	}
	return true;
}

void sitei::applyfail(effectn spell) {
	switch(spell) {
	case SearchRoom:
		set(SiteSearched);
		player->act(PlayerFoundNothing);
		break;
	case LearnStatue:
		flags.set(SiteLearned);
		learn_statue_text(false);
		break;
	default:
		break;
	}
}

static void creature_range(collectiona& source, short unsigned start_index, short unsigned range, bool keep) {
	auto ps = source.data;
	for(auto p : source.records<creature>()) {
		auto n = area_range(start_index, p->index);
		if((n <= range) != keep)
			continue;
		*ps++ = p;
	}
	source.count = ps - source.data;
}

static void select_targets(collectiona& targets, effectn spell) {
	auto start_index = player->index;
	auto close_range = is_close(spell);
	auto target = get_target(spell);
	targets.clear();
	switch(target) {
	case Tile:
		for(auto d : all_around) {
			auto i1 = to(start_index, d);
			if(i1 == 0xFFFF)
				continue;
			if(!area_apply(i1, spell, false))
				continue;
			targets.add(i2p(i1));
		}
		break;
	case Feature:
		for(auto d : all_around) {
			auto i1 = to(start_index, d);
			if(i1 == 0xFFFF)
				continue;
			if(!area->features[i1])
				continue;
			if(!area_apply(i1, spell, false))
				continue;
			targets.add(i2p(i1));
		}
		break;
	case Item:
		for(auto& e : player->wears) {
			if(!e)
				continue;
			if(e.apply(spell, false))
				targets.add(&e);
		}
		if(!player->is(Local)) { // Optimization. In 90% not locals not possesed items.
			for(auto p = player->nextitem(0); p; p = player->nextitem(p)) {
				if(p->apply(spell, false))
					targets.add(p);
			}
		}
		break;
	case Monster:
		if(is_spell_hostile(spell)) {
			for(auto p : enemies) {
				if(p->apply(spell, false))
					targets.add(p);
			}
		} else {
			for(auto p : parcipants) {
				if(p->apply(spell, false))
					targets.add(p);
			}
		}
		if(close_range)
			creature_range(targets, start_index, 1, true);
		break;
	case Spell:
		if(player->apply(spell, false))
			targets.add(player);
		break;
	case Site:
		if(player->site_id == 0xFFFF)
			break;
		if(bsdata<sitei>::elements[player->site_id].apply(spell, false))
			targets.add(bsdata<sitei>::elements + player->site_id);
		break;
	default:
		break;
	}
}

static bool enchant_item(creature* player, effectn spell, bool blessing, bool run, int return_faith = 0) {
	collectiona targets;
	select_targets(targets, spell);
	if(!targets)
		return false;
	if(run) {
		if(blessing && !return_faith) {
			// Mass effect
			for(auto p : targets.records<item>())
				p->apply(spell);
		} else {
			// Single effect
			auto p = (item*)targets.random();
			if(p)
				p->apply(spell);
			if(blessing)
				player->add(Faith, return_faith);
		}
	}
	return true;
}

bool creature::apply(prayn pray, bool blessing, bool run) {
	switch(pray) {
	case PrayHits:
		if(hits >= hits_maximum)
			return false;
		if(run) {
			hits = hits_maximum;
			if(blessing)
				set(BlessOfHits);
		}
		break;
	case PrayMana:
		if(mana >= mana_maximum)
			return false;
		if(run) {
			mana = mana_maximum;
			if(blessing)
				set(BlessOfMana);
		}
		break;
	case PraySanity:
		if(!is(Illness) && !is(Poison))
			return false;
		if(run) {
			set(Illness, 0);
			set(Poison, 0);
			if(blessing) {
				enchant(DiseaseImmunity, 24 * Hour);
				enchant(PoisonImmunity, 24 * Hour);
			}
		}
		break;
	case PrayAbjurance:
		if(is(MageArmor))
			return false;
		if(run) {
			enchant(MageArmor, 12 * Hour);
			if(blessing)
				enchant(MageShield, 6 * Hour);
		}
		break;
	case PrayRestoration:
		if(!is(StrenghtDrained) && !is(DexterityDrained) && !is(WitsDrained))
			return false;
		if(run) {
			set(StrenghtDrained, 0);
			set(DexterityDrained, 0);
			set(WitsDrained, 0);
			if(blessing)
				set(BlessOfDraining);
		}
		break;
	case PrayDeathward:
		if(is(DeathImmunity))
			return false;
		if(run) {
			enchant(DeathImmunity, 24 * Hour);
			if(blessing)
				set(BlessOfRessurection);
		}
		break;
	case PraySecrets:
		if(!set_area_flags(feature_is_hidden_trap, true, Hidden, false, false))
			return false;
		if(run) {
			set_area_flags(feature_is_hidden_trap, true, Hidden, false, true);
			if(blessing) {
				set_area_flags(feature_is_hidden_door, true, Hidden, false, true);
				area_change(DoorHidden, Door);
			}
		}
		break;
	case PrayRage:
		if(is(BloodLust))
			return false;
		if(run) {
			enchant(BloodLust, 12 * Hour);
			if(blessing)
				create_minion(index, Ghoul);
		}
		break;
	case PrayKnowledge: return enchant_item(this, IdentifyItem, blessing, run);
	case PrayDesecrate: return enchant_item(this, UncurseItem, blessing, run);
	case PrayBlessing: return enchant_item(this, BlessItem, blessing, run, 1);
	case PrayMiracle: return enchant_item(this, CreateArtifact, blessing, run, 2);
	default: return false;
	}
	return true;
}

bool player_cando(effectn v) {
	if(!player->cando(v))
		return false;
	select_targets(targets, v);
	return targets.operator bool();
}

static void apply_effect(void* object, effectn spell) {
	auto target = get_target(spell);
	switch(target) {
	case Monster: case Spell: ((creature*)object)->apply(spell, true); break;
	case Item: ((item*)object)->apply(spell, true); break;
	case Site: ((sitei*)object)->apply(spell, true); break;
	case Tile: case Feature: area_apply(p2i(object), spell, true); break;
	default: break;
	}
}

static void apply_effect_fail(void* object, effectn spell) {
	auto target = get_target(spell);
	switch(target) {
	case Monster: case Spell: ((creature*)object)->applyfail(spell); break;
	case Item: ((item*)object)->applyfail(spell); break;
	case Site: ((sitei*)object)->applyfail(spell); break;
	case Tile: case Feature: area_apply_fail(p2i(object), spell); break;
	default: break;
	}
}

bool creature::cast(effectn spell, int mana_cost, int action_cost, bool run) {
	pushvalue<player> push(this);
	if(mana_cost > 0) {
		if(mana < mana_cost) {
			if(player->ishuman())
				act(MsgNoMana);
			return false;
		}
	}
	select_targets(targets, spell);
	if(!targets) {
		if(run) {
			if(player->ishuman())
				act(MsgNoTargets);
		}
		return false;
	}
	if(run) {
		if(!spell_data[spell].flags.is(All))
			targets.top(1);
		for(auto p : targets)
			apply_effect(p, spell);
		if(mana_cost) {
			mana -= mana_cost;
			if(is(BlessOfMana) && mana <= mana_maximum / 4) {
				remove(BlessOfMana);
				mana = mana_maximum;
				hear(DietySayIntervention);
			}
		}
		if(action_cost)
			wait(action_cost);
	}
	return true;
}

static int get_site_bonus(abilityn skill) {
	auto site = player->getsite();
	if(!site)
		return 0;
	switch(site->type) {
	case AncientLibrary:
		if(skill == Literacy)
			return 20;
		break;
	case CrackedRoom:
		if(skill == Mining)
			return 20;
		break;
	default:
		break;
	}
	return 0;
}

static void make_action(void* object, effectn spell) {
	auto target = get_target(spell);
	auto roll_success = true;
	auto target_index = (short unsigned)Blocked;
	if(target == Monster)
		target_index = ((creature*)object)->index;
	else if(target == Tile || target == Feature)
		target_index = p2i(object);
	if(target_index != Blocked)
		player->look(area_look(player->index, target_index));
	if(target == Tile || target == Feature)
		player->fixact();
	if(spell_data[spell].check) {
		auto rolled_skill = formulas[spell_data[spell].check].ability;
		auto chance_success = player->get(spell_data[spell].check);
		chance_success -= get_penalty(target, object, spell_data[spell].penalty);
		chance_success += get_site_bonus(rolled_skill);
		if(chance(chance_success))
			apply_effect(object, spell);
		else {
			apply_effect_fail(object, spell);
			auto roll_success = false;
		}
	} else
		apply_effect(object, spell);
	auto tool = spell_data[spell].tool;
	if(tool) {
		if(!is_kickable(spell) || !roll_success)
			consume_tool(tool);
	}
	if(spell_data[spell].flags.is(LongTimeAction))
		player->spend(xrand(2, 5));
	else
		player->wait();
}

static bool use_action(short unsigned index, effectn spell) {
	auto target = get_target(spell);
	if(target != Tile && target != Feature)
		return false; // Only area target is valid
	if(!player->cando(spell))
		return false;
	if(!area_apply(index, spell, false))
		return false;
	make_action(i2p(index), spell);
	return true;
}

bool use_action_by_tool(short unsigned index) {
	if(index == Blocked)
		return false;
	for(auto n = FirstAction; n <= LastAction; n = (effectn)(n + 1)) {
		if(use_action(index, n))
			return true;
	}
	return false;
}

bool ready_skills() {
	actions.clear();
	if(enemies)
		return false;
	for(auto action = FirstAction; action <= LastAction; action = (effectn)(action + 1)) {
		if(player_cando(action))
			actions.add(action);
	}
	return actions.operator bool();
}

void use_random_action() {
	if(actions)
		use_action((effectn)actions.random());
}

void use_action(effectn spell) {
	if(!player_cando(spell))
		return;
	make_action(targets.data[0], spell);
}

static bool scroll_item(effectn spell, magicn magic, bool run) {
	collectiona targets;
	select_targets(targets, spell);
	if(!targets)
		return false;
	if(run) {
		switch(magic) {
		case Artifact:
			break;
		case Blessed:
			targets.shuffle();
			targets.top(3);
			break;
		default:
			targets.shuffle();
			targets.top(1);
			break;
		}
		for(auto p : targets)
			apply_effect(p, spell);
	}
	return true;
}

bool scroll_effect(featn type, magicn magic, bool run) {
	auto index = getbsi(player);
	if(find_enchant(index, type))
		return false;
	if(run)
		add_enchant(getbsi(player), type, game.minutes + get_duration(magic));
	return true;
}

bool scroll_effect(effectn spell, magicn magic, bool run) {
	auto target = get_target(spell);
	if(magic == Cursed) {
		switch(target) {
		case Item: return scroll_item(CurseItem, magic, run);
		default: return player->cast(DarknessSpell, 0, 0, run);
		}
	} else {
		switch(spell) {
		case LightSpell:
			if(area->darkness() < 2)
				return false;
			if(run) {
				area_set(player->index, remove_darkness, get_radius(magic));
				player->enchant(LightSpell, get_duration(magic));
			}
			break;
		case DarknessSpell: // This effect like cursed scroll
			if(run)
				area_set(player->index, set_darkness, get_radius(magic));
			break;
		case MageArmor:
			if(run)
				player->enchant(MageArmor, get_duration(magic));
			break;
		default:
			switch(target) {
			case Item: return scroll_item(spell, magic, run);
			default: return player->cast(spell, 0, 0, run);
			}
			break;
		}
	}
	return false;
}