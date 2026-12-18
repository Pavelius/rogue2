#pragma once

enum itemn: unsigned char;
enum featuren: unsigned char;
enum formulan : unsigned char;
enum variantn : unsigned char;

typedef bool(*fnvisible)(const void* object);
typedef void(*fnevent)();

enum actionf : unsigned char {
	UseUntrained, NpcOnly, HumanOnly, LongTimeAction, ToolRequired
};
enum actionn : unsigned char {
	ActionStealCoins, ActionRepairWeapon, ActionCraftWeapon,
	ActionDonate, ActionGemCutting, ActionCutWoods, ActionGainHerbs,
	ActionMineCave, ActionMeldOre,
	ActionKillInnocent,
	ActionTalk, ActionQuest,
	ActionSearch, ActionLearnStatue,
	ActionTalkNpc,
};

extern const char* statue_history[100];

struct actionfc {
	unsigned data = 0;
	actionfc() = default;
	template<typename... Ts> constexpr actionfc(Ts... args) { (set(args), ...); }
	constexpr void clear() { data = 0; }
	constexpr bool is(actionf v) const { return (data & (1 << v)) != 0; }
	constexpr void set(actionf v) { data |= (1 << v); }
};
struct actioni {
	actionn		index; // Current action
	variantn	target; // Type of target. Distance to target is always 1. Always is one target.
	formulan	check; // Make roll with this formula to success.
	actionfc	flags; // Special `actionf` flags
	fnvisible	condition; // One test for player to do this action
	fnvisible	filter; // For each target (item, monster,tile) make a test.
	fnevent		success, fail; // If success or fail result.
	formulan	penalty; // Fore Monster only. Use this to substract from chance to success.
	itemn		tool; // Tool use with skill.
	const char*	name() const;
	bool allow() const;
	bool is(actionf v) const { return flags.is(v); }
	bool iskickable() const;
	void apply() const;
	void apply(void* object) const;
	bool cando() const;
};