#pragma once

enum landscapen : unsigned char;
enum monstern : unsigned char;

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

enum crisisstagen : unsigned char {
    Dormant,
    Awakening,
    Expansion,
    Invasion,
    Domination,
    Defeated,
};

enum locationn : unsigned char {
    GreenAcresVillage, LightWoodVillage, DeppWoodVillage, RiverSwampVillage, RedHillsVillage,
    DwarvenKindom, OrkBloodPeaks, DarkElfAbbys, GoblinEndlessDungeon, UndeadDarkCitadel, DragonLair,
    OldTower, ActientTemple, FloodedBurrows, ForgottenMine, ForestGrove,
    BanditLair, AssassinsGuild,
    LastLocation = AssassinsGuild,
};

struct crisisi {
    locationn       owner;
    crisisstagen    stage;
    short unsigned  origin;
    short unsigned  power;
    unsigned        started;
    unsigned        refresh;
    unsigned        flags;
};
extern crisisi		crisis; // Current game major threat

struct locationi {
    locationn       location; // This marker of current location.
    monstern        dweller; // This is main dweller of area.
    short unsigned  index; // Position on world map.
    short unsigned  levels; // Count levels
    landscapen      ground, around, below; // Landscape in this place, around and below on world map.
};
extern locationi location_data[];
extern locationi* location; // Current location on world map.

locationi* find_location(short unsigned i);
locationi* find_location(short unsigned index, int range);

void politic_create();