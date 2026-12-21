#include "area.h"
#include "collectiona.h"
#include "creature.h"
#include "creaturea.h"
#include "draw_effect.h"
#include "game.h"
#include "pushvalue.h"
#include "rand.h"
#include "slice.h"
#include "spell.h"
#include "stringbuilder.h"
#include "variant.h"

static short unsigned start_index;

struct spelli {
	spelln		id;
	variantn	target;
	int			mana;
	featable	flags;
	formulan	skill, penalty;
};
static spelli spell_data[] = {
	{CureLightWounds, Monster, 5, {Local}},
	{CureSeriousWounds, Monster, 8, {Local}},
	{CureCriticalWounds, Monster, 11, {Local}},
	{CureDisease, Monster, 20, {Local}},
	{CurePoison, Monster, 20, {Local}},
	{MageArmor, Spell, 10},
	{MageShield, Monster, 5},
	{LightSpell, Spell, 5},
	{Mending, Item, 10},
	{Sleep, Monster, 7, {All, Enemy}},
	{Web, Tile, 7},
	{SummonAnimals, Spell, 20},
	{SummonMinions, Spell, 8},
	{SummonUndead, Spell, 15},
	{BlessItem, Item, 100},
	{DetectMagicItem, Item, 10},
	{IdentifyItem, Item, 10},
	{UncurseItem, Item, 20},
	{EnchantItem, Item, 300},
	{CreateArtifact, Item, 1000},
	{BurningHands, Monster, 5, {All, Enemy, Local}},
	{FireBolt, Monster, 8, {Enemy}},
	{IceSpear, Monster, 8, {Enemy}},
	{MagicMissile, Monster, 4, {Enemy}},
	{Entaglement, Tile, 5, {Enemy}},
	{HorrorScare, Monster, 6, {All, Enemy, Local}},
	{TurnUndead, Monster, 7, {All, Enemy}},
	{Gate, Tile, 50},
	{Teleport, Tile, 40},
	// Actions
	{StealCoins, Monster, 0, {Local}, ChanceStealMoney},
	{RepairWeapon, Item, 0, {}, ChanceRepairWeapon},
	{CraftWeapon, Spell, 0, {}, ChanceRepairWeapon},
	{Donate, Feature, 0, {Local}},
	{GemCutting, Item, 0, {}},
	{CutWoods, Feature, 0, {Local}, ChanceCutTree},
	{GainHerbs, Feature, 0, {}, ChanceGainHerb},
	{MineCave, Tile, 0, {Local}},
	{MeldOre, Item, 0, {}},
	{KillInnocent, Monster, 0, {Local}},
	{SearchRoom, Site, 0, {}},
	{LearnStatue, Feature, 0, {Local}},
	{TalkQuest, Monster, 0, {Local}},
	{TalkToNpc, Monster, 0, {Local}, ChanceGatherInformation},
	{TalkToPlayer, Monster, 0, {Local}},
}; static_assert(sizeof(spell_data) / sizeof(spell_data[0]) == LastEffect + 1);

int get_mana(spelln v) {
	return spell_data[v].mana;
}

int get_action_cost(spelln v) {
	return 150;
}

static variantn get_target(spelln v) {
	return spell_data[v].target;
}

bool spell_is_hostile(unsigned char v) {
	return spell_data[v].flags.is(Enemy);
}

bool spell_is_combat(unsigned char v) {
	switch(v) {
	case SummonAnimals: case SummonMinions: case SummonUndead:
		return true;
	default:
		return spell_is_hostile(v);
	}
}

static bool is_close(unsigned char v) {
	return spell_data[v].flags.is(Local);
}

static void area_set_near(short unsigned i, areafn v, int maximum) {
	directionn source[] = {North, South, East, West, NorthEast, SouthEast, NorthWest, SouthWest};
	zshuffle(source, lenghtof(source));
	if(maximum > lenghtof(source))
		maximum = lenghtof(source);
	for(auto i = 0; i < maximum; i++)
		area_set(to(i, source[i], i), v);
}

bool area_apply(short unsigned index, spelln spell, bool run) {
	return false;
}

static bool summon_monsters(monstern monster, short unsigned index, bool check_presence, bool is_hostile, bool run) {
	if(!monster)
		return false; // You don't have any minions
	if(check_presence) {
		if(is_present(index, 3, monster))
			return false; // Your minions already present in the sight.
	}
	if(run) {
		for(auto i = xrand(1, 3); i > 0; i--)
			create_monster(index, monster, is_hostile);
	}
	return true;
}

