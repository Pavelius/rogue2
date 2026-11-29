/*
	Copyright 2026 by Pavel Chistyakov

	Licensed under the Apache License, Version 2.0 (the "License");
	you may not use this file except in compliance with the License.
	You may obtain a copy of the License at

	http://www.apache.org/licenses/LICENSE-2.0

	Unless required by applicable law or agreed to in writing, software
	distributed under the License is distributed on an "AS IS" BASIS,
	WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
	See the License for the specific language governing permissions and
	limitations under the License.
*/

#include "area.h"
#include "indexa.h"
#include "rand.h"

static unsigned short compare_index;

indexa indecies;

static int compare_distace(const void* v1, const void* v2) {
	auto p1 = *((short unsigned*)v1);
	auto p2 = *((short unsigned*)v2);
	auto d1 = area_range(p1, compare_index);
	auto d2 = area_range(p2, compare_index);
	return d1 - d2;
}

void indexa::sort(short unsigned i) {
	compare_index = i;
	qsort(data, count, sizeof(data[0]), compare_distace);
}

void indexa::select(short unsigned i, int range) {
	auto pb = data;
	auto pe = endof();
	auto cy = i / mps, cx = i % mps;
	for(auto y = cy - range; y <= cy + range; y++) {
		if(y < 0 || y >= mps)
			continue;
		for(auto x = cx - range; x <= cx + range; x++) {
			if(x < 0 || x >= mps)
				continue;
			auto i = y * mps + x;
			if(!area->features[i])
				continue;
			if(pb < pe)
				*pb++ = i;
		}
	}
	count = pb - data;
}

void indexa::select(short unsigned i, int radius, fnareais allow, bool keep) {
	auto pb = data;
	auto pe = endof();
	auto cy = i / mps, cx = i % mps;
	for(auto y = cy - radius; y <= cy + radius; y++) {
		if(y < 0 || y >= mps)
			continue;
		for(auto x = cx - radius; x <= cx + radius; x++) {
			if(x < 0 || x >= mps)
				continue;
			auto i = y * mps + x;
			if(allow(i) != keep)
				continue;
			if(pb < pe)
				*pb++ = i;
		}
	}
	count = pb - data;
}

void indexa::selectbox(short unsigned i, int radius) {
	if(i == 0xFFFF)
		return;
	auto cy = i / mps, cx = i % mps;
	auto x1 = cx - radius;
	auto x2 = cx + radius;
	auto y1 = cy - radius;
	auto y2 = cy + radius;
	if(x1 >= 0 && x1 < mps) {
		for(auto y = y1; y <= y2; y++)
			if(y >= 0 && y < mps)
				add(m2i(x1, y));
	}
	if(x2 >= 0 && x2 < mps) {
		for(auto y = y1; y <= y2; y++)
			if(y >= 0 && y < mps)
				add(m2i(x2, y));
	}
	if(y1 >= 0 && y1 < mps) {
		for(auto x = x1; x <= x2; x++)
			if(x >= 0 && x < mps)
				add(m2i(x, y1));
	}
	if(y2 >= 0 && y2 < mps) {
		for(auto x = x1; x <= x2; x++)
			if(x >= 0 && x < mps)
				add(m2i(x, y2));
	}
}

void indexa::select(fnareais allow, bool keep) {
	for(short unsigned i = 0; i < mps * mps; i++) {
		if(allow(i) != keep)
			continue;
		add(i);
	}
}

void indexa::match(areafn v, bool keep) {
	auto ps = data;
	for(auto i : *this) {
		if(area_is(i, v) != keep)
			continue;
		*ps++ = i;
	}
	count = ps - data;
}

void indexa::match(fnareais allow, bool keep) {
	auto ps = data;
	for(auto i : *this) {
		if(allow(i) != keep)
			continue;
		*ps++ = i;
	}
	count = ps - data;
}

void indexa::shuffle() {
	zshuffle(data, count);
}