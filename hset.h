#ifndef HSET_H
#define HSET_H

/*
  Type-safe hash set built on the `_htable_*` core in `hmap.h`, with a distinct
  struct layout (`set_keys` vs `slots`) so `hset_t` and `hmap_t` never mix.
*/

#include "hmap.h"

#define hset_t(key_type)                \
    struct {                            \
        _htable_meta_t meta;            \
        struct {                        \
            key_type key;               \
        } *set_keys;                    \
    }

typedef size_t hsetiter_t;

#define _hset_slot_t(s)     HASTE_TYPEOF(*(s).set_keys)
#define _hset_key_t(s)      HASTE_TYPEOF((s).set_keys->key)
#define _hset_hash(s)       _htable_hash_for_type(_hset_key_t(s))
#define _hset_eq(s)         _htable_eq_for_type(_hset_key_t(s))
#define _hset_key_ptr(s, k) _HTABLE_KEY_TMP(_hset_key_t(s), (k))

#define hset_size(s)    ((s).meta.size)
#define hset_cap(s)     _htable_cap(&(s).meta)
#define hset_begin(s)   ((hsetiter_t)(sizeof(s) * 0U))
#define hset_end(s)     hset_cap(s)

#define hset_clear(s)   _htable_clear(&(s).meta)
#define hset_destroy(s) _htable_destroy(&(s).meta)
#define hset_resize(s, n_buckets) \
    _htable_resize(&(s).meta, sizeof(_hset_slot_t(s)), (size_t)(n_buckets), _hset_hash(s))

#define hset_get(s, k) \
    _htable_get(&(s).meta, _hset_key_ptr((s), (k)), sizeof(_hset_slot_t(s)), _hset_hash(s), _hset_eq(s))

#define hset_exists(s, k) \
    _htable_exists(&(s).meta, _hset_key_ptr((s), (k)), sizeof(_hset_slot_t(s)), _hset_hash(s), _hset_eq(s))

#define hset_add(s, k) ((void)_htable_put_slot(                                 \
    &(s).meta,                                                                  \
    _hset_key_ptr((s), (k)),                                                    \
    sizeof(_hset_key_t(s)),                                                     \
    sizeof(_hset_slot_t(s)),                                                    \
    _hset_hash(s),                                                              \
    _hset_eq(s)                                                                 \
))

#define hset_key(s, it) (((const _hset_slot_t(s) *)_htable_iter_slot_const(     \
    &(s).meta,                                                                  \
    sizeof(_hset_slot_t(s)),                                                    \
    (size_t)(it),                                                               \
    "hset hset_key on invalid iterator"                                         \
))->key)

#define hset_remove(s, it) \
    _htable_remove_at(&(s).meta, sizeof(_hset_slot_t(s)), (size_t)(it), _hset_hash(s))

#define hset_remove_key(s, k) \
    _htable_remove_key(&(s).meta, _hset_key_ptr((s), (k)), sizeof(_hset_slot_t(s)), _hset_hash(s), _hset_eq(s))

#define _hset_foreach_impl(it, s, meta_ptr, idx_var, keep_var)                          \
    for (const _htable_meta_t *meta_ptr = &(s).meta; meta_ptr != nullptr; meta_ptr = nullptr) \
        for (size_t idx_var = 0U, keep_var = 1U;                                       \
             keep_var && idx_var < _htable_cap(meta_ptr);                               \
             ++idx_var)                                                                 \
            if (!_htable_is_used(meta_ptr->used, idx_var)) {}                           \
            else if ((keep_var = 0U), false) {}                                         \
            else for (it = idx_var; !keep_var; keep_var = 1U)

#define hset_foreach(it, s) \
    _hset_foreach_impl(it, (s), HASTE_SYM(_hset_ptr_), HASTE_SYM(_hset_idx_), HASTE_SYM(_hset_keep_))

#endif
