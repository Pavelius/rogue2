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

#include "stream.h"
#include "stringbuilder.h"
#include "win.h"

#define INVALID_SET_FILE_POINTER ((DWORD)-1)

void iofile::home(char* result) {
	result[0] = 0;
	SHGetFolderPathA(0, CSIDL_PERSONAL, 0, SHGFP_TYPE_CURRENT, result);
}

iofile::find::find(const char* url) {
	stringbuilder sp(path);
	sp.add(url);
	char temp[261]; stringbuilder sb(temp);
	sb.add(path);
	sb.add("/*.*");
	handle = FindFirstFileA(temp, (WIN32_FIND_DATA*)&reserved);
	if(handle == ((void*)-1))
		handle = 0;
}

const char* iofile::find::fullname(char* result) {
	stringbuilder sb(result, result + 260);
	sb.clear();
	sb.add(path);
	sb.add("/");
	sb.add(name());
	return result;
}

void iofile::find::next() {
	if(!handle)
		return;
	if(!FindNextFileA(handle, (WIN32_FIND_DATA*)&reserved)) {
		FindClose(handle);
		handle = 0;
	}
}

iofile::find::~find() {
	if(handle)
		FindClose(handle);
	handle = 0;
}

const char* iofile::find::name() {
	return ((WIN32_FIND_DATA*)&reserved)->cFileName;
}

bool iofile::create(const char* url, unsigned flags) {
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

void iofile::close() {
	CloseHandle((void*)handle);
	handle = 0;
}

char* iofile::getdir(char* url, int size) {
	if(!GetCurrentDirectoryA(size, url))
		return 0;
	return url;
}

char* iofile::getmodule(char* url, int size) {
	if(!GetModuleFileNameA(0, url, size))
		return 0;
	return url;
}

bool iofile::setdir(const char* url) {
	return SetCurrentDirectoryA(url) != 0;
}

bool iofile::remove(const char* url) {
	return DeleteFileA(url) != 0;
}

int iofile::read(void* p, int size) {
	unsigned opsize;
	if(!ReadFile((void*)handle, p, size, &opsize, 0))
		return 0;
	return opsize;
}

int iofile::write(const void* p, int size) {
	unsigned opsize;
	if(!WriteFile((void*)handle, p, size, &opsize, 0))
		return 0;
	return opsize;
}

int iofile::seek(int pos, int rel) {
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

bool iofile::exist(const char* url) {
	auto f = GetFileAttributesA(url);
	return f != 0xFFFFFFFF;
}

bool iofile::makedir(const char* url) {
	return CreateDirectoryA(url, 0) != 0;
}

bool iofile::getfullurl(const char* short_url, char* url, int size) {
	return GetFullPathNameA(short_url, size, url, 0) != 0;
}