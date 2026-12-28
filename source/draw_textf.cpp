///////////////////////////////////////////////////////////////////////////
// 
//  Copyright 2026 by Pavel Chistyakov
//
//  Licensed under the Apache License, Version 2.0 (the "License");
//  you may not use this file except in compliance with the License.
//  You may obtain a copy of the License at
//
//  http ://www.apache.org/licenses/LICENSE-2.0
//
//  Unless required by applicable law or agreed to in writing, software
//  distributed under the License is distributed on an "AS IS" BASIS,
//  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//  See the License for the specific language governing permissions and
//  limitations under the License.
//
//-------------------------------------------------------------------------
//
//  RICH COMMAND FORMAT EXAMPLE:
//
//  /x 64 image Bitmap 0 'art/images'
//  /lf w 200 h 64
//  /x 10 w 64 h 64 center text Some text centered in rectangle.


#include "draw.h"
#include "slice.h"
#include "stringbuilder.h"

int tab_pixels = 0;
static const char* text_start_string;
static int text_start_horiz;
static point maxcaret;
unsigned text_flags;

static void apply_line_feed(int x1, int dy) {
	if(maxcaret.x < caret.x)
		maxcaret.x = caret.x;
	caret.x = x1;
	caret.y += dy;
	if(maxcaret.y < caret.y)
		maxcaret.y = caret.y;
}

static bool equaln(const char*& p, const char* name) {
	int n = zlen(name);
	if(memcmp(p, name, n) != 0)
		return false;
	switch(p[n]) {
	case '\n': case ' ': case '\t':
		p = skipsp(p + n);
		return true;
	default:
		return false;
	}
}

static const char* read_special_string(const char* p, stringbuilder& sb) {
	while(*p) {
		if(p[0] == '-' && p[1] == '!' && p[2] == '\'')
			p = read_special_string(p + 3, sb);
		else if(p[0] == '\'' && p[1] == '!' && p[2] == '-') {
			p = skipsp(p + 3);
			break;
		}
	}
	return p;
}

static const char* getparam(const char*& p, stringbuilder& sb) {
	auto pb = sb.get();
	if(p[0] == '-' && p[1] == '!' && p[2] == '\'')
		p = read_special_string(p + 3, sb);
	else if(p[0] == '\'')
		p = sb.psstr(p + 1, '\'');
	else if(p[0] == '\"')
		p = sb.psstr(p + 1, '\"');
	else if(ischa(*p))
		p = sb.psidf(p);
	sb.addsz();
	p = skipsp(p);
	return pb;
}

static const char* read_lf(const char* p, stringbuilder& sb) {
	while(*p && !(*p == 10 || *p == 13))
		sb.addch(*p++);
	sb.addsz();
	return skipsp(p);
}

static int getparam(const char*& p) {
	if(isnum(p[0]) || (p[0] == '-' && isnum(p[1]))) {
		int result = 0;
		p = psnum(p, result);
		p = skipsp(p);
		return result;
	}
	return 0;
}

static const char* skip_line(const char* p) {
	for(; *p && p[0] != 10 && p[0] != 13; p++);
	return skipcr(p);
}

extern sprite* resid_data[];

static void paint_image(int ri, int id) {
	auto ps = resid_data[ri];
	if(!ps)
		return;
	width = ps->get(id).sx;
	height = ps->get(id).sy;
	if(!clipping) // Perfomance optimiation
		return;
	image(ps, id, ImageNoOffset);
}

static bool match(const char** string, const char* name) {
	int n = zlen(name);
	if(memcmp(*string, name, n) != 0)
		return false;
	(*string) += n;
	return true;
}

