#include "answers.h"
#include "collection.h"
#include "creature.h"
#include "draw.h"
#include "game.h"
#include "pushvalue.h"
#include "view_list.h"

static messagen topic_elements[] = {Abilities, Races, Skills, Spells, Monsters};
static collection content;
static const char** content_names;
static int topic_current, topic_origin;
static int content_current, content_origin;

static void add(stringbuilder& sb, const formulai& v) {
	if(v.multiplier == 1 && v.divider == 1 && !v.base)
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

static void add(stringbuilder& sb, messagen id, const char* value) {
	sb.addn("%1:", getnm(id));
	sb.adds(value);
}

static void add(stringbuilder& sb, messagen id, int value) {
	sb.addn("%1: %2i", getnm(id), value);
}

static void paint_message(int index, void* data) {
	pushrect push;
	auto v = *((messagen*)data);
	caret.x += 4; width -= 4 * 2;
	// texta(getnm(v), AlignCenter);
	text(getnm(v));
}

static void paint_content(int index, void* data) {
	pushrect push;
	auto v = *((const unsigned char*)data);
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

static void content_skills(stringbuilder& sb, abilityn page) {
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
}

static void content_spells(stringbuilder& sb, effectn page) {
	add(sb, SpellTarget, getnm(get_target(page)));
	add(sb, ManaCost, get_mana(page));
}

void content_monsters(stringbuilder& sb, monstern page);

static void content_window() {
	if(!content || content_current >= (int)content.count)
		return;
	pushrect push;
	char temp[4096]; stringbuilder sb(temp); sb.clear();
	auto topic = topic_elements[topic_current];
	auto value = content.data[content_current];
	sb.add("#%1\n", content_names[value]);
	switch(topic) {
	case Abilities: case Skills: content_skills(sb, (abilityn)value); break;
	case Monsters: content_monsters(sb, (monstern)value); break;
	case Spells: content_spells(sb, (effectn)value); break;
	default: break;
	}
	setoffset(4, 0);
	pushvalue<clipping> push_clip;
	setclipall();
	textf(temp);
}

static void select_monsters(collection& result) {
	for(auto n = FirstMonster; n <= LastMonster; n = (monstern)(n + 1)) {
		result.add(n);
		if(is_female(n, (monstern)(n+1)))
			n = (monstern)(n+1);
	}
}

static void check_topic_elements() {
	static int current = -1;
	if(current == topic_current)
		return;
	current = topic_current;
	content_origin = 0;
	content_current = 0;
	content.clear();
	auto topic = topic_elements[topic_current];
	switch(topic) {
	case Abilities: content.select(Strenght, Wits); content_names = bsenum<abilityn>::names; break;
	case Monsters: select_monsters(content); content_names = bsenum<monstern>::names; break;
	case Races: content.select(FirstRace, LastRace, 2); content_names = bsenum<monstern>::names; break;
	case Spells: content.select(FirstSpell, LastSpell); content_names = bsenum<effectn>::names; break;
	case Skills:
		content.select(FirstSkill, LastSkill);
		content.add(WeaponSkill);
		content.add(BalisticSkill);
		content_names = bsenum<abilityn>::names;
		break;
	default: content.clear(); content_names = 0; break;
	}
	content.sort(compare_content);
}

void open_manual() {
	const int window_height = 303;
	auto text_height = texth() + 2;
	while(ismodal()) {
		clear_focus_data();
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
		content_window();
		setpos(4, getheight() - text_height - metrics::padding);
		button(getnm(Cancel), KeyEscape, -1);
		fire(buttoncancel);
		input_focus();
		domodal();
	}
}