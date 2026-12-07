#pragma once

typedef void(*fnevent)();

enum itemn : unsigned char;
enum monstern : unsigned char;

enum questn : unsigned char {
	SmithNeedSupply, SmithNeedWeapon, JewellerNeedStones, ShopKeeperNeedMeet,
	CaptainNeedKill,
	LastQuest = ShopKeeperNeedMeet,
};
enum questfn : unsigned char {
	QuestKnown, ExistOnlyOne,
};

struct creature;

struct questfc {
	unsigned char data = 0;
	questfc() = default;
	template<typename... Ts> constexpr questfc(Ts... args) { (set(args), ...); }
	constexpr void clear() { data = 0; }
	constexpr bool is(questfn v) const { return (data & (1 << v)) != 0; }
	constexpr void set(questfn v) { data |= (1 << v); }
};

struct questi {
	questn			type;
	monstern		owner; // Possible quest giver.
	short unsigned	counter, range; // Start counter of problem and possible counter range.
	short unsigned	reward; // This is a basic value of coins rewarded for this job.
	fnevent			success, fail; // When quest failed and when quest is success.
	itemn			item;
	questfc			flags;
};
extern questi quests[LastQuest + 1];
extern const char* quest_intro[];
extern const char* quest_finish[];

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
	const questi& geti() const { return quests[type]; }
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
	unsigned short	owner;
	unsigned short	character; // 0xFFFF quest was failed
	unsigned char	owner_name;
	unsigned char	character_name;
};

job* find_job(short unsigned owner);
job* find_create_job(short unsigned owner);

void mark_history(questn type, unsigned short owner, unsigned short character);
