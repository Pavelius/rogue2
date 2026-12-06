#pragma once

typedef void(*fnevent)();

enum itemn : unsigned char;
enum monstern : unsigned char;

enum questn : unsigned char {
	SmithNeedSupply, SmithNeedWeapon, CaptainNeedKill,
	LastQuest = SmithNeedWeapon,
};
enum questfn : unsigned char {
	ExistOnlyOne,
};

struct creature;

struct questi {
	questn			type;
	monstern		owner; // Possible quest giver.
	short unsigned	counter, range; // Start counter of problem and possible counter range.
	short unsigned	reward; // This is a basic value of coins rewarded for this job.
	fnevent			success, fail; // When quest failed and when quest is success.
};
extern questi quests[LastQuest];

struct job {
	questn			type; // Type of this quest
	monstern		monster; // Some monster type linked to quest.
	itemn			item; // This item must be gained to complete quest.
	short unsigned	owner; // Character who give quest. Can't be a Local.
	short unsigned	site; // Site where quest finale is located.
	short unsigned	ally, enemy; // Possible enemy or ally character.
	short unsigned	reward; // This is value of coins rewarded for this job.
	short unsigned	counter; // Count of problem must be fixed.
	unsigned		deadline; // Almost every quest have deadline. Month, two, or maybe half year is correct. Some events set deadline shorter.
	constexpr explicit operator bool() const { return counter != 0; }
	const questi& geti() const { return quests[type]; }
	creature* getally() const;
	creature* getenemy() const;
	creature* getowner() const;
	void clear();
};
extern job* last_job;

job* find_job(short unsigned owner);

void create_job(questn type, short unsigned owner);
