#ifndef HSTACK_H
#define HSTACK_H

/*
  Example:

    #include "hstack.h"
    int main(void) {
        hstack_t(int, 12) s = {};
        hs_add(s, 1);
        hs_add(s, 2);
        while (hs_size(s)) {
            (void)hs_pop(s);
        }
        return 0;
    }

  Notes:
    - "et" stands for "empty top" (number of live elements).
*/

#include "hcommon.h"

#define hstack_t(type, max) struct { size_t et; type a[(max)]; }
typedef size_t hsiter_t;

#define _hs_elem_t(s)   HASTE_TYPEOF((s).a[0])
#define _hs_arr_off(s)  offsetof(HASTE_TYPEOF(s), a)
#define _hs_elem_sz(s)  sizeof((s).a[0])

#define hs_size(s)  ((s).et)
#define hs_cap(s)   (sizeof((s).a) / sizeof((s).a[0]))
#define hs_clear(s) ((void)((s).et = 0U))

static inline void *_hs_slot_ptr(size_t *et, size_t arr_off, size_t elem_sz, size_t idx) {
    return (char *)et + arr_off + idx * elem_sz;
}

static inline void _hs_add_val(
    size_t *et,
    size_t cap,
    size_t arr_off,
    size_t elem_sz,
    const void *val_ptr
) {
    HASTE_ASSERT(*et < cap, "hstack hs_add stack overflow");
    void *dst = _hs_slot_ptr(et, arr_off, elem_sz, (*et)++);
    memcpy(dst, val_ptr, elem_sz);
}

static inline void *_hs_pop_ptr(size_t *et, size_t arr_off, size_t elem_sz) {
    HASTE_ASSERT(*et > 0U, "hstack hs_pop stack underflow");
    return _hs_slot_ptr(et, arr_off, elem_sz, --(*et));
}

static inline void *_hs_top_ptr(size_t *et, size_t arr_off, size_t elem_sz) {
    HASTE_ASSERT(*et > 0U, "hstack hs_top on empty stack");
    return _hs_slot_ptr(et, arr_off, elem_sz, *et - 1U);
}

static inline void *_hs_at_A(size_t *et, size_t arr_off, size_t elem_sz, size_t idx) {
    HASTE_ASSERT(idx < *et, "hstack hs_A index out of bounds");
    return _hs_slot_ptr(et, arr_off, elem_sz, idx);
}

#define hs_add(s, x) _hs_add_val(                                               \
    &(s).et,                                                                    \
    hs_cap(s),                                                                  \
    _hs_arr_off(s),                                                             \
    _hs_elem_sz(s),                                                             \
    HASTE_VAL_PTR(_hs_elem_t(s), (x))                                           \
)

#define hs_pop(s) \
    ((_hs_elem_t(s))(*(_hs_elem_t(s) *)_hs_pop_ptr(&(s).et, _hs_arr_off(s), _hs_elem_sz(s))))

#define hs_top(s) \
    (*(_hs_elem_t(s) *)_hs_top_ptr(&(s).et, _hs_arr_off(s), _hs_elem_sz(s)))

#define hs_A(s, i) \
    (*(_hs_elem_t(s) *)_hs_at_A(&(s).et, _hs_arr_off(s), _hs_elem_sz(s), (size_t)(i)))

#define _hs_foreach_impl(it, s, et_ptr, idx_var, keep_var)                              \
    for (size_t *et_ptr = &(s).et; et_ptr != nullptr; et_ptr = nullptr)                 \
        for (size_t idx_var = 0U, keep_var = 1U; keep_var && idx_var < *et_ptr; ++idx_var) \
            if ((keep_var = 0U), false) {} else                                         \
                for (it = idx_var; !keep_var; keep_var = 1U)

#define hs_foreach(it, s) \
    _hs_foreach_impl(it, s, HASTE_SYM(_hs_ptr_), HASTE_SYM(_hs_idx_), HASTE_SYM(_hs_keep_))

#endif
