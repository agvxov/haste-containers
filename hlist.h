#ifndef HLIST_H
#define HLIST_H

/*
  Doubly-linked list backed by hvec_t storage using 1-based node indices.
  - `0` is the null index sentinel, so `hlist_t(T) l = {};` is valid initialization.
  - Unlinked nodes are pushed onto an O(1) internal freelist (`free_head`) and
    reused on subsequent insertions.
  - Every non-loop macro is a pure expression (`hl_add` / `hl_add_front` /
    `hl_insert_before` / `hl_insert_after` evaluate to `hliter_t(l)` for the inserted node).
  - Note: iterators (`hliter_t`) are node pointers into the backing vector and
    may be invalidated across insertions if the vector reallocates.
*/

#include "hvec.h"

typedef struct {
    size_t p;
    size_t n;
} _hl_links_t;

typedef struct {
    size_t h;
    size_t t;
    size_t free_head;
    size_t n;
} _hl_meta_t;

typedef struct {
    _hl_meta_t meta;
    _hv_meta_t vec;
} _hl_raw_t;

#define hlnode_t(type) struct { _hl_links_t links; type d; }

#define hlist_t(type)                           \
    struct {                                    \
        _hl_raw_t raw;                          \
        hlnode_t(type) *node_guard;             \
    }

#define hliter_t(l)    HASTE_TYPEOF((l).node_guard)
#define _hl_node_t(l)  HASTE_TYPEOF(*(l).node_guard)
#define _hl_val_t(l)   HASTE_TYPEOF((l).node_guard->d)
#define _hl_node_sz(l) sizeof(_hl_node_t(l))
#define _hl_val_off(l) offsetof(_hl_node_t(l), d)
#define _hl_val_sz(l)  sizeof(_hl_val_t(l))

static inline void *_hl_node_ptr(void *vec_a, size_t node_size, size_t idx1) {
    return (char *)vec_a + (idx1 - 1U) * node_size;
}

static inline _hl_links_t *_hl_node_links(void *vec_a, size_t node_size, size_t idx1) {
    return (_hl_links_t *)_hl_node_ptr(vec_a, node_size, idx1);
}

static inline void _hl_clear_impl(_hl_raw_t *raw) {
    memset(&raw->meta, 0, sizeof(raw->meta));
    _hv_clear_impl(&raw->vec);
}

static inline void _hl_destroy_impl(_hl_raw_t *raw) {
    memset(&raw->meta, 0, sizeof(raw->meta));
    _hv_destroy_impl(&raw->vec);
}

static inline void *_hl_head_ptr(const _hl_raw_t *raw, size_t node_size) {
    return raw->meta.h != 0U ? _hl_node_ptr(raw->vec.a, node_size, raw->meta.h) : nullptr;
}

static inline void *_hl_tail_ptr(const _hl_raw_t *raw, size_t node_size) {
    return raw->meta.t != 0U ? _hl_node_ptr(raw->vec.a, node_size, raw->meta.t) : nullptr;
}

static inline void *_hl_step_next(void *vec_a, size_t node_size, const void *it) {
    HASTE_ASSERT(it != nullptr, "hlist hl_next on null iterator");
    size_t next_idx = ((const _hl_links_t *)it)->n;
    return next_idx != 0U ? _hl_node_ptr(vec_a, node_size, next_idx) : nullptr;
}

static inline void *_hl_step_prev(void *vec_a, size_t node_size, const void *it) {
    HASTE_ASSERT(it != nullptr, "hlist hl_prev on null iterator");
    size_t prev_idx = ((const _hl_links_t *)it)->p;
    return prev_idx != 0U ? _hl_node_ptr(vec_a, node_size, prev_idx) : nullptr;
}

static inline void *_hl_check_nonnull(void *it, const char *msg) {
    HASTE_ASSERT(it != nullptr, msg);
    return it;
}

static inline void *_hl_front_val_ptr(_hl_raw_t *raw, size_t node_size, size_t data_offset) {
    HASTE_ASSERT(raw->meta.h != 0U, "hlist hl_front on empty list");
    return (char *)_hl_node_ptr(raw->vec.a, node_size, raw->meta.h) + data_offset;
}