static const char* glink(const char* p, char* result, unsigned result_maximum) {
	result[0] = 0;
	if(p[0] == '(' && p[1] == '{') {
		p = skipspcr(p + 2);
		auto ps = result;
		auto pe = ps + result_maximum;
		while(p[0]) {
			if(p[0] == '}' && p[1] == ')') {
				p = skipspcr(p + 2);
				break;
			}
			if(ps < pe)
				*ps++ = *p;
			p++;
		}
		*ps++ = 0;
	} else if(*p == '\"') {
		auto sym = *p++;
		stringbuilder sb(result, result + result_maximum);
		p = sb.psstr(p, sym);
	} else if(*p == '(') {
		p = skipspcr(p + 1);
		auto ps = result;
		auto pe = ps + result_maximum;
		while(*p && *p != ')') {
			if(ps < pe)
				*ps++ = *p;
			p++;
		}
		*ps++ = 0;
		if(*p == ')')
			p++;
	}
	return p;
}

static int gettabwidth() {
	return tab_pixels ? tab_pixels : textw(' ') * 4;
}

static const char* textspc(const char* p, int x1) {
	int tb;
	while(true) {
		switch(p[0]) {
		case ' ':
			p++;
			caret.x += textw(' ');
			continue;
		case '\t':
			p++;
			tb = gettabwidth();
			caret.x = x1 + ((caret.x - x1 + tb) / tb) * tb;
			continue;
		}
		break;
	}
	return p;
}

static const char* wholeline(const char* p) {
	while(*p && *p != 10 && *p != 13)
		p++;
	return p;
}

static const char* word(const char* text) {
	if(text[0] == ':')
		return text + 1;
	while(((unsigned char)*text) > 0x20 && *text != '*' && *text != '[' && *text != ']' && *text != ':')
		text++;
	return text;
}

static const char* citate(const char* p, int x1, int x2, color new_fore, const sprite* new_font) {
	pushfore push_fore(new_fore);
	pushfont push_font(new_font);
	caret.x = x1;
	while(p[0]) {
		if(p[0] == '-' && p[1] == '#' && p[2] == '-' && (p[3] == 13 || p[3] == 10 || p[3] == 0)) {
			p = skipspcr(p + 3);
			break;
		}
		auto p2 = skipspcr(wholeline(p));
		text(p, p2 - p);
		p = p2;
		apply_line_feed(x1, texth());
	}
	apply_line_feed(caret.x, 0);
	return p;
}

static const char* textfln(const char* p, int x1, int x2, color new_fore, const sprite* new_font) {
	pushfore push_fore(new_fore);
	pushfont push_font(new_font);
	char temp[4096]; temp[0] = 0;
	unsigned flags = text_flags;
	while(true) {
		if(p[0] == '*' && p[1] == '*') {
			p += 2;
			if(flags & TextBold)
				flags &= ~TextBold;
			else
				flags |= TextBold;
			continue;
		} else if(p[0] == '*') {
			p++;
			if(flags & TextItalic)
				flags &= ~TextItalic;
			else {
				if((flags & TextItalic) == 0)
					caret.x += texth() / 3;
				flags |= TextItalic;
			}
			continue;
		} else if(p[0] == '[' && p[1] == '[')
			p++;
		else if(p[0] == ']' && p[1] == ']')
			p++;
		else if(p[0] == '[') {
			p++;
			switch(*p) {
			case '~':
				p++;
				fore = colors::text.mix(colors::window, 64);
				break;
			case '+':
				p++;
				fore = colors::green;
				break;
			case '-':
				p++;
				fore = colors::red;
				break;
			case '!':
				p++;
				fore = colors::header;
				break;
			case '#':
				p++;
				flags |= TextUscope;
				fore = colors::special;
				break;
			case ' ':
				p++;
				fore = colors::special;
				break;
			default:
				fore = colors::special;
				break;
			}
			p = glink(p, temp, sizeof(temp) / sizeof(temp[0]) - 1);
		} else if(p[0] == ']') {
			p++; temp[0] = 0;
			flags &= ~TextUscope;
			fore = new_fore;
		}
		// ќбработаем пробелы и табул€цию
		p = textspc(p, x1);
		auto w = 0;
		if(p[0] == ':' && p[1] >= '0' && p[1] <= '9') {
			auto index = 0;
			p = psnum(p + 1, index);
			if(*p == ':')
				p++;
			if(metrics::icons) {
				w = metrics::icons->get(index).sx;
				image(caret.x, caret.y + (font->height + 1) / 2, metrics::icons, index, 0);
			}
		} else {
			const char* p2 = word(p);
			w = textw(p, p2 - p);
			if(caret.x + w > x2)
				apply_line_feed(x1, texth());
			text(p, p2 - p, flags);
			p = p2;
		}
		if(temp[0] && ishilite({caret.x, caret.y, caret.x + w, caret.y + texth()})) {
			if(!tips_text[0]) {
				stringbuilder sb(tips_text);
				sb.addv(temp, 0);
			}
		}
		caret.x += w;
		p = textspc(p, x1);
		if(p[0] == 0 || p[0] == 10 || p[0] == 13) {
			p = skipcr(p);
			apply_line_feed(x1, texth());
			break;
		}
	}
	apply_line_feed(caret.x, 0);
	return p;
}

