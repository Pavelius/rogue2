#include "draw.h"
#include "math.h"
#include "pushvalue.h"
#include "view_list.h"

int list_hilite;

void correct_list(int& origin, int maximum, int per_page) {
	if(origin + per_page > maximum)
		origin = maximum - per_page + 1;
	if(origin < 0)
		origin = 0;
}

void correct_list_minimal(int& current, int maximum) {
	if(current >= maximum)
		current = maximum - 1;
	if(current < 0)
		current = 0;
}

void correct_list(int& origin, int& current, int maximum, int per_page) {
	correct_list_minimal(current, maximum);
	correct_list(origin, maximum, per_page);
}

static void mouse_input_list(int& origin, int maximum, int row_height) {
	if(!ishilite())
		return;
	auto per_page = (height + row_height - 1) / row_height;
	switch(hkey) {
	case MouseWheelUp: execute(cbsetint, origin - 1, 0, &origin); break;
	case MouseWheelDown: execute(cbsetint, origin + 1, 0, &origin); break;
	default: break;
	}
}

static void cbsetintev() {
	auto p = (int*)hobject;
	*p = hparam;
}

static void input_list(int& origin, int& current, int maximum, point size) {
	auto per_row = imax(1, width / size.x);
	auto per_page = ((height + size.y - 1) / size.y) * per_row;
	switch(hkey) {
	case KeyLeft: execute(cbsetintev, current - 1, (long)&origin, &current); break;
	case KeyRight: execute(cbsetintev, current + 1, (long)&origin, &current); break;
	case KeyUp: execute(cbsetintev, current - per_row, (long)&origin, &current); break;
	case KeyDown: execute(cbsetintev, current + per_row, (long)&origin, &current); break;
	default: break;
	}
}

static void mouse_input_scroll(int& origin, int maximum, int per_page, int slider_height, int bar_position, int bar_height) {
	static int bar_position_start;
	static point mouse_start;
	pushrect push;
	rect ru = {caret.x, caret.y, caret.x + width, caret.y + bar_position - 1};
	rect rb = {caret.x, caret.y + bar_position, caret.x + width, caret.y + bar_position + bar_height - 1};
	rect rd = {caret.x, caret.y + bar_position + bar_height, caret.x + width, caret.y + slider_height};
	if(hkey == MouseLeft && hmouse.in(ru)) {
		if(!hpressed)
			execute(cbsetint, origin - per_page + 1, 0, &origin);
	} else if(hkey == MouseLeft && hmouse.in(rd)) {
		if(!hpressed)
			execute(cbsetint, origin + per_page - 1, 0, &origin);
	}
}

static void rectf_hilite() {
	auto push_alpha = alpha; alpha = hpressed ? 64 : 32;
	auto push_fore = fore; fore = colors::white;
	rectf();
	fore = push_fore;
	alpha = push_alpha;
}

void paint_list(int& origin, int maximum, void* elements, size_t element_size, int row_height, fnlistrow proc, fnlistrowallow proc_allow, fnevent choose) {
	if(!height || !width || !row_height)
		return;
	pushrect push;
	pushvalue<clipping> push_clip; setclipall();
	auto per_page = (height + row_height - 1) / row_height;
	correct_list(origin, maximum, per_page);
	mouse_input_list(origin, maximum, row_height);
	if(!ishilite())
		list_hilite = -1;
	else
		list_hilite = origin + (hmouse.y - caret.y) / row_height;
	height = row_height;
	for(auto i = origin; i < maximum; i++) {
		if(i > origin + per_page)
			break;
		auto pd = (unsigned char*)elements + element_size * i;
		auto allow = proc_allow ? proc_allow(i, pd) : true;
		if(i == list_hilite) {
			if(allow)
				rectf_hilite();
		}
		proc(i, pd);
		if(allow && choose && i == list_hilite) {
			if(hkey == MouseLeft && !hpressed)
				execute(choose, (long)pd, i, 0);
		}
		caret.y += row_height;
	}
}