#include "answers.h"
#include "collection.h"
#include "creature.h"
#include "draw.h"
#include "game.h"
#include "manual.h"
#include "view_list.h"

struct topici {
	topicn	parent;
	topicn	element;
};

static topici topics[] = {
	{Manual, SkillsGeneral},
	{Manual, RaceGeneral},
	{SkillsGeneral, SkillAddNew},
	{SkillsGeneral, SkillList},
};

static messagen topic_elements[] = {Abilities, Races, Skills, Spells};
static collection content;
static const char** content_names;
static int topic_current, topic_origin;
static int content_current, content_origin;

static void add_answers(unsigned char f1, unsigned char f2, const char** names) {
	for(auto i = f1; i <= f2; i++)
		an.add(i, names[i]);
}

static void add_answers(topicn parent) {
	for(auto& e : topics) {
		if(e.parent == parent)
			an.add(e.element, getnm(e.element));
	}
}

static void add_content(topicn page) {
	switch(page) {
	case SkillList:
		add_answers(WeaponSkill, BalisticSkill, bsenum<abilityn>::names);
		add_answers(FirstSkill, LastSkill, bsenum<abilityn>::names);
		an.sort();
		break;
	case RaceGeneral:
		add_answers(Human, Elf, bsenum<monstern>::names);
		break;
	default:
		add_answers(page);
		break;
	}
}

static void add(stringbuilder& sb, const formulai& v) {
	if(v.multiplier == 1 && v.divider == 1)
		return;
	sb.add("[~");
	sb.adds(getnm(v.ability));
	if(v.multiplier != 1)
		sb.add(" x %1i", v.multiplier);
	if(v.divider != 1)
		sb.add("/%1i", v.divider);
	if(v.base)
		sb.add("%+1i", v.base);
	sb.add("]");
}

void open_manual(abilityn page) {
	char temp[2048]; stringbuilder sb(temp);
	if(ability_info[page]) {
		sb.addn(ability_info[page]);
		sb.add("\n\n");
	}
	for(auto i = (formulan)0; i <= LastAbilityFormula; i = (formulan)(i + 1)) {
		auto& e = formulas[i];
		if(e.ability == page) {
			sb.addn("* \t");
			sb.add(getnm(i));
			sb.add(".");
			add(sb, e);
		}
	}
	show_message(getnm(page), 0, temp, getnm(Cancel));
}

void open_manual(topicn page) {
	while(true) {
		add_content(page);
		show_message(getnm(page), 0, topic_info[page], getnm(Cancel));
		an.clear();
		auto next = getresult();
		if(!next)
			break;
		// Open next page in stack
		switch(page) {
		case SkillList: open_manual((abilityn)next); break;
		default: open_manual((topicn)next); break;
		}
	}
}

static void paint_message(int index, void* data) {
	pushrect push;
	auto v = *((messagen*)data);
	caret.x += 4; width -= 4 * 2;
	texta(getnm(v), AlignCenter);
}

static void paint_content(int index, void* data) {
	pushrect push;
	auto v = *((abilityn*)data);
	caret.x += 4; width -= 4 * 2;
	text(content_names[v]);
}

static int compare_content(const void* v1, const void* v2) {
	auto a1 = *((unsigned char*)v1);
	auto a2 = *((unsigned char*)v2);
	return szcmp(content_names[a1], content_names[a2]);
}

static void list_background() {
	pushrect push;
	pushfore push_fore(colors::border);
	setoffset(-metrics::padding, -metrics::padding);
	rectb();
}

static void check_topic_elements() {
	static int current = -1;
	if(current == topic_current)
		return;
	current = topic_current;
	content.clear();
	auto topic = topic_elements[topic_current];
	switch(topic) {
	case Abilities: content.select(Strenght, Wits); content_names = bsenum<abilityn>::names; break;
	case Races: content.select(FirstRace, LastRace, 2); content_names = bsenum<monstern>::names; break;
	case Skills: content.select(FirstSkill, LastSkill); content_names = bsenum<abilityn>::names; break;
	// case Spells: content.select(FirstSkill, LastSkill); content_names = bsenum<abilityn>::names; break;
	default: content.clear(); content_names = 0; break;
	}
	content.sort(compare_content);
}

void open_manual() {
	const int window_height = 303;
	auto text_height = texth() + 2;
	while(ismodal()) {
		check_topic_elements();
		fillform();
		setpos(8, 8, 80, window_height);
		list_background();
		paint_list(topic_origin, topic_current, lenghtof(topic_elements), topic_elements, sizeof(topic_elements[0]),
			text_height, paint_message, 0);
		setpos(98, 8, 140, window_height);
		list_background();
		paint_list(content_origin, content_current, content.count, content.data, sizeof(content.data[0]),
			text_height, paint_content, 0);
		setpos(248, 8, 352, window_height);
		list_background();
		setpos(4, getheight() - text_height - metrics::padding);
		button(getnm(Cancel), KeyEscape, -1);
		fire(buttoncancel);
		domodal();
	}
}