static const char* parse_widget_command(const char* p) {
	auto next_line = false;
	auto push_caret = caret;
	auto push_width = width;
	auto push_height = height; height = texth();
	auto push_alpha = alpha;
	auto flags = 0;
	char temp[4096]; stringbuilder sb(temp);
	while(*p) {
		if(equaln(p, "ch")) {
			fore = colors::header;
			continue;
		} else if(equaln(p, "cb")) {
			fore = colors::button;
			continue;
		} else if(equaln(p, "ca")) {
			fore = colors::active;
			continue;
		} else if(equaln(p, "ct")) {
			fore = colors::text;
			continue;
		} else if(equaln(p, "red")) {
			fore = colors::red;
			continue;
		} else if(equaln(p, "green")) {
			fore = colors::green;
			continue;
		} else if(equaln(p, "blue")) {
			fore = colors::blue;
			continue;
		} else if(equaln(p, "disabled")) {
			fore = fore.mix(colors::form);
			continue;
		} else if(equaln(p, "h1")) {
			font = metrics::h1;
			continue;
		} else if(equaln(p, "h2")) {
			font = metrics::h2;
			continue;
		} else if(equaln(p, "h3")) {
			font = metrics::h3;
			continue;
		} else if(equaln(p, "hf")) {
			font = metrics::font;
			continue;
		} else if(equaln(p, "lf")) {
			next_line = true;
			continue;
		} else if(equaln(p, "h")) {
			height = getparam(p);
			continue;
		} else if(equaln(p, "w")) {
			width = getparam(p);
			continue;
		} else if(equaln(p, "x")) {
			auto v = getparam(p);
			if(v > 0)
				caret.x = push_caret.x + v;
			else
				caret.x = push_caret.x + width + v;
			continue;
		} else if(equaln(p, "y")) {
			auto v = getparam(p);
			if(v > 0)
				caret.y = push_caret.y + v;
			else
				caret.y = push_caret.y + height + v;
			continue;
		} else if(equaln(p, "a")) {
			alpha = getparam(p);
			continue;
		} else if(equaln(p, "right")) {
			flags = AlignRightCenter;
			continue;
		} else if(equaln(p, "center")) {
			flags = AlignCenterCenter;
			continue;
		} else if(equaln(p, "border")) {
			paint_border_color(rectb);
			continue;
		} else if(equaln(p, "fill")) {
			rectf();
			continue;
		} else if(equaln(p, "fore")) {
			fore.r = (unsigned char)getparam(p);
			fore.g = (unsigned char)getparam(p);
			fore.b = (unsigned char)getparam(p);
			continue;
		} else if(equaln(p, "back")) {
			fore_stroke.r = (unsigned char)getparam(p);
			fore_stroke.g = (unsigned char)getparam(p);
			fore_stroke.b = (unsigned char)getparam(p);
			continue;
		} else if(equaln(p, "bold")) {
			flags |= TextBold | TextItalic;
			continue;
		} else if(equaln(p, "image")) {
			sb.clear();
			auto ri = getparam(p);
			auto id = getparam(p);
			paint_image(ri, id);
		} else if(equaln(p, "text")) {
			sb.clear();
			p = read_lf(p, sb);
			texta(temp, flags);
		} else if(equaln(p, "tab"))
			tab_pixels = getparam(p);
		p = skip_line(p);
		break;
	}
	if(caret.x + width > maxcaret.x)
		maxcaret.x = caret.x + width;
	if(caret.y + height > maxcaret.y)
		maxcaret.y = caret.y + height;
	caret = push_caret;
	width = push_width;
	text_flags = flags;
	alpha = push_alpha;
	if(next_line) {
		caret.y += height;
		if(caret.y > maxcaret.y)
			maxcaret.y = caret.y;
	}
	height = push_height;
	return p;
}

