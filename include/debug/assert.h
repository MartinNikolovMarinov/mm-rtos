#pragma once

#include "types.h"

void raise_panic(const char* expr, const char* file, u32 line, const char* function, const char* fmt, ...);

#define PANIC(expr, ...)                                                               \
    do {                                                                               \
        if (!(expr))                                                                   \
            raise_panic(#expr, __FILE__, __LINE__, __PRETTY_FUNCTION__,                \
                        __VA_OPT__(__VA_ARGS__,) nullptr);                             \
    } while (0)
