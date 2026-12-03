#include "direction.h"
#include "world.h"

landscapen world_tiles[wms * wms];

void world_set(short unsigned index, landscapen v) {
	if(index < wms * wms)
		world_tiles[index] = v;
}

void world_set(short unsigned index, landscapen v, int sx, int sy) {
	auto x1 = index % wms;
	auto y1 = index / wms;
	for(auto y = 0; y < sy; y++) {
		for(auto x = 0; x < sx; x++) {
			auto m = wm2i(x1 + x, y1 + y);
			world_set(m, v);
		}
	}
}

short unsigned world_to(short unsigned index, directionn d, short unsigned me) {
	switch(d) {
	case North: return (wm2y(index) == 0) ? me : index - wms;
	case South: return (wm2y(index) == wms - 1) ? me : index + wms;
	case West: return (wm2x(index) == 0) ? me : index - 1;
	case East: return (wm2x(index) == wms - 1) ? me : index + 1;
	default: return me;
	}
}