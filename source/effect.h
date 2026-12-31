#pragma once

struct creature;
struct item;

enum featn : unsigned char;
enum magicn : unsigned char;
enum variantn : unsigned char;

enum effectn : unsigned char {
	// Spells
	CureLightWounds, CureSeriousWounds, CureCriticalWounds, CureAll,
	CureDisease, CurePoison, CureDraining, RestoreMana,
	MageArmor, MageShield, BloodLust, LightSpell, Mending, Sleep, Web,
	SummonAnimals, SummonMinions, SummonUndead,
	DarknessSpell,
	BlessItem, CurseItem, DetectEvilItem, DetectMagicItem, IdentifyItem, UncurseItem, EnchantItem, CreateArtifact,
	BurningHands, FireBolt, IceSpear, MagicMissile, Entaglement, HorrorScare, TurnUndead, MindBurn,
	CharmPerson,
	Gate, Teleport,
	// Actions
	StealCoins, OpenChestLock, CreatePotion, RepairWeapon, CraftWeapon,
	Donate, Pray, GemCutting, CutWoods, GainHerbs,
	MineCave, MeldOre, KillInnocent,
	SearchRoom, LearnStatue,
	TalkQuest, TalkToNpc, TalkToPlayer,
	FirstSpell = CureLightWounds, LastSpell = Teleport,
	FirstAction = StealCoins, LastAction = TalkToPlayer,
	LastEffect = TalkToPlayer,
};
extern const char* spell_power_names[];

struct spellable {
	unsigned spells[2] = {};
	constexpr void add(const spellable& v) { for(unsigned i = 0; i < sizeof(spells) / sizeof(spells[0]); i++) spells[i] |= v.spells[i]; }
	constexpr bool is(effectn v) const { return (spells[v / 32] & (1 << (v % 32))) != 0; }
	constexpr void set(effectn v) { spells[v / 32] |= (1 << (v % 32)); }
	constexpr void remove(effectn v) { spells[v / 32] &= ~(1 << (v % 32)); }
};

int get_action_cost(effectn v);
int get_mana(effectn v);

variantn get_target(effectn v);

bool player_cando(effectn v);
bool scroll_effect(effectn type, magicn magic, bool run);
bool scroll_effect(featn type, magicn magic, bool run);
bool is_spell_combat(unsigned char v);
bool is_spell_hostile(unsigned char v);