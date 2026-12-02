#pragma once

enum landscapen : unsigned char;

const unsigned char wms = 32;

inline short unsigned wm2i(int x, int y) { return (unsigned short)(y * wms + x); }

extern landscapen world[wms * wms];

void world_set(short unsigned index, landscapen v, int sx, int sy);
