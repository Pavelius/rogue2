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

#pragma once

struct bstream {
	unsigned char* data;
	unsigned pos;
	unsigned maximum;
	constexpr bstream(unsigned char* data, unsigned maximum_bytes) : data(data), pos(0), maximum(maximum_bytes * 8) {}
	constexpr explicit operator bool() const { return pos < maximum; }
	constexpr unsigned bit(unsigned pos) const { return ((data[pos >> 3] >> (pos & 0x7)) & (unsigned char)1); }
	constexpr unsigned get() { return bit(pos++); }
	constexpr unsigned get(int size) { unsigned r = 0; while(size-- > 0) r = (r << 1) | (get() ? 1 : 0); return r; }
	void put(int value, int size) {
		for(int j = size - 1; j >= 0; j--, pos++) {
			if(value & (1 << j))
				data[pos >> 3] |= 1 << (7 - (pos & (8 - 1)));
			else
				data[pos >> 3] &= ~(1 << (7 - (pos & (8 - 1))));
		}
	}
};