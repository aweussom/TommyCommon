// SPDX-License-Identifier: GPL-3.0-or-later
// vec4.h - MSVC's stand-in for the compiler vectors the engines are written with (GCC and Clang's vector_size): the same lanes,
// the same order of operations, no fused multiply-add. Needs /arch:AVX2.
#pragma once

#include <immintrin.h>

namespace tommy
{
struct Double4
{
    __m256d v = _mm256_setzero_pd();

    Double4() = default;
    __forceinline Double4 (__m256d x) : v (x) {}
    __forceinline double operator[] (int i) const
    {
        alignas (32) double a[4];
        _mm256_store_pd (a, v);
        return a[i];
    }
    __forceinline friend Double4 operator+ (Double4 a, Double4 b) { return _mm256_add_pd (a.v, b.v); }
    __forceinline friend Double4 operator- (Double4 a, Double4 b) { return _mm256_sub_pd (a.v, b.v); }
    __forceinline friend Double4 operator* (Double4 a, Double4 b) { return _mm256_mul_pd (a.v, b.v); }
    __forceinline friend Double4 operator* (Double4 a, double b) { return _mm256_mul_pd (a.v, _mm256_set1_pd (b)); }
    __forceinline friend Double4 operator* (double a, Double4 b) { return b * a; }
    __forceinline Double4& operator+= (Double4 b) { return *this = *this + b; }
    __forceinline Double4& operator-= (Double4 b) { return *this = *this - b; }
};
} // namespace tommy