bool creature::apply(spelln v, bool run) {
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
	case CurePoison:
		if(!abilities[Poison])
			return false;
		if(run) {
			auto v = xrand(2, 12);
			fixmsg(getnm(MsgCurePoison), v, GlowGreen);
		}
		break;
	case MageArmor:
		if(run)
			enchant(MageArmor, (xrand(3, 5) + player->get(Level) / 3) * Hour);
		break;
	case Web:
		if(area_is(index, Webbed))
			return false;
		if(run) {
			area_set(index, Webbed);
			area_set_near(index, Webbed, 1 + player->get(Level) / 4);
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
		break;
	case SummonMinions:
		return summon_monsters(get_minions(player->type), player->index, true, player->is(Enemy), run);
	case SummonUndead:
		return summon_monsters(RandomUndeadLow, player->index, false, player->is(Enemy), run);
	case SummonAnimals:
		break;
	case StealCoins:
		if(money <= 0)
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
	default:
		return false;
	}
	return true;
}

void creature::applyfail(spelln v) {
	switch(v) {
	case StealCoins:
		player->say(SayPickPockets);
		if(chance(25)) {
			say(SayCatchTheives);
			set(Enemy);
		} else
			say(SayThisIsStupid);
		break;
	default:
		break;
	}
}

bool item::apply(spelln v, bool run) {
	switch(v) {
	case BlessItem:
		if(!identified || magic != Mundane)
			return false;
		if(run) {
			act(ItemGrowColor, GlowGreen);
			magic = Blessed;
		}
		break;
	case CreateArtifact:
		if(!identified || !getpower() || magic != Blessed)
			return false;
		if(run) {
			act(ItemGrowColor, GlowYellow);
			magic = Artifact;
		}
		break;
	case DetectMagicItem:
		if(identified || magic != Blessed)
			return false;
		if(run)
			identified = 1;
		break;
	case EnchantItem:
		if(power || !identified)
			return false;
		if(run) {
		}
		break;
	case IdentifyItem:
		if(identified)
			return false;
		if(run)
			identified = 1;
		break;
	case UncurseItem:
		if(!identified || magic != Cursed)
			return false;
		if(run) {
			act(ItemGrowColor, GlowBlue);
			magic = Mundane;
		}
		break;
	default:
		return false;
	}
	return true;
}

static bool match_close(const void* object) {
	auto p = (creature*)object;
	return area_range(start_index, p->index) <= 1;
}

void choose_spell_targets(spelln spell) {
	pushvalue<start_index> push_start(player->index);
	auto close_range = is_close(spell);
	auto target = get_target(spell);
	targets.clear();
	switch(target) {
	case Tile:
		break;
	case Item:
		for(auto& e : player->wears) {
			if(!e)
				continue;
			if(e.apply(spell, false))
				targets.add(&e);
		}
		break;
	case Monster:
		if(spell_is_hostile(spell)) {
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
			targets.match(match_close, true);
		break;
	case Spell:
		if(player->apply(spell, false))
			targets.add(player);
		break;
	}
}

bool creature::cast(spelln spell, int mana_cost, int action_cost, bool run) {
	pushvalue<player> push(this);
	if(mana_cost > 0) {
		if(mana < mana_cost) {
			if(player->ishuman())
				act(MsgNoMana);
			return false;
		}
	}
	choose_spell_targets(spell);
	if(!targets) {
		if(run) {
			if(player->ishuman())
				act(MsgNoTargets);
		}
		return false;
	}
	auto target = get_target(spell);
	if(!spell_data[spell].flags.is(All))
		targets.top(1);
	if(run) {
		switch(target) {
		case Monster: case Spell:
			for(auto p : targets.records<creature>())
				p->apply(spell, true);
			break;
		case Item:
			for(auto p : targets.records<item>())
				p->apply(spell, true);
			break;
		case Feature:
			for(auto p : targets.records<unsigned char>()) {
				auto index = p2i(p);
				area_apply(index, spell, true);
			}
			break;
		default:
			break;
		}
		if(mana_cost)
			mana -= mana_cost;
		if(action_cost)
			wait(action_cost);
	}
	return true;
}