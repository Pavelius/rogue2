#pragma once

enum landscapen : unsigned char;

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

enum locationn : unsigned char {
    GreenAcresVillage, DeppWoodVillage, VileSwapVillage, BorrowHillsVillage,
    DwarvenKindom, OrkLand,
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

struct leveli {
    landscapen      type; // Type of levels. Last level if (landscapen)0.
    unsigned char   count; // Maximum levels of this type.
    unsigned char   levels; // Real count of levels is xrand(count/2, count).
};

struct locationi {
    short unsigned  index; // Position on world map.
    factionn        faction; // Faction belongs to dwelling.
    landscapen      type; // Around landscape.
    leveli*         levels; // Area descriptors.
};
extern locationi location_data[];
extern locationi* location; // Current location on world map.

void politic_create();