static inline void *_hl_top_val_ptr(_hl_raw_t *raw, size_t node_size, size_t data_offset) {
    HASTE_ASSERT(raw->meta.t != 0U, "hlist hl_top on empty list");
    return (char *)_hl_node_ptr(raw->vec.a, node_size, raw->meta.t) + data_offset;
}

static inline size_t _hl_alloc_slot(
    _hl_raw_t *raw,
    size_t node_size,
    size_t data_offset,
    size_t data_size,
    const void *val_ptr
) {
    size_t slot = 0U;
    if (raw->meta.free_head != 0U) {
        slot = raw->meta.free_head;
        raw->meta.free_head = _hl_node_links(raw->vec.a, node_size, slot)->n;
    } else {
        if (raw->vec.n == raw->vec.m) {
            raw->vec.a = _hv_grow_one(&raw->vec.m, raw->vec.a, node_size);
        }
        slot = ++raw->vec.n;
    }
    char *node_bytes = (char *)_hl_node_ptr(raw->vec.a, node_size, slot);
    memcpy(node_bytes + data_offset, val_ptr, data_size);
    return slot;
}

static inline void *_hl_splice_back(
    _hl_raw_t *raw,
    size_t node_size,
    size_t data_offset,
    size_t data_size,
    const void *val_ptr
) {
    size_t slot = _hl_alloc_slot(raw, node_size, data_offset, data_size, val_ptr);
    _hl_links_t *links = _hl_node_links(raw->vec.a, node_size, slot);
    links->p = raw->meta.t;
    links->n = 0U;
    if (raw->meta.t != 0U) {
        _hl_node_links(raw->vec.a, node_size, raw->meta.t)->n = slot;
    } else {
        raw->meta.h = slot;
    }
    raw->meta.t = slot;
    ++raw->meta.n;
    return links;
}

static inline void *_hl_splice_front(
    _hl_raw_t *raw,
    size_t node_size,
    size_t data_offset,
    size_t data_size,
    const void *val_ptr
) {
    size_t slot = _hl_alloc_slot(raw, node_size, data_offset, data_size, val_ptr);
    _hl_links_t *links = _hl_node_links(raw->vec.a, node_size, slot);
    links->p = 0U;
    links->n = raw->meta.h;
    if (raw->meta.h != 0U) {
        _hl_node_links(raw->vec.a, node_size, raw->meta.h)->p = slot;
    } else {
        raw->meta.t = slot;
    }
    raw->meta.h = slot;
    ++raw->meta.n;
    return links;
}

static inline void *_hl_splice_before(
    _hl_raw_t *raw,
    size_t node_size,
    size_t data_offset,
    size_t data_size,
    const void *pos_ptr,
    const void *val_ptr
) {
    if (pos_ptr == nullptr) {
        return _hl_splice_back(raw, node_size, data_offset, data_size, val_ptr);
    }
    /* Capture 1-based indices BEFORE `_hl_alloc_slot` may reallocate `raw->vec.a` */
    size_t pos_idx = (size_t)(((const char *)pos_ptr - (const char *)raw->vec.a) / node_size) + 1U;
    size_t prev_idx = ((const _hl_links_t *)pos_ptr)->p;

    size_t slot = _hl_alloc_slot(raw, node_size, data_offset, data_size, val_ptr);
    _hl_links_t *links = _hl_node_links(raw->vec.a, node_size, slot);
    links->p = prev_idx;
    links->n = pos_idx;
    if (prev_idx != 0U) {
        _hl_node_links(raw->vec.a, node_size, prev_idx)->n = slot;
    } else {
        raw->meta.h = slot;
    }
    _hl_node_links(raw->vec.a, node_size, pos_idx)->p = slot;
    ++raw->meta.n;
    return links;
}

