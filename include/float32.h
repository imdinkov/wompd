// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#ifndef FLOAT32_H
#define FLOAT32_H

#include <assert.h>
#include <limits.h>
#include <float.h>
#include <stdint.h>
#include <string.h>

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L && defined(__STDC_IEC_60559_TYPES__)
typedef _Float32 float32_t;
#else
typedef float float32_t;
#endif

static_assert(sizeof(float32_t) * CHAR_BIT == 32, "float32_t must be 32 bits");
static_assert(FLT_RADIX == 2, "floating-point radix must be 2");
static_assert(sizeof(uint32_t) == sizeof(float32_t), "uint32_t must match float32_t size");

#if defined(FLT_MANT_DIG)
static_assert(FLT_MANT_DIG == 24, "float32_t must have 24-bit significand");
#endif

static inline uint32_t float32_to_bits(float32_t x) {
    uint32_t bits = 0;
    memcpy(&bits, &x, sizeof bits);
    return bits;
}

static inline float32_t float32_from_bits(uint32_t bits) {
    float32_t x = 0.0f;
    memcpy(&x, &bits, sizeof x);
    return x;
}

#endif
