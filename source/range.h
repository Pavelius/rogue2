#pragma once

int xrand();

struct rangei {
	unsigned char count = 0;
	unsigned char start = 1;
	int roll() const { return start + (count ? xrand() % count : 0); }
};

const char* getnm(const rangei& v);
