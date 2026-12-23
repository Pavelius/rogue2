#pragma once

enum crisisn : unsigned char {
    UndeadInvasion,
    GreatHorde,
    EternalNight,
    DragonAwakening,
    GreenTide,
    StonePlague,
    CivilWar,
    LastCrisis = CivilWar,
};

enum armyordern : unsigned char {
    ArmyPatrol,
    ArmyRaid,
    ArmyAttack,
    ArmyDefend,
    ArmyRetreat,
    ArmyReinforce,
    ArmyExplore,
};

enum crisisstagen : unsigned char {
    Dormant,
    Awakening,
    Expansion,
    Invasion,
    Domination,
    Defeated,
};

enum factionn : unsigned char {
    NeutralFaction,
    KingdomFaction,
    DwarfFaction,
    DarkElfFaction,
    OrkFaction,
    GoblinFaction,
    UndeadFaction,
    DragonFaction,
    BanditFaction,
    LastFaction = BanditFaction,
};

struct army {
    factionn        owner;
    armyordern      order;
    short unsigned  index;
    short unsigned  target;
    short unsigned  soldiers;
    short unsigned  power;
    short unsigned  supplies;
    unsigned char   morale;
    unsigned        refresh;
};

struct crisisi {
    factionn        owner;
    crisisstagen    stage;
    short unsigned  origin;
    short unsigned  power;
    unsigned        started;
    unsigned        refresh;
    unsigned        flags;
};
extern crisisi		crisis; // Current game major threat

struct dungeoni {
    factionn        faction; // Faction belongs to dwelling
    unsigned char   minimum, maximum; // Minimum and maximum level count
    unsigned short  start, count; // First level and count
};

void politic_create();