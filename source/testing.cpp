#include "adat.h"
#include "creature.h"
#include "item.h"

// featable initialization
constexpr featable source = {StunningHit, BleedingHit, Local};
static_assert(source.is(StunningHit), "featable not identify `StunningHit`");
static_assert(source.is(BleedingHit), "featable not identify `BleedingHit`");
static_assert(source.is(Local), "featable not identify `Local`");

// Adat initialization
constexpr adat<abilityn, 8> test2 = {Strenght, Dexterity, Wits};
static_assert(test2.count == 3, "adat wrong count initialize");
static_assert(test2[0] == Strenght, "adat wrong order of `Strenght`");
static_assert(test2[1] == Dexterity, "adat wrong order of `Dexterity`");
static_assert(test2[2] == Wits, "adat wrong order of `Wits`");