#pragma once

#include "types.h"

typedef struct str {
    char* data;
    usize len;
} str;

typedef struct str_view {
    const char* data;
    usize len;
} str_view;

str cstr_to_str(char* x);
str_view cstr_to_str_view(const char* x);
str_view str_to_str_view(str x);

usize cstr_len(const char* x);
void cstr_reverse(char* out, usize len);

usize u8_to_cstr(u8 x, char* out);
usize u16_to_cstr(u16 x, char* out);
usize u32_to_cstr(u32 x, char* out);
usize u64_to_cstr(u64 x, char* out);
usize i8_to_cstr(i8 x, char* out);
usize i16_to_cstr(i16 x, char* out);
usize i32_to_cstr(i32 x, char* out);
usize i64_to_cstr(i64 x, char* out);

void u8_to_str(u8 x, str* out);
void u16_to_str(u16 x, str* out);
void u32_to_str(u32 x, str* out);
void u64_to_str(u64 x, str* out);
void i8_to_str(i8 x, str* out);
void i16_to_str(i16 x, str* out);
void i32_to_str(i32 x, str* out);
void i64_to_str(i64 x, str* out);

char digit_to_ascii_char(u32 x);
