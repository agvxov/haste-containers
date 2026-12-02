#ifndef HVEC_H
#define HVEC_H
/*
  Example:

    #include "hvec.h"
    int main(void) {
        hvec_t(int) v = {};
        hv_add(v, 10);      // append
        hv_a(v, 20) = 5;    // dynamic safe lvalue access (resizes + zero-fills gap)
        hv_A(v, 20) = 4;    // direct bounds-checked lvalue access
        (void)hv_pop(v);
        hv_destroy(v);
        return 0;
    }
*/

#include "hcommon.h"

typedef struct {
    size_t n;
    size_t m;
    void *a;
} _hv_meta_t;

#define hvec_t(type)                \
    struct {                        \
        _hv_meta_t meta;            \
        type *type_guard;           \
    }

typedef size_t hviter_t;
#define _hv_ptr_t(v)  HASTE_TYPEOF((v).type_guard)
#define _hv_elem_t(v) HASTE_TYPEOF(*(v).type_guard)

static inline void *_hv_grow_one(size_t *m, void *a, size_t elem_size) {
    *m = (*m != 0U) ? (*m << 1U) : 2U;
    return _haste_xrealloc(a, elem_size * (*m));
}

static inline void _hv_clear_impl(_hv_meta_t *meta) {
    meta->n = 0U;
}

static inline void _hv_destroy_impl(_hv_meta_t *meta) {
    free(meta->a);
    meta->a = nullptr;
    meta->n = 0U;
    meta->m = 0U;
}

static inline void _hv_resize_impl(_hv_meta_t *meta, size_t elem_size, size_t new_cap) {
    if (new_cap > meta->m) {
        meta->m = new_cap;
        meta->a = _haste_xrealloc(meta->a, elem_size * new_cap);
    }
}

static inline void *_hv_at_A(_hv_meta_t *meta, size_t elem_size, size_t idx) {
    HASTE_ASSERT(idx < meta->n, "hvec hv_A index out of bounds");
    return (char *)meta->a + idx * elem_size;
}

static inline void *_hv_at_a(_hv_meta_t *meta, size_t elem_size, size_t idx) {
    size_t old_n = meta->n;
    if (meta->m <= idx) {
        size_t target = _haste_roundup_pow2(idx + 1U);
        meta->m = target;
        meta->a = _haste_xrealloc(meta->a, elem_size * target);
    }
    if (old_n <= idx) {
        memset((char *)meta->a + old_n * elem_size, 0, (idx + 1U - old_n) * elem_size);
        meta->n = idx + 1U;
    }
    return (char *)meta->a + idx * elem_size;
}

static inline void *_hv_top_ptr(_hv_meta_t *meta, size_t elem_size) {
    HASTE_ASSERT(meta->n > 0U, "hvec hv_top on empty vector");
    return (char *)meta->a + (meta->n - 1U) * elem_size;
}

static inline void *_hv_pop_ptr(_hv_meta_t *meta, size_t elem_size) {
    HASTE_ASSERT(meta->n > 0U, "hvec hv_pop on empty vector");
    return (char *)meta->a + (--meta->n) * elem_size;
}

static inline void *_hv_addp_impl(_hv_meta_t *meta, size_t elem_size) {
    if (meta->n == meta->m) {
        meta->a = _hv_grow_one(&meta->m, meta->a, elem_size);
    }
    return (char *)meta->a + (meta->n++) * elem_size;
}

static inline void _hv_add_val(_hv_meta_t *meta, size_t elem_size, const void *val_ptr) {
    void *slot = _hv_addp_impl(meta, elem_size);
    memcpy(slot, val_ptr, elem_size);
}

static inline void _hv_copy_impl(_hv_meta_t *dst, const _hv_meta_t *src, size_t elem_size) {
    if (dst->m < src->n) {
        _hv_resize_impl(dst, elem_size, src->n);
    }
    dst->n = src->n;
    if (src->n > 0U && dst->a != src->a) {
        memcpy(dst->a, src->a, elem_size * src->n);
    }
}

static inline void _hv_merge_impl(_hv_meta_t *dst, const _hv_meta_t *src, size_t elem_size) {
    size_t src_n = src->n;
    if (src_n == 0U) {
        return;
    }
    bool alias = (dst == src);
    if (dst->m < dst->n + src_n) {
        _hv_resize_impl(dst, elem_size, dst->n + src_n);
    }
    const void *src_buf = alias ? dst->a : src->a;
    memcpy((char *)dst->a + dst->n * elem_size, src_buf, elem_size * src_n);
    dst->n += src_n;
}

#define hv_size(v)    ((v).meta.n)
#define hv_cap(v)     ((v).meta.m)
#define hv_clear(v)   _hv_clear_impl(&(v).meta)
#define hv_destroy(v) _hv_destroy_impl(&(v).meta)

#define hv_resize(v, new_cap) \
    _hv_resize_impl(&(v).meta, sizeof(_hv_elem_t(v)), (size_t)(new_cap))

#define hv_A(v, i) \
    (*(_hv_ptr_t(v))_hv_at_A(&(v).meta, sizeof(_hv_elem_t(v)), (size_t)(i)))

#define hv_a(v, i) \
    (*(_hv_ptr_t(v))_hv_at_a(&(v).meta, sizeof(_hv_elem_t(v)), (size_t)(i)))

#define hv_top(v) \
    (*(_hv_ptr_t(v))_hv_top_ptr(&(v).meta, sizeof(_hv_elem_t(v))))

#define hv_pop(v) \
    ((_hv_elem_t(v))(*(_hv_ptr_t(v))_hv_pop_ptr(&(v).meta, sizeof(_hv_elem_t(v)))))

#define hv_addp(v) \
    ((_hv_ptr_t(v))_hv_addp_impl(&(v).meta, sizeof(_hv_elem_t(v))))

#define hv_add(v, x) _hv_add_val(                                               \
    &(v).meta,                                                                  \
    sizeof(_hv_elem_t(v)),                                                      \
    HASTE_VAL_PTR(_hv_elem_t(v), (x))                                           \
)

#define hv_copy(vd, vs) \
    _hv_copy_impl(&(vd).meta, &(vs).meta, sizeof(*(1 ? (vd).type_guard : (vs).type_guard)))

#define hv_merge(vd, vs) \
    _hv_merge_impl(&(vd).meta, &(vs).meta, sizeof(*(1 ? (vd).type_guard : (vs).type_guard)))

#define _hv_foreach_impl(it, v, vec_ptr, idx_var, keep_var)                             \
    for (_hv_meta_t *vec_ptr = &(v).meta; vec_ptr != nullptr; vec_ptr = nullptr)        \
        for (size_t idx_var = 0U, keep_var = 1U; keep_var && idx_var < vec_ptr->n; ++idx_var) \
            if ((keep_var = 0U), false) {} else                                         \
                for (it = idx_var; !keep_var; keep_var = 1U)

#define hv_foreach(it, v) \
    _hv_foreach_impl(it, v, HASTE_SYM(_hv_ptr_), HASTE_SYM(_hv_idx_), HASTE_SYM(_hv_keep_))

#endif