static void separator(int x2) {
	auto push_x = caret.x;
	caret.y += 2;
	caret.x -= metrics::border;
	auto push_fore = fore;
	fore = colors::border;
	line(x2 + metrics::border - 1, caret.y);
	fore = push_fore;
	caret.x = push_x;
	caret.y += 2;
}

static const char* bullet_list(const char* p, int x2) {
	auto dx = texth() / 2;
	auto rd = texth() / 6;
	auto push_caret = caret;
	caret.x += dx + 2;
	caret.y += dx;
	circlef(rd);
	circle(rd);
	caret = push_caret;
	caret.x += texth();
	p = textfln(p, caret.x, x2, fore, font);
	caret.x = push_caret.x;
	return p;
}

void textf(const char* p) {
	pushstroke push_stroke;
	pushfore push_fore;
	pushfont push_font;
	auto push_width = width;
	auto push_height = height;
	auto push_tab = tab_pixels;
	maxcaret.clear();
	text_start_string = 0;
	text_start_horiz = 0;
	int x1 = caret.x, y1 = caret.y, x2 = caret.x + width;
	while(p[0]) {
		if(caret.y < clipping.y1) {
			text_start_string = p;
			text_start_horiz = caret.y - clipping.y1;
		}
		auto p1 = p;
		if(match(&p, "#--")) // Header small
			p = textfln(skipsp(p), caret.x, x2, colors::header, metrics::small);
		else if(match(&p, "###")) // Header 3
			p = textfln(skipsp(p), caret.x, x2, colors::header, metrics::h3);
		else if(match(&p, "##")) // Header 2
			p = textfln(skipsp(p), caret.x, x2, colors::header, metrics::h2);
		else if(match(&p, "#")) // Header 1
			p = textfln(skipsp(p), caret.x, x2, colors::header, metrics::h1);
		else if(match(&p, "-#-")) // Citate
			p = citate(skipspcr(p), caret.x + metrics::padding * 2, x2, colors::special.mix(colors::window, 192), metrics::h3);
		else if(match(&p, "---")) { // Line
			p = skipspcr(p);
			separator(x2);
		} else if(match(&p, "* "))
			p = bullet_list(p, x2);
		else if(p[0] == '/' && ischa(p[1]))
			p = parse_widget_command(p + 1);
		else
			p = textfln(p, caret.x, x2, fore, font);
		if(p1 == p)
			break;
	}
	maxcaret.x -= x1; maxcaret.y -= y1;
	tab_pixels = push_tab;
	width = push_width;
	height = push_height;
}

void textf(const char* string, const char*& cashe_string, int& cashe_origin) {
	textf(string);
	cashe_string = text_start_string;
	cashe_origin = text_start_horiz;
}

void textfs(const char* string) {
	auto push_caret = caret;
	auto push_clipping = clipping;
	auto push_maxcaret = maxcaret;
	clipping.clear(); caret = {};
	textf(string);
	clipping = push_clipping;
	caret = push_caret;
	width = maxcaret.x;
	height = maxcaret.y;
	maxcaret = push_maxcaret;
}
