#pragma once

typedef void(*fnlistrow)(int index, void* data);
typedef void(*fnevent)();

extern int list_hilite;

int list_per_page(int row_height);

void choose_list_command();
void ensure_visible(int& origin, int current, int maximum, int per_page);
void paint_list(int& origin, int& current, int maximum, void* elements, unsigned element_size, int row_height, fnlistrow proc, fnevent command);