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

#pragma once

#define FG(V) (1<<V)
#define FGT(C, V) (C&FG(V))!=0

// Abstract flag set
template<unsigned N, typename T = unsigned char>
class flagable {
	static constexpr unsigned s = sizeof(T) * 8;
	T data[N];
public:
	constexpr explicit operator bool() const { for(auto e : data) if(e) return true; return false; }
	constexpr flagable() : data{0} {}
	template<typename... Ts> constexpr flagable(T v, Ts... args) : flagable(args...) { set(v); }
	constexpr void add(const flagable<N, T>& v) { for(unsigned i = 0; i < N; i++) data[i] |= v.data[i]; }
	constexpr void clear() { for(unsigned i = 0; i < N; i++) data[i] = 0; }
	constexpr bool is(short unsigned v) const { return (data[v / s] & (1 << (v % s))) != 0; }
	constexpr void remove(short unsigned v) { data[v / s] &= ~(1 << (v % s)); }
	constexpr void set(short unsigned v) { data[v / s] |= 1 << (v % s); }
	constexpr void set(short unsigned v, bool b) { b ? set(v) : remove(v); }
};
// Abstract flag set partial
template<typename T>
class flagable<1, T> {
	T data;
public:
	constexpr explicit operator bool() const { return data != 0; }
	constexpr flagable() : data(0) {}
	constexpr flagable(T data) : data(data) {}
//	template<typename... Ts> constexpr flagable(unsigned v, Ts... args) : flagable(args...) { set(v); }
	constexpr void add(const flagable<1, T>& v) { data |= v.data; }
	constexpr void clear() { data = 0; }
	constexpr bool is(short unsigned v) const { return (data & (1 << v)) != 0; }
	constexpr void remove(short unsigned v) { data &= ~(1 << v); }
	constexpr void set(short unsigned v) { data |= (1 << v); }
	constexpr void set(short unsigned v, bool b) { b ? set(v) : remove(v); }
};
typedef flagable<1, unsigned long long> flag64;
typedef flagable<1, unsigned> flag32;
typedef flagable<1, unsigned short> flag16;
typedef flagable<1, unsigned char> flag8;