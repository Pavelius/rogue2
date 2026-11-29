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

#include "io_stream.h"
#include "stringbuilder.h"
#include "win.h"

#define INVALID_SET_FILE_POINTER ((DWORD)-1)

io::file::file() : handle(0) {
}

io::file::file(const char* url, unsigned flags) : file() {
	create(url, flags);
}

io::file::~file() {
	close();
}

io::file::find::find(const char* url) {
	stringbuilder sp(path);
	sp.add(url);
	char temp[261]; stringbuilder sb(temp);
	sb.add(path);
	sb.add("/*.*");
	handle = FindFirstFileA(temp, (WIN32_FIND_DATA*)&reserved);
	if(handle == ((void*)-1))
		handle = 0;
}

const char* io::file::find::fullname(char* result) {
	stringbuilder sb(result, result + 260);
	sb.clear();
	sb.add(path);
	sb.add("/");
	sb.add(name());
	return result;
}

void io::file::find::next() {
	if(!handle)
		return;
	if(!FindNextFileA(handle, (WIN32_FIND_DATA*)&reserved)) {
		FindClose(handle);
		handle = 0;
	}
}

io::file::find::~find() {
	if(handle)
		FindClose(handle);
	handle = 0;
}

const char* io::file::find::name() {
	return ((WIN32_FIND_DATA*)&reserved)->cFileName;
}

bool io::file::create(const char* url, unsigned flags) {
	if(handle)
		return true;
	handle = CreateFileA(url,
		(flags&StreamWrite) ? GENERIC_WRITE : GENERIC_READ,
		0,
		0,
		(flags&StreamWrite) ? CREATE_ALWAYS : OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		0);
	if(handle == (void*)-1)
		handle = 0;
	else {
		if((flags&(StreamText | StreamWrite)) == (StreamText | StreamWrite)) {
			static unsigned char header_utf8[] = {0xEF, 0xBB, 0xBF};
			write(header_utf8, sizeof(header_utf8));
		}
	}
	return (*this);
}

void io::file::close() {
	CloseHandle((void*)handle);
	handle = 0;
}

char* io::file::getdir(char* url, int size) {
	if(!GetCurrentDirectoryA(size, url))
		return 0;
	return url;
}

char* io::file::getmodule(char* url, int size) {
	if(!GetModuleFileNameA(0, url, size))
		return 0;
	return url;
}

bool io::file::setdir(const char* url) {
	return SetCurrentDirectoryA(url) != 0;
}

bool io::file::remove(const char* url) {
	return DeleteFileA(url) != 0;
}

int io::file::read(void* p, int size) {
	unsigned opsize;
	if(!ReadFile((void*)handle, p, size, &opsize, 0))
		return 0;
	return opsize;
}

int io::file::write(const void* p, int size) {
	unsigned opsize;
	if(!WriteFile((void*)handle, p, size, &opsize, 0))
		return 0;
	return opsize;
}

int io::file::seek(int pos, int rel) {
	int mm = FILE_BEGIN;
	switch(rel) {
	case SeekCur: mm = FILE_CURRENT; break;
	case SeekEnd: mm = FILE_END; break;
	}
	auto n = SetFilePointer(handle, pos, 0, mm);
	if(n == INVALID_SET_FILE_POINTER)
		return 0;
	return n;
}

bool io::file::exist(const char* url) {
	auto f = GetFileAttributesA(url);
	return f != 0xFFFFFFFF;
}

bool io::file::makedir(const char* url) {
	return CreateDirectoryA(url, 0) != 0;
}

bool io::file::getfullurl(const char* short_url, char* url, int size) {
	return GetFullPathNameA(short_url, size, url, 0) != 0;
}