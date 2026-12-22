#include "str.h"
#include "macro_magic.h"

str cstr_to_str(char* x) {
    usize l = cstr_len(x);
    str ret = { .data = x, .len = l };
    return ret;
}

str_view cstr_to_str_view(const char* x) {
    usize l = cstr_len(x);
    str_view ret = { .data = x, .len = l };
    return ret;
}

str_view str_to_str_view(str x) {
    str_view ret = { .data = x.data, .len = x.len };
    return ret;
}

usize cstr_len(const char* x) {
    // TODO: [SIMD] Optimize this to use NEON once it is available.

    usize l = 0;
    while (*x++) l++;
    return l;
}

void cstr_reverse(char *out, usize len) {
    for (usize i = 0; i < len / 2; i++) {
        SWAP(out[i], out[len - i - 1]);
    }
}

usize u8_to_cstr(u8 x, char* out) { return u64_to_cstr(x, out); }
usize u16_to_cstr(u16 x, char* out) { return u64_to_cstr(x, out); }
usize u32_to_cstr(u32 x, char* out) { return u64_to_cstr(x, out); }

usize u64_to_cstr(u64 x, char* out) {
    // TODO: [SIMD] Optimize this to use NEON once it is available.

    usize len = 0;
    do {
        out[len] = digit_to_ascii_char((u32)(x % 10));
        len++;
        x /= 10;
    } while (x != 0);

    cstr_reverse(out, len);

    out[len] = '\0';
    return len;
}

usize i8_to_cstr(i8 x, char* out) { return i64_to_cstr(x, out); }
usize i16_to_cstr(i16 x, char* out) { return i64_to_cstr(x, out); }
usize i32_to_cstr(i32 x, char* out) { return i64_to_cstr(x, out); }

usize i64_to_cstr(i64 x, char* out) {
    if (x >= 0) {
        return u64_to_cstr((u64)x, out);
    }

    // Handle negative number.
    out[0] = '-';
    u64 magnitude = -((u64)x);
    u64 ret = u64_to_cstr(magnitude, out + 1);
    return ret + 1;
}

void u8_to_str(u8 x, str* out) { out->len = u8_to_cstr(x, out->data); }
void u16_to_str(u16 x, str* out) { out->len = u16_to_cstr(x, out->data); }
void u32_to_str(u32 x, str* out) { out->len = u32_to_cstr(x, out->data); }
void u64_to_str(u64 x, str* out) { out->len = u64_to_cstr(x, out->data); }

void i8_to_str(i8 x, str* out) { out->len = i8_to_cstr(x, out->data); }
void i16_to_str(i16 x, str* out) { out->len = i16_to_cstr(x, out->data); }
void i32_to_str(i32 x, str* out) { out->len = i32_to_cstr(x, out->data); }
void i64_to_str(i64 x, str* out) { out->len = i64_to_cstr(x, out->data); }

char digit_to_ascii_char(u32 x) {
    return (char)('0' + x);
}
