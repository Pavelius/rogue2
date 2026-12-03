#include "direction.h"
#include "world.h"

worldi world;

void world_set(short unsigned index, landscapen v, int sx, int sy) {
	auto x1 = index % wms;
	auto y1 = index / wms;
	for(auto y = 0; y < sy; y++) {
		for(auto x = 0; x < sx; x++) {
			auto m = wm2i(x1 + x, y1 + y);
			if(m >= wms * wms)
				continue;
			world.tiles[m] = v;
		}
	}
}

short unsigned world_to(short unsigned index, directionn d) {
	return Center;
}