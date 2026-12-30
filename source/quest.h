#pragma once

enum itemn : unsigned char;
enum monstern : unsigned char;

struct creature;

enum questn : unsigned char {
	SmithNeedSupply, SmithNeedWeapon, JewellerNeedStones, ShopKeeperNeedMeet,
	CaptainNeedKill,
	CharacterKilled,
	LastQuest = CaptainNeedKill,
};
enum questfn : unsigned char {
	QuestKnown, ExistOnlyOne,
};
enum historyn : unsigned char {
	FailedQuest, PassedQuest, RandomEvent,
};

extern const char* quest_intro[];
extern const char* quest_finish[];

struct questfc {
	unsigned char data = 0;
	questfc() = default;
	template<typename... Ts> constexpr questfc(Ts... args) { (set(args), ...); }
	constexpr void clear() { data = 0; }
	constexpr bool is(questfn v) const { return (data & (1 << v)) != 0; }
	constexpr void set(questfn v) { data |= (1 << v); }
};

struct job {
	questn			type; // Type of this quest
	monstern		monster; // Some monster type linked to quest.
	itemn			item; // This item must be gained to complete quest.
	short unsigned	owner; // Character who give quest. Can't be a Local.
	short unsigned	site; // Site where quest finale is located.
	short unsigned	ally, enemy; // Possible enemy or ally character.
	short unsigned	reward; // This is value of coins rewarded for this job.
	short unsigned	counter, passed; // Count of problem must be fixed.
	unsigned		deadline; // Almost every quest have deadline. Month, two, or maybe half year is correct. Some events set deadline shorter.
	questfc			flags;
	constexpr explicit operator bool() const { return counter != 0; }
	creature* getally() const;
	creature* getenemy() const;
	creature* getowner() const;
	void clear();
	bool is(questfn v) const { return flags.is(v); }
	bool pass(short unsigned pretender, bool run);
};

struct historyi {
	unsigned		date;
	questn			type;
	historyn		state;
	unsigned char	owner_name;
	unsigned char	character_name;
	unsigned short	owner;
	unsigned short	character;
	constexpr explicit operator bool() const { return date != 0; }
	bool failed() const { return state == FailedQuest; }
};

job* find_job(short unsigned owner);
job* find_create_job(short unsigned owner);

void add_history(questn type, historyn state, unsigned short owner, unsigned short character);
