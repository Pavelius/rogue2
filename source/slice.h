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

#ifdef __GNUC__
using size_t = decltype(sizeof(0));
#endif

#define	lenghtof(C) (sizeof(C)/sizeof(C[0]))

typedef int(*fncompare)(const void*, const void*);
typedef int(*fngetnum)(const void* object);

typedef bool(*fnallow)(const void* object, int index);
typedef void(*fncommand)(void* object);
typedef bool(*fncondition)();
typedef void(*fnevent)(); // Callback function of any command executing
typedef bool(*fnvisible)(const void* object);
typedef const char*(*fngetname)(const void* object);

extern "C" int atexit(void(*)());

extern "C" void exit(int exit_code) noexcept(true);
extern "C" void	free(void* pointer);
extern "C" void	qsort(void* base, size_t num, size_t size, fncompare proc) noexcept(true);

extern "C" void* bsearch(const void* key, const void* base, size_t num, size_t size, fncompare proc) noexcept(true);
extern "C" void* malloc(size_t size);
extern "C" void* memchr(const void* ptr, int value, size_t num) noexcept(true);
extern "C" void* memcpy(void* destination, const void* source, size_t size) noexcept(true);
extern "C" void* memmove(void* destination, const void* source, size_t size) noexcept(true);
extern "C" void* memset(void* destination, int value, size_t size) noexcept(true);
extern "C" void* realloc(void *ptr, size_t size);

extern "C" int memcmp(const void* p1, const void* p2, size_t size) noexcept(true);

template<typename T>
struct slice {
	T* data = 0;
	size_t count = 0;
	typedef T data_type;
	constexpr slice() = default;
	template<size_t N> constexpr slice(T(&v)[N]) : data(v), count(N) {}
	constexpr slice(T* data, size_t count) : data(data), count(count) {}
	constexpr slice(T* data, const T* data_end) : data(data), count(data_end - data) {}
	constexpr explicit operator bool() const { return count != 0; }
	constexpr T* begin() const { return data; }
	constexpr const T* end() const { return data + count; }
	constexpr T& operator[](int n) const { return data[n]; }
	constexpr size_t size() const { return count; }
};