#pragma once

// IMPORTANT: It's best to avoid adding any includes to this file to avoid cyclic dependencies, because everyting depends on in.

#include <stdint.h>

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef float f32;
typedef double f64;
typedef unsigned char uchar;
typedef signed char schar;
typedef u64 usize;
typedef i64 isize;

#define PERIPHERALS_BASE 0x3F000000UL // TODO: might need to find a better file for this defintion at some point.
