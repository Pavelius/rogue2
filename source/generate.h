#pragma once

#include "rand.h"
#include "slice.h"

template<typename T> slice<T> random_group(T v); // Get random collection

template<typename T>
T random(T v) {
	auto source = random_group(v);
	while(source) {
		v = source.data[xrand() % source.count];
		source = random_group(v);
	}
	return v;
}

template<typename T>
bool is_inside(T v, T random_records) {
	auto source = random_group(random_records);
	while(source) {
		for(auto e : source) {
			if(is_inside(v, e))
				return true;
		}
		return false;
	}
	return v == random_records;
}

template<typename T, int t1, int t2>
const char* test_random() {
	for(auto i = (T)t1; i <= (T)t2; i = (T)(i + 1)) {
		auto source = random_group(i);
		if(!source)
			return "Not identified random group elements.";
	}
	return 0;
}