#ifndef HRINGBUFFER_H
#define HRINGBUFFER_H

/*
  Static overwriting circular history buffer.
  - Zero-initialized (`hringbuffer_t(T, N) rb = {};`).
  - `hrb_add` appends to the newest end; when full, it overwrites the oldest element.
  - Logical index `0` is always the oldest live element (`hrb_front`), and
    `hrb_size(rb) - 1` is the newest live element (`hrb_top`).
  - `hrb_pop` removes and returns the oldest live element.
*/

#include "hcommon.h"

typedef struct {
    size_t start;
    size_t n;
} _hrb_meta_t;

#define hringbuffer_t(type, max) struct { _hrb_meta_t meta; type a[(max)]; }
typedef size_t hrbiter_t;

#define _hrb_elem_t(b)  HASTE_TYPEOF((b).a[0])
#define _hrb_arr_off(b) offsetof(HASTE_TYPEOF(b), a)
#define _hrb_elem_sz(b) sizeof((b).a[0])

#define hrb_size(b)  ((b).meta.n)
#define hrb_cap(b)   (sizeof((b).a) / sizeof((b).a[0]))
#define hrb_full(b)  ((b).meta.n == hrb_cap(b))

static inline void _hrb_clear_impl(_hrb_meta_t *meta) {
    meta->start = 0U;
    meta->n = 0U;
}

static inline void *_hrb_phys_ptr(_hrb_meta_t *meta, size_t arr_off, size_t elem_sz, size_t phys) {
    return (char *)meta + arr_off + phys * elem_sz;
}

static inline void _hrb_add_val(
    _hrb_meta_t *meta,
    size_t cap,
    size_t arr_off,
    size_t elem_sz,
    const void *val_ptr
) {
    HASTE_ASSERT(cap > 0U, "hringbuffer capacity must be > 0");
    size_t phys = (meta->start + meta->n) % cap;
    if (meta->n < cap) {
        ++meta->n;
    } else {
        meta->start = (meta->start + 1U) % cap;
    }
    void *dst = _hrb_phys_ptr(meta, arr_off, elem_sz, phys);
    memcpy(dst, val_ptr, elem_sz);
}

static inline void *_hrb_pop_ptr(_hrb_meta_t *meta, size_t cap, size_t arr_off, size_t elem_sz) {
    HASTE_ASSERT(meta->n > 0U, "hringbuffer hrb_pop on empty buffer");
    size_t phys = meta->start;
    meta->start = (meta->start + 1U) % cap;
    --meta->n;
    return _hrb_phys_ptr(meta, arr_off, elem_sz, phys);
}

static inline void *_hrb_at_A(
    _hrb_meta_t *meta,
    size_t cap,
    size_t arr_off,
    size_t elem_sz,
    size_t idx
) {
    HASTE_ASSERT(idx < meta->n, "hringbuffer hrb_A index out of bounds");
    return _hrb_phys_ptr(meta, arr_off, elem_sz, (meta->start + idx) % cap);
}

static inline void *_hrb_at_a(
    _hrb_meta_t *meta,
    size_t cap,
    size_t arr_off,
    size_t elem_sz,
    size_t idx
) {
    HASTE_ASSERT(meta->n > 0U, "hringbuffer hrb_a on empty buffer");
    return _hrb_phys_ptr(meta, arr_off, elem_sz, (meta->start + (idx % meta->n)) % cap);
}

static inline void *_hrb_front_ptr(_hrb_meta_t *meta, size_t arr_off, size_t elem_sz) {
    HASTE_ASSERT(meta->n > 0U, "hringbuffer hrb_front on empty buffer");
    return _hrb_phys_ptr(meta, arr_off, elem_sz, meta->start);
}

static inline void *_hrb_top_ptr(_hrb_meta_t *meta, size_t cap, size_t arr_off, size_t elem_sz) {
    HASTE_ASSERT(meta->n > 0U, "hringbuffer hrb_top on empty buffer");
    return _hrb_phys_ptr(meta, arr_off, elem_sz, (meta->start + meta->n - 1U) % cap);
}

#define hrb_clear(b) _hrb_clear_impl(&(b).meta)

#define hrb_add(b, x) _hrb_add_val(                                             \
    &(b).meta,                                                                  \
    hrb_cap(b),                                                                 \
    _hrb_arr_off(b),                                                            \
    _hrb_elem_sz(b),                                                            \
    HASTE_VAL_PTR(_hrb_elem_t(b), (x))                                          \
)

#define hrb_pop(b) \
    ((_hrb_elem_t(b))(*(_hrb_elem_t(b) *)_hrb_pop_ptr(&(b).meta, hrb_cap(b), _hrb_arr_off(b), _hrb_elem_sz(b))))

#define hrb_A(b, i) \
    (*(_hrb_elem_t(b) *)_hrb_at_A(&(b).meta, hrb_cap(b), _hrb_arr_off(b), _hrb_elem_sz(b), (size_t)(i)))

#define hrb_a(b, i) \
    (*(_hrb_elem_t(b) *)_hrb_at_a(&(b).meta, hrb_cap(b), _hrb_arr_off(b), _hrb_elem_sz(b), (size_t)(i)))

#define hrb_front(b) \
    (*(_hrb_elem_t(b) *)_hrb_front_ptr(&(b).meta, _hrb_arr_off(b), _hrb_elem_sz(b)))

#define hrb_top(b) \
    (*(_hrb_elem_t(b) *)_hrb_top_ptr(&(b).meta, hrb_cap(b), _hrb_arr_off(b), _hrb_elem_sz(b)))

#define _hrb_foreach_impl(it, b, rb_ptr, idx_var, keep_var)                             \
    for (_hrb_meta_t *rb_ptr = &(b).meta; rb_ptr != nullptr; rb_ptr = nullptr)          \
        for (size_t idx_var = 0U, keep_var = 1U; keep_var && idx_var < rb_ptr->n; ++idx_var) \
            if ((keep_var = 0U), false) {} else                                         \
                for (it = idx_var; !keep_var; keep_var = 1U)

#define hrb_foreach(it, b) \
    _hrb_foreach_impl(it, b, HASTE_SYM(_hrb_ptr_), HASTE_SYM(_hrb_idx_), HASTE_SYM(_hrb_keep_))

#endif
