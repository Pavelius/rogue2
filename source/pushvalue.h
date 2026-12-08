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

template<typename T>
struct remove_reference {
	using type = T;
};

template<typename T>
struct remove_reference<T&> {
	using type = T;
};

template<typename T>
class pushvalue {
	T&	ref;
public:
	T	value;
	pushvalue(T& ref) : ref(ref), value(ref) {}
	pushvalue(T& ref, T nv) : ref(ref), value(ref) { ref = nv; }
	~pushvalue() { ref = value; }
};

template<auto& V>
class pushvar {
	using T = typename remove_reference<decltype(V)>::type;
	T old;
public:
	pushvar() : old(V) {}
	pushvar(const T& value) : old(V) { V = value; }
	pushvar(const pushvar&) = delete;
	pushvar& operator=(const pushvar&) = delete;
	~pushvar() { V = old; }
};
