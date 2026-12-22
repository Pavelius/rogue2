#pragma once

struct creature;
struct item;

enum effectn : unsigned char {
	// Spells
	CureLightWounds, CureSeriousWounds, CureCriticalWounds, CureDisease, CurePoison,
	MageArmor, MageShield, LightSpell, Mending, Sleep, Web,
	SummonAnimals, SummonMinions, SummonUndead,
	BlessItem, DetectMagicItem, IdentifyItem, UncurseItem, EnchantItem, CreateArtifact,
	BurningHands, FireBolt, IceSpear, MagicMissile, Entaglement, HorrorScare, TurnUndead,
	Gate, Teleport,
	// Actions
	StealCoins, OpenChestLock, RepairWeapon, CraftWeapon, Donate, Pray, GemCutting, CutWoods, GainHerbs,
	MineCave, MeldOre, KillInnocent,
	SearchRoom, LearnStatue,
	TalkQuest, TalkToNpc, TalkToPlayer,
	FirstSpell = CureLightWounds, LastSpell = Teleport,
	FirstAction = StealCoins, LastAction = TalkToPlayer,
	LastEffect = TalkToPlayer,
};
extern const char* spell_power_names[LastSpell + 1];

struct spellable {
	unsigned spells = 0;
	constexpr void add(const spellable& v) { spells |= v.spells; }
	constexpr bool is(effectn v) const { return (spells & (1 << v)) != 0; }
	constexpr void set(effectn v) { spells |= (1 << v); }
	constexpr void remove(effectn v) { spells &= ~(1 << v); }
};

int get_action_cost(effectn v);
int get_mana(effectn v);

bool spell_is_combat(unsigned char v);
bool spell_is_hostile(unsigned char v);