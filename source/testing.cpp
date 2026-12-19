#include "adat.h"
#include "area.h"
#include "creature.h"
#include "generate.h"
#include "item.h"
#include "stringbuilder.h"
#include "quest.h"

#ifdef _WIN32

extern "C" __declspec(dllimport)
void __stdcall OutputDebugStringA(const char* lpOutputString);

static void print_debug(const char* string) {
	OutputDebugStringA(string);
}

#endif

static bool test_failed = true;

// featable initialization
constexpr featable source = {StunningHit, BleedingHit, Local};
static_assert(source.is(StunningHit), "Test of `featable` failed. Not identify `StunningHit`");
static_assert(source.is(BleedingHit), "Test of `featable` failed. Not identify `BleedingHit`");
static_assert(source.is(Local), "Test of `featable` failed. Not identify `Local`");

// Adat initialization
constexpr adat<abilityn, 8> test2 = {Strenght, Dexterity, Wits};
static_assert(test2.count == 3, "Test of `adat` failed. Wrong count initialize");
static_assert(test2[0] == Strenght, "Test of `adat` failed. Wrong order of `Strenght`");
static_assert(test2[1] == Dexterity, "Test of `adat` failed. Wrong order of `Dexterity`");
static_assert(test2[2] == Wits, "Test of `adat` failed. Wrong order of `Wits`");

// Constexpr test of quest
static_assert(questfc({ExistOnlyOne, QuestKnown}).is(QuestKnown), "Test of `questfc` failed. Value not set");

const char* test_stringset();

static const char* test_items() {
	item t1(WhiteGem);
	if(t1.count != 1)
		return "Create item with count different from 1.";
	item t2(WhiteGem, 10);
	if(t2.getcount() != 10)
		return "Create item(WhiteGem, 10) with count different from 10.";
	if(t2.weight() != 50)
		return "Weight incorrect.";
	return 0;
}

static const char* test_random_items() {
	return test_random<itemn, LastItem + 1, LastRandomItem>();
}

static const char* test_random_monsters() {
	return test_random<monstern, FirstRandomMonster, LastRandomMonster>();
}

static const char* test_locale_text() {
	auto t1 = bsenum<siten>::names[WaterCistern];
	auto t2 = bsenum<siten>::names[HerdAnimals];
	return 0;
}

static void pass(const char* id, const char* (*proc)()) {
	auto result = proc();
	if(result) {
		char temp[260]; stringbuilder sb(temp);
		sb.add("Test of `%1` failed. ", id);
		print_debug(temp);
		print_debug(result);
		print_debug("\n");
		test_failed = false;
	}
}

bool pass_all_test() {
	pass("stringset", test_stringset);
	pass("item", test_items);
	pass("random_item", test_random_items);
	pass("random_monster", test_random_monsters);
	pass("area_shapes", test_shapes);
	pass("locale_text", test_locale_text);
	return test_failed;
}