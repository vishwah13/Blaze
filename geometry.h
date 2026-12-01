#pragma once
#include <math.h>
#include <assert.h>
#include <stdio.h>

template<int n> 
struct vec {
	double data[n] = { 0 };
	double& operator[](const int i) { assert(i >= 0 && i < n); return data[i]; }
	double operator[](const int i) const { assert(i >= 0 && i < n); return data[i]; }
};

template<>
struct vec<3>{
	double x = 0, y = 0, z = 0;
	double& operator[](const int i) { assert(i >= 0 && i < 3); return i ? (1 == i ? y : z) : x; }
	double  operator[](const int i) const { assert(i >= 0 && i < 3); return i ? (1 == i ? y : z) : x; }
};

using vec3 = vec<3>;