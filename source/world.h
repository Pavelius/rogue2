#pragma once

#include "point.h"

enum landscapen : unsigned char;
enum directionn : unsigned char;

const unsigned char wms = 32;

inline short unsigned wm2i(int x, int y) { return (unsigned short)(y * wms + x); }
inline short unsigned wm2i(point v) { return wm2i(v.x, v.y); }
inline int wm2x(short unsigned i) { return i % wms; }
inline int wm2y(short unsigned i) { return i / wms; }

struct worldi {
	landscapen	tiles[wms * wms];
};
extern worldi world;

void world_set(short unsigned index, landscapen v, int sx, int sy);
short unsigned world_to(short unsigned index, directionn d, short unsigned me = 0xFFFF);