static inline void *_hl_splice_after(
    _hl_raw_t *raw,
    size_t node_size,
    size_t data_offset,
    size_t data_size,
    const void *pos_ptr,
    const void *val_ptr
) {
    if (pos_ptr == nullptr) {
        return _hl_splice_front(raw, node_size, data_offset, data_size, val_ptr);
    }
    /* Capture 1-based indices BEFORE `_hl_alloc_slot` may reallocate `raw->vec.a` */
    size_t pos_idx = (size_t)(((const char *)pos_ptr - (const char *)raw->vec.a) / node_size) + 1U;
    size_t next_idx = ((const _hl_links_t *)pos_ptr)->n;

    size_t slot = _hl_alloc_slot(raw, node_size, data_offset, data_size, val_ptr);
    _hl_links_t *links = _hl_node_links(raw->vec.a, node_size, slot);
    links->p = pos_idx;
    links->n = next_idx;
    if (next_idx != 0U) {
        _hl_node_links(raw->vec.a, node_size, next_idx)->p = slot;
    } else {
        raw->meta.t = slot;
    }
    _hl_node_links(raw->vec.a, node_size, pos_idx)->n = slot;
    ++raw->meta.n;
    return links;
}

static inline size_t _hl_unlink_idx(_hl_raw_t *raw, size_t node_size, size_t idx) {
    _hl_links_t *links = _hl_node_links(raw->vec.a, node_size, idx);
    size_t prev_idx = links->p;
    size_t next_idx = links->n;

    if (prev_idx != 0U) {
        _hl_node_links(raw->vec.a, node_size, prev_idx)->n = next_idx;
    } else {
        raw->meta.h = next_idx;
    }

    if (next_idx != 0U) {
        _hl_node_links(raw->vec.a, node_size, next_idx)->p = prev_idx;
    } else {
        raw->meta.t = prev_idx;
    }

    links->p = 0U;
    links->n = raw->meta.free_head;
    raw->meta.free_head = idx;
    --raw->meta.n;
    return idx;
}

static inline void _hl_remove_ptr(_hl_raw_t *raw, size_t node_size, const void *it) {
    HASTE_ASSERT(it != nullptr, "hlist hl_remove on null iterator");
    HASTE_ASSERT(raw->meta.n > 0U, "hlist hl_remove on empty list");
    size_t idx = (size_t)(((const char *)it - (const char *)raw->vec.a) / node_size) + 1U;
    (void)_hl_unlink_idx(raw, node_size, idx);
}

static inline void *_hl_pop_back_ptr(_hl_raw_t *raw, size_t node_size, size_t data_offset) {
    HASTE_ASSERT(raw->meta.t != 0U, "hlist hl_pop on empty list");
    size_t idx = _hl_unlink_idx(raw, node_size, raw->meta.t);
    return (char *)_hl_node_ptr(raw->vec.a, node_size, idx) + data_offset;
}

static inline void *_hl_pop_front_ptr(_hl_raw_t *raw, size_t node_size, size_t data_offset) {
    HASTE_ASSERT(raw->meta.h != 0U, "hlist hl_pop_front on empty list");
    size_t idx = _hl_unlink_idx(raw, node_size, raw->meta.h);
    return (char *)_hl_node_ptr(raw->vec.a, node_size, idx) + data_offset;
}

#define hl_size(l)      ((l).raw.meta.n)
#define hl_cap(l)       ((l).raw.vec.m)
#define hl_resize(l, s) _hv_resize_impl(&(l).raw.vec, _hl_node_sz(l), (size_t)(s))
#define hl_clear(l)     _hl_clear_impl(&(l).raw)
#define hl_destroy(l)   _hl_destroy_impl(&(l).raw)

#define hl_head(l)  ((hliter_t(l))_hl_head_ptr(&(l).raw, _hl_node_sz(l)))
#define hl_tail(l)  ((hliter_t(l))_hl_tail_ptr(&(l).raw, _hl_node_sz(l)))
#define hl_begin(l) hl_head(l)
#define hl_end(l)   ((hliter_t(l))nullptr)

