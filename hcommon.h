#ifndef HCOMMON_H
#define HCOMMON_H

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
#elif defined(__cplusplus) && __cplusplus >= 202302L
#else
# error "C23 or C++23 is required for haste-containers."
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
# include <type_traits>
# define HASTE_TYPEOF(expr) std::remove_reference_t<decltype(expr)>
# define HASTE_AUTO_PTR     auto *

template <typename T>
static inline const T *_haste_keep_ref(const T &v) { return &v; }

/* Allows `const char *` string literals where `char *` is stored without `-Wwrite-strings`,
 * while rejecting unrelated pointer/value conversions just like C initialization. */
template <typename TargetT, typename ArgT>
static inline TargetT _haste_coerce_val(ArgT &&arg) {
    if constexpr (std::is_same_v<std::remove_cv_t<TargetT>, char *> &&
                  std::is_convertible_v<ArgT, const char *>) {
        return const_cast<char *>(static_cast<const char *>(arg));
    } else {
        TargetT tmp = arg;
        return tmp;
    }
}

# define HASTE_VAL_PTR(val_type, expr) \
    _haste_keep_ref<val_type>(_haste_coerce_val<val_type>(expr))
#else
# define HASTE_TYPEOF(expr) typeof(expr)
# define HASTE_AUTO_PTR     auto
# define HASTE_VAL_PTR(val_type, expr) (&(const val_type){ (expr) })
#endif

#define _HASTE_CAT_INNER(a, b) a##b
#define HASTE_CAT(a, b)        _HASTE_CAT_INNER(a, b)
#define HASTE_SYM(prefix)      HASTE_CAT(prefix, __LINE__)

static inline void _haste_panic(
    const char *file,
    int line,
    const char *func,
    const char *expr_str,
    const char *msg
) {
    fprintf(
        stderr,
        "[haste] assertion failed at %s:%d (%s): %s (%s)\n",
        file,
        line,
        func,
        msg,
        expr_str
    );
    fflush(stderr);
    abort();
}

#ifndef HASTE_ASSERT
# ifdef NDEBUG
#  define HASTE_ASSERT(cond, msg) ((void)0)
# else
#  define HASTE_ASSERT(cond, msg) \
    ((cond) ? (void)0 : _haste_panic(__FILE__, __LINE__, __func__, #cond, (msg)))
# endif
#endif

static inline
void * _haste_xmalloc(size_t bytes) {
    void *ptr = malloc(bytes ? bytes : 1U);
    HASTE_ASSERT(ptr != nullptr, "out of memory in malloc");
    return ptr;
}

static inline
void * _haste_xcalloc(size_t count, size_t elem_size) {
    void *ptr = calloc(count ? count : 1U, elem_size ? elem_size : 1U);
    HASTE_ASSERT(ptr != nullptr, "out of memory in calloc");
    return ptr;
}

static inline
void * _haste_xrealloc(void *old_ptr, size_t bytes) {
    void *ptr = realloc(old_ptr, bytes ? bytes : 1U);
    HASTE_ASSERT(ptr != nullptr, "out of memory in realloc");
    return ptr;
}

static inline
size_t _haste_roundup_pow2(size_t x) {
    if (x <= 2U) {
        return 2U;
    }
    --x;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
#if SIZE_MAX > 0xffffffffU
    x |= x >> 32;
#endif
    return x + 1U;
}

#endif
