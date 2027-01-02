#include "draw.h"
#include "math.h"
#include "pushvalue.h"
#include "view_list.h"

int list_hilite;

static int list_index_value;
static int* list_origin;

static void rectf_hilite() {
	pushvalue<alpha> push_alpha((list_hilite != -1 && hpressed) ? 32 : 64);
	pushvalue<fore> push_fore(colors::button);
	rectf();
}

static void rectb_focus() {
	pushvalue<fore> push_fore(colors::button);
	rectb();
}

static void correct_list(int& current, int maximum) {
	if(current >= maximum)
		current = maximum - 1;
	if(current < 0)
		current = 0;
}

void ensure_visible(int& origin, int current, int maximum, int per_page) {
	auto origin_next = origin + per_page;
	if(current >= origin && current < origin_next)
		return;
	else if(current < origin)
		origin = current;
	else
		origin = current - (per_page - 1);
	if(origin < 0)
		origin = 0;
}

static void cbsetlist() {
	cbsetint();
	*list_origin = list_index_value;
}

static bool set_value(int& origin, int& result, int value, int maximum, int per_page) {
	correct_list(value, maximum);
	if(value == result)
		return false;
	if(value >= origin && value < origin + per_page)
		execute(cbsetint, value, 0, &result);
	else if(value < origin) {
		list_index_value = value;
		list_origin = &origin;
		execute(cbsetlist, value, 0, &result);
	} else {
		list_index_value = value - per_page + 1;
		if(list_index_value < 0)
			list_index_value = 0;
		list_origin = &origin;
		execute(cbsetlist, value, 0, &result);
	}
	return true;
}

static void input_list(int& origin, int& current, int maximum, int per_page) {
	switch(hkey) {
	case KeyUp: set_value(origin, current, current - 1, maximum, per_page); break;
	case KeyDown: set_value(origin, current, current + 1, maximum, per_page); break;
	case KeyHome: set_value(origin, current, 0, maximum, per_page); break;
	case KeyEnd: set_value(origin, current, maximum - 1, maximum, per_page); break;
	case KeyPageDown:
		set_value(origin, current,
			(current == origin + (per_page - 1)) ? current + (per_page - 1) : origin + (per_page - 1),
			maximum, per_page);
		break;
	case KeyPageUp:
		set_value(origin, current,
			(current == origin) ? current - (per_page - 1) : origin,
			maximum, per_page);
		break;
	default: break;
	}
}

static void input_list_mouse(int& origin, int& current, int maximum, int per_page) {
	if(list_hilite == -1)
		return;
	switch(hkey) {
	case MouseWheelUp:
		if(origin)
			execute(cbsetint, origin - 1, 0, &origin);
		break;
	case MouseWheelDown:
		if(origin < maximum - per_page)
			execute(cbsetint, origin + 1, 0, &origin);
		break;
	default: break;
	}
}

int list_per_page(int row_height) {
	return (height + row_height - 1) / row_height;
}

void choose_list_command() {
	focus = (void*)hobject;
	if(focus)
		*((int*)focus) = hparam;
}

void paint_list(int& origin, int& current, int maximum, void* elements, unsigned element_size, int row_height, fnlistrow proc, fnevent choose) {
	if(!height || !width || !row_height)
		return;
	pushrect push;
	pushvalue<clipping> push_clip; setclipall();
	// Prepare list and input keys
	if(!choose)
		choose = choose_list_command;
	auto per_page = (height + row_height - 1) / row_height;
	check_focus(&current);
	correct_list(current, maximum);
	if(!ishilite())
		list_hilite = -1;
	else
		list_hilite = origin + (hmouse.y - caret.y) / row_height;
	input_list_mouse(origin, current, maximum, per_page);
	if(focus == &current)
		input_list(origin, current, maximum, per_page);
	// Paint rows
	height = row_height;
	for(auto i = origin; i < maximum; i++) {
		if(i > origin + per_page)
			break;
		auto pd = (unsigned char*)elements + element_size * i;
		if(i == current) {
			rectf_hilite();
			if(focus == &current)
				rectb_focus();
		}
		proc(i, pd);
		if(i == list_hilite) {
			if(hkey == MouseLeft) {
				if(hpressed)
					execute(choose, (long)i, 0, &current);
			}
		}
		caret.y += row_height;
	}
}