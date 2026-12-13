#include "area.h"
#include "direction.h"

landscapen world_tiles[mps * mps];

void world_set(short unsigned index, landscapen v) {
	if(index < mps * mps)
		world_tiles[index] = v;
}

void world_set(short unsigned index, landscapen v, int sx, int sy) {
	auto x1 = index % mps;
	auto y1 = index / mps;
	for(auto y = 0; y < sy; y++) {
		for(auto x = 0; x < sx; x++) {
			auto m = m2i(x1 + x, y1 + y);
			world_set(m, v);
		}
	}
}