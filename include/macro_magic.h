#pragma once

// Helpers for variadic macros creation.

#define __C_RSEQ_N__ 10,9,8,7,6,5,4,3,2,1,0
#define __C_ARG_N__(_1_, _2_, _3_, _4_, _5_, _6_, _7_, _8_, _9_, _10_, N, ...) N
#define __EXPAND_ARGS(args) __C_ARG_N__ args
#define __COUNT_ARGS_MAX10(...) __EXPAND_ARGS((__VA_ARGS__, __C_RSEQ_N__))
#define __OVERLOAD_MACRO2(name, count) name##count
#define __OVERLOAD_MACRO1(name, count) __OVERLOAD_MACRO2(name, count)
#define __OVERLOAD_MACRO(name, count) __OVERLOAD_MACRO1(name, count)

#define C_VFUNC(func, ...) __OVERLOAD_MACRO(func, __COUNT_ARGS_MAX10(__VA_ARGS__)) (__VA_ARGS__)

// Zero Cost defer.

#define defer _Defer

// Swap macro.

#define SWAP(a, b)                                                             \
    do {                                                                       \
        typeof(&(a)) CONCAT(swap_a_, __LINE__)   = &(a);                       \
        typeof(&(b)) CONCAT(swap_b_, __LINE__)   = &(b);                       \
        typeof(a)    CONCAT(swap_tmp_, __LINE__) = *CONCAT(swap_a_, __LINE__); \
        *CONCAT(swap_a_, __LINE__) = *CONCAT(swap_b_, __LINE__);               \
        *CONCAT(swap_b_, __LINE__) = CONCAT(swap_tmp_, __LINE__);              \
    } while (0)

// Concat macro.

#define __CONCAT2(A, B) A##B
#define CONCAT(A, B) __CONCAT2(A, B)

// Stringify macro.

#define __STRINGIFY(x) #x
#define STRINGIFY(x) __STRINGIFY(x)

// Get the name of a variable.

#define __NAME_OF_VAR(x) ((void)sizeof(x), #x)
#define NAME_OF_VAR(x) __NAME_OF_VAR(x)

// Never inline macro.

#define NEVER_INLINE __attribute__((__noinline__))

// Define a packed struct macro.

#define PACKED __attribute__((packed))

// Unreachable code macro.

#define UNREACHABLE __builtin_unreachable()
