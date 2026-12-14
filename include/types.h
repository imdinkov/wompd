// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>
#include <bits/floatn.h>

#define MATH_PI 3.141592653589793
#define MATH_PI_A2 ( MATH_PI + MATH_PI )

//#define TRUE  1
//#define FALSE 0

#define RET_FAILED  1
#define RET_SUCCESS 0

typedef int8_t  i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef _Float16  f16;
typedef _Float32  f32;
typedef _Float64  f64;
typedef _Float128 f128;

#endif
