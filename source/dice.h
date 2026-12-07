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

extern int xrand();

struct dice {
	char c, d, b, m;
	constexpr explicit operator bool() const { return c != 0; }
	constexpr int maximum() const { return d ? c * d + b : c; }
	constexpr int minimum() const { return d ? c * 1 + b : c; }
	int	roll() const {
		if(!d)
			return c;
		int r = b;
		for(auto i = c; i > 0; i--)
			r += 1 + xrand() % d;
		if(m)
			r *= m;
		return r;
	}
};