#define hl_next(l, it) ((hliter_t(l))_hl_step_next((l).raw.vec.a, _hl_node_sz(l), (hliter_t(l))(it)))
#define hl_prev(l, it) ((hliter_t(l))_hl_step_prev((l).raw.vec.a, _hl_node_sz(l), (hliter_t(l))(it)))

#define hl_val(it) (((HASTE_TYPEOF(it))_hl_check_nonnull((it), "hlist hl_val on null iterator"))->d)
#define hl_d(it)   hl_val(it)

#define hl_front(l) (*(_hl_val_t(l) *)_hl_front_val_ptr(&(l).raw, _hl_node_sz(l), _hl_val_off(l)))
#define hl_top(l)   (*(_hl_val_t(l) *)_hl_top_val_ptr(&(l).raw, _hl_node_sz(l), _hl_val_off(l)))

#define hl_add(l, x) ((hliter_t(l))_hl_splice_back(                             \
    &(l).raw,                                                                   \
    _hl_node_sz(l),                                                             \
    _hl_val_off(l),                                                             \
    _hl_val_sz(l),                                                              \
    HASTE_VAL_PTR(_hl_val_t(l), (x))                                            \
))

#define hl_add_front(l, x) ((hliter_t(l))_hl_splice_front(                      \
    &(l).raw,                                                                   \
    _hl_node_sz(l),                                                             \
    _hl_val_off(l),                                                             \
    _hl_val_sz(l),                                                              \
    HASTE_VAL_PTR(_hl_val_t(l), (x))                                            \
))

#define hl_insert_before(l, pos, x) ((hliter_t(l))_hl_splice_before(            \
    &(l).raw,                                                                   \
    _hl_node_sz(l),                                                             \
    _hl_val_off(l),                                                             \
    _hl_val_sz(l),                                                              \
    (hliter_t(l))(pos),                                                         \
    HASTE_VAL_PTR(_hl_val_t(l), (x))                                            \
))

#define hl_insert_after(l, pos, x) ((hliter_t(l))_hl_splice_after(              \
    &(l).raw,                                                                   \
    _hl_node_sz(l),                                                             \
    _hl_val_off(l),                                                             \
    _hl_val_sz(l),                                                              \
    (hliter_t(l))(pos),                                                         \
    HASTE_VAL_PTR(_hl_val_t(l), (x))                                            \
))

#define hl_remove(l, it) \
    _hl_remove_ptr(&(l).raw, _hl_node_sz(l), (hliter_t(l))(it))

#define hl_pop(l) \
    ((_hl_val_t(l))(*(_hl_val_t(l) *)_hl_pop_back_ptr(&(l).raw, _hl_node_sz(l), _hl_val_off(l))))

#define hl_pop_front(l) \
    ((_hl_val_t(l))(*(_hl_val_t(l) *)_hl_pop_front_ptr(&(l).raw, _hl_node_sz(l), _hl_val_off(l))))

/* Pre-fetches next 1-based index and caches `&l` so `l` evaluates once and `hl_remove(l, it)` is safe */
#define _hl_foreach_impl(it, l, list_ptr, cur_var, next_var, keep_var)                  \
    for (HASTE_AUTO_PTR list_ptr = &(l); list_ptr != nullptr; list_ptr = nullptr)       \
        for (size_t cur_var = list_ptr->raw.meta.h, next_var = 0U, keep_var = 1U;       \
             keep_var && cur_var != 0U &&                                               \
             ((next_var = _hl_node_links(list_ptr->raw.vec.a, sizeof(*list_ptr->node_guard), cur_var)->n), 1); \
             cur_var = next_var)                                                        \
            if ((keep_var = 0U), false) {} else                                         \
                for (it = (HASTE_TYPEOF(list_ptr->node_guard))_hl_node_ptr(list_ptr->raw.vec.a, sizeof(*list_ptr->node_guard), cur_var); \
                     !keep_var;                                                         \
                     keep_var = 1U)

#define hl_foreach(it, l) \
    _hl_foreach_impl(it, l, HASTE_SYM(_hl_ptr_), HASTE_SYM(_hl_cur_), HASTE_SYM(_hl_nxt_), HASTE_SYM(_hl_keep_))

#endif
