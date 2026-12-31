/*
	Copyright 2026 by Pavel Chistyakov

	Licensed under the Apache License, Version 2.0 (the "License");
	you may not use this file except in compliance with the License.
	You may obtain a copy of the License at

	http://www.apache.org/licenses/LICENSE-2.0

	Unless required by applicable law or agreed to in writing, software
	distributed under the License is distributed on an "AS IS" BASIS,
	WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
	See the License for the specific language governing permissions and
	limitations under the License.
*/

#pragma once

typedef void(*fnevent)(); // Callback function of any command executing
typedef bool(*fnvisible)(const void* object);

enum directionn : unsigned char;
enum speechn : unsigned char;
enum effectn : unsigned char;

enum resid : unsigned char {
	FontT, Font1, Font2, Font3,
	ResPCBody, ResPCArms, ResPCAccessories,
	ResFow, ResLos, ResCursors,
	ResFloor, ResBorders, ResDecals, ResFeatures, ResItems, ResMonsters,
	ResStatus, ResConditions, ResSplash, ResMissile,
	ResWmpPlains, ResWmpPeaks, ResWmpRiver,
	ResWalls, ResShadows,
};

enum durationn : unsigned {
	Minute = 1, Hour = 60 * Minute, Day = 24 * Hour,
};

enum glown : unsigned char {
	GlowGray, GlowBlack, GlowWhite,
	GlowRed, GlowGreen, GlowBlue,
	GlowBrown, GlowYellow,
	LastGlow = GlowYellow,
};

enum messagen : unsigned char {
	ApplicationTitle, Cancel, Apply, Yes, No, And, PickUp, DropDown, Inventory,
	Abilities, Monsters, Skills, Feats, Races, Spells,
	ResistTo, ImmunityTo,
	StartNewGame, ContinueExistingGame, OpenManual, QuitGame,
	Coins, Rounds, Time, Days, Hours, Minutes,
	ManaCost, SpellTarget,
	LevelUp, MsgMultiplyChoose, ChooseFavorSpell,
	MsgHeal, MsgCurePoison, MsgUndrain, MsgTwoHands, MsgLocked,
	TomeLearnNothing, TomeLearnSkill, TomeLearnSpell, TomeReaded,
	WhatPray, DietyNotAnswer, SundellyStatueMakeAlive,
	MsgNoMana, MsgNoTargets, MsgNoRangedWeapon, MsgNoAmmo,
	TasteBad, TasteNormal, TasteGood,
	PlayerEat, PlayerDrink, PlayerReadTome, PlayerReadScroll, PlayerKilled, PlayerHearVoice,
	PlayerFoundNothing, PlayerFoundItem, PlayerFoundSecretDoor, PlayerFoundTrap,
	PlayerOpenLockByKey, PlayerOpenChest, PlayerFailOpenLock, PlayerDropInPit, PlayerStickInPit,
	PlayerCutGems, PlayerLearnStatue, PlayerLearnForgottenKnowledge, PlayerCraftPotion,
	PlayerBlock, PlayerDodge,
	PlayerPickUpItem, PlayerDropItem,
	PlayerFindSomeGame, PlayerFindHerb,
	ItemUseLastCharge, ItemLastAmmo,
	PlayerFeelNothingSpecial,
	MsgSkillFooter, PassedTravelTime,
	ConfirmLeaveArea, ConfirmBuy, ConfirmSell, ConfirmGoingDown, ConfirmGoingUp,
	ItemLayHere,
	ItemGrowColor, ItemWearTotal, ItemDecoy,
	ItemDamaged, ItemBurnAway, ItemMeldDown, ItemBreakOut, ItemCrumbleToDust, ItemCrushingOut,
	// Win or Lose messages
	LoseKilled, LoseKilledText,
	WinStatuesHistory, WinStatuesHistoryText,
	LastMessage = WinStatuesHistoryText,
};

struct sprite;

struct currenti {
	effectn			spell;
};

struct gamei {
	unsigned		restore_half_turn, restore_turn, restore_half_hour, restore_hour, restore_day_part, restore_day, restore_several_days;
	unsigned		minutes; // Current turn counter
	short unsigned	start_area; // Human start area
	short unsigned	world_index; // Human position on world map
	unsigned char	statues; // Find messages on statue
	messagen		end; // End game message. If filled - this is finale.
	currenti		last; // Curently selected values
};
extern gamei game;

extern sprite* resid_data[];
extern bool interactive;

int get_hour();
int get_minute();

unsigned char get_night_filter();

short unsigned choose_indecies(const char* header, bool can_cancel = true);

inline sprite* gres(resid id) { return resid_data[id]; }

void answer(long param, speechn v, ...);
void add_answer_items(short unsigned area_index, short unsigned index, fnvisible filter);
void button(const char* title, unsigned key, int format_width);
void cast_spell();
void cast_last_spell();
void choose_player_move();
void choose_player_world_move();
long choose_main_menu();
void choose_next_scene();
long choose_menu(const char* cancel, const char* footer = 0, int menu_width = 420, int menu_height = 280, bool auto_choose = true, long cance_value = 0);
bool confirm(const char* format);
void console_clear();
void debug_keys();
void end_game(messagen id);
void game_autoload();
void game_autosave();
void game_continue();
void initialize_gui();
bool is_darktime();
bool is_night();
void main_util();
void open_backpack();
void open_drop_item();
void open_inventory();
void open_manual();
void open_ground();
void paint_item_description(int index, long value, const char* format);
bool pass_all_test();
void player_move_world(directionn d);
bool running_scene();
void set_disabled_fore();
void show_area_map();
void show_message(const char* header, const char* subheader, const char* message, const char* cancel);
void show_scene(fnevent proc, const char* header, const char* cancel);
void update_every_serveral_days();
void update_favor();
void wait_all();