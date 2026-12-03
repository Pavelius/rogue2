#pragma once

enum landscapen : unsigned char;
enum directionn : unsigned char;

const unsigned char wms = 32;

inline short unsigned wm2i(int x, int y) { return (unsigned short)(y * wms + x); }
inline int wm2x(short unsigned i) { return i % wms; }
inline int wm2y(short unsigned i) { return i / wms; }

extern landscapen world_tiles[wms * wms];

void world_set(short unsigned index, landscapen v);
void world_set(short unsigned index, landscapen v, int sx, int sy);
short unsigned world_to(short unsigned index, directionn d, short unsigned me = 0xFFFF);
