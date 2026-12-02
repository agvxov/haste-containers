#ifndef HMAP_H
#define HMAP_H

/*
  Open-addressing hash table core (linear probing + backward-shift deletion)
  powering both `hmap_t(K, V)` and `hset_t(K)` (see `hset.h`).
  - Zero-initialized (`hmap_t(const char *, int) m = {};`).
  - Supports common primitive key types: signed/unsigned 8/16/32/64-bit integers,
    `bool`, `float`, `double`, `char *`, `const char *`, `void *`, `const void *`.
*/

#include "hcommon.h"

typedef struct {
    size_t bits;
    size_t size;
    uint32_t *used;
    char *payloads;
} _htable_meta_t;

typedef uint32_t (*_htable_hash_fn)(const void *key_ptr);
typedef bool     (*_htable_eq_fn)(const void *key_a_ptr, const void *key_b_ptr);

#ifndef hm_max_load_factor
# define hm_max_load_factor(cap) (((cap) >> 1U) + ((cap) >> 2U)) /* 75% */
#endif

/*************************
 * Common hash functions *
 *************************/
static inline size_t _htable_h2b(uint32_t hash, size_t bits) {
    return (size_t)((uint32_t)(hash * 2654435769U) >> (32U - bits));
}

/* MurmurHash3 32-bit finalizer */
static inline uint32_t _htable_fmix32(uint32_t x) {
    x ^= x >> 16U;
    x *= 0x85ebca6bU;
    x ^= x >> 13U;
    x *= 0xc2b2ae35U;
    x ^= x >> 16U;
    return x;
}

/* SplitMix64 finalizer folded to 32 bits */
static inline uint32_t _htable_splitmix64(uint64_t x) {
    x ^= x >> 30U;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27U;
    x *= 0x94d049bb133111ebULL;
    x ^= x >> 31U;
    return (uint32_t)(x ^ (x >> 32U));
}

/* FNV-1a 32-bit string hash */
static inline uint32_t _htable_fnv1a32(const char *s) {
    HASTE_ASSERT(s != nullptr, "hmap/hset null string key");
    uint32_t h = 2166136261U;
    for (const unsigned char *p = (const unsigned char *)s; *p != 0U; ++p) {
        h ^= (uint32_t)(*p);
        h *= 16777619U;
    }
    return _htable_fmix32(h);
}

static inline uint32_t _ht_hash_u8(const void *p)  { uint8_t v;  memcpy(&v, p, sizeof(v)); return _htable_fmix32((uint32_t)v); }
static inline uint32_t _ht_hash_u16(const void *p) { uint16_t v; memcpy(&v, p, sizeof(v)); return _htable_fmix32((uint32_t)v); }
static inline uint32_t _ht_hash_u32(const void *p) { uint32_t v; memcpy(&v, p, sizeof(v)); return _htable_fmix32(v); }
static inline uint32_t _ht_hash_u64(const void *p) { uint64_t v; memcpy(&v, p, sizeof(v)); return _htable_splitmix64(v); }

static inline uint32_t _ht_hash_f32(const void *p) {
    float f;
    memcpy(&f, p, sizeof(f));
    if (f == 0.0f) {
        f = 0.0f; /* normalize -0.0f and +0.0f */
    }
    uint32_t bits;
    memcpy(&bits, &f, sizeof(bits));
    return _htable_fmix32(bits);
}

static inline uint32_t _ht_hash_f64(const void *p) {
    double d;
    memcpy(&d, p, sizeof(d));
    if (d == 0.0) {
        d = 0.0; /* normalize -0.0 and +0.0 */
    }
    uint64_t bits;
    memcpy(&bits, &d, sizeof(bits));
    return _htable_splitmix64(bits);
}

static inline uint32_t _ht_hash_str(const void *p) {
    const char *s;
    memcpy(&s, p, sizeof(s));
    return _htable_fnv1a32(s);
}

static inline uint32_t _ht_hash_ptr(const void *p) {
    uintptr_t v;
    memcpy(&v, p, sizeof(v));
    return _htable_splitmix64((uint64_t)v);
}

static inline bool _ht_eq_b1(const void *a, const void *b) { return memcmp(a, b, 1U) == 0; }
static inline bool _ht_eq_b2(const void *a, const void *b) { return memcmp(a, b, 2U) == 0; }
static inline bool _ht_eq_b4(const void *a, const void *b) { return memcmp(a, b, 4U) == 0; }
static inline bool _ht_eq_b8(const void *a, const void *b) { return memcmp(a, b, 8U) == 0; }

static inline bool _ht_eq_f32(const void *a, const void *b) {
    float x, y;
    memcpy(&x, a, sizeof(x));
    memcpy(&y, b, sizeof(y));
    return x == y;
}

static inline bool _ht_eq_f64(const void *a, const void *b) {
    double x, y;
    memcpy(&x, a, sizeof(x));
    memcpy(&y, b, sizeof(y));
    return x == y;
}

static inline bool _ht_eq_str(const void *a, const void *b) {
    const char *sa;
    const char *sb;
    memcpy(&sa, a, sizeof(sa));
    memcpy(&sb, b, sizeof(sb));
    HASTE_ASSERT(sa != nullptr && sb != nullptr, "hmap/hset null string key");
    return strcmp(sa, sb) == 0;
}

static inline bool _ht_eq_ptr(const void *a, const void *b) {
    return memcmp(a, b, sizeof(void *)) == 0;
}

#ifndef __cplusplus
# define _htable_hash_for_type(key_type) _Generic((key_type){0}, \
    bool:               _ht_hash_u8,  \
    char:               _ht_hash_u8,  \
    signed char:        _ht_hash_u8,  \
    unsigned char:      _ht_hash_u8,  \
    short:              _ht_hash_u16, \
    unsigned short:     _ht_hash_u16, \
    int:                _ht_hash_u32, \
    unsigned int:       _ht_hash_u32, \
    long:               (sizeof(long) == 8U ? _ht_hash_u64 : _ht_hash_u32), \
    unsigned long:      (sizeof(unsigned long) == 8U ? _ht_hash_u64 : _ht_hash_u32), \
    long long:          _ht_hash_u64, \
    unsigned long long: _ht_hash_u64, \
    float:              _ht_hash_f32, \
    double:             _ht_hash_f64, \
    char *:             _ht_hash_str, \
    const char *:       _ht_hash_str, \
    void *:             _ht_hash_ptr, \
    const void *:       _ht_hash_ptr  \
)

# define _htable_eq_for_type(key_type) _Generic((key_type){0}, \
    bool:               _ht_eq_b1,  \
    char:               _ht_eq_b1,  \
    signed char:        _ht_eq_b1,  \
    unsigned char:      _ht_eq_b1,  \
    short:              _ht_eq_b2,  \
    unsigned short:     _ht_eq_b2,  \
    int:                _ht_eq_b4,  \
    unsigned int:       _ht_eq_b4,  \
    long:               (sizeof(long) == 8U ? _ht_eq_b8 : _ht_eq_b4), \
    unsigned long:      (sizeof(unsigned long) == 8U ? _ht_eq_b8 : _ht_eq_b4), \
    long long:          _ht_eq_b8,  \
    unsigned long long: _ht_eq_b8,  \
    float:              _ht_eq_f32, \
    double:             _ht_eq_f64, \
    char *:             _ht_eq_str, \
    const char *:       _ht_eq_str, \
    void *:             _ht_eq_ptr, \
    const void *:       _ht_eq_ptr  \
)
#else
template <typename RawKeyT>
static inline _htable_hash_fn _htable_hash_cpp() {
    using K = std::remove_cv_t<RawKeyT>;
    if constexpr (std::is_same_v<K, char *> || std::is_same_v<K, const char *>) {
        return _ht_hash_str;
    } else if constexpr (std::is_pointer_v<K>) {
        return _ht_hash_ptr;
    } else if constexpr (std::is_same_v<K, float>) {
        return _ht_hash_f32;
    } else if constexpr (std::is_same_v<K, double>) {
        return _ht_hash_f64;
    } else if constexpr (std::is_integral_v<K> && sizeof(K) == 1U) {
        return _ht_hash_u8;
    } else if constexpr (std::is_integral_v<K> && sizeof(K) == 2U) {
        return _ht_hash_u16;
    } else if constexpr (std::is_integral_v<K> && sizeof(K) == 4U) {
        return _ht_hash_u32;
    } else if constexpr (std::is_integral_v<K> && sizeof(K) == 8U) {
        return _ht_hash_u64;
    } else {
        static_assert(!sizeof(K), "Unsupported key type for hmap_t / hset_t");
    }
}

template <typename RawKeyT>
static inline _htable_eq_fn _htable_eq_cpp() {
    using K = std::remove_cv_t<RawKeyT>;
    if constexpr (std::is_same_v<K, char *> || std::is_same_v<K, const char *>) {
        return _ht_eq_str;
    } else if constexpr (std::is_pointer_v<K>) {
        return _ht_eq_ptr;
    } else if constexpr (std::is_same_v<K, float>) {
        return _ht_eq_f32;
    } else if constexpr (std::is_same_v<K, double>) {
        return _ht_eq_f64;
    } else if constexpr (std::is_integral_v<K> && sizeof(K) == 1U) {
        return _ht_eq_b1;
    } else if constexpr (std::is_integral_v<K> && sizeof(K) == 2U) {
        return _ht_eq_b2;
    } else if constexpr (std::is_integral_v<K> && sizeof(K) == 4U) {
        return _ht_eq_b4;
    } else if constexpr (std::is_integral_v<K> && sizeof(K) == 8U) {
        return _ht_eq_b8;
    } else {
        static_assert(!sizeof(K), "Unsupported key type for hmap_t / hset_t");
    }
}

# define _htable_hash_for_type(key_type) _htable_hash_cpp<key_type>()
# define _htable_eq_for_type(key_type)   _htable_eq_cpp<key_type>()
#endif

#define _HTABLE_KEY_TMP(key_type, k) HASTE_VAL_PTR(key_type, (k))

/****************************
 * Implementation internals *
 ****************************/
static inline bool _htable_is_used(const uint32_t *used, size_t i) {
    return used != nullptr && ((used[i >> 5U] >> (i & 31U)) & 1U) != 0U;
}

static inline void _htable_set_used(uint32_t *used, size_t i) {
    used[i >> 5U] |= (uint32_t)1U << (i & 31U);
}

static inline void _htable_set_unused(uint32_t *used, size_t i) {
    used[i >> 5U] &= ~((uint32_t)1U << (i & 31U));
}

static inline size_t _htable_used_words(size_t n_buckets) {
    return n_buckets <= 32U ? 1U : (n_buckets >> 5U);
}

static inline size_t _htable_cap(const _htable_meta_t *meta) {
    return meta->payloads != nullptr ? ((size_t)1U << meta->bits) : 0U;
}

static inline void _htable_destroy(_htable_meta_t *meta) {
    free(meta->used);
    free(meta->payloads);
    meta->used = nullptr;
    meta->payloads = nullptr;
    meta->bits = 0U;
    meta->size = 0U;
}

static inline void _htable_clear(_htable_meta_t *meta) {
    if (meta->used != nullptr) {
        size_t n_buckets = _htable_cap(meta);
        memset(meta->used, 0, _htable_used_words(n_buckets) * sizeof(uint32_t));
        meta->size = 0U;
    }
}

static inline void _htable_resize(
    _htable_meta_t *meta,
    size_t payload_size,
    size_t requested_buckets,
    _htable_hash_fn hash_fn
) {
    size_t new_cap = _haste_roundup_pow2(requested_buckets < 4U ? 4U : requested_buckets);
    while (meta->size > hm_max_load_factor(new_cap)) {
        new_cap <<= 1U;
    }

    size_t new_bits = 0U;
    for (size_t tmp = new_cap; tmp > 1U; tmp >>= 1U) {
        ++new_bits;
    }

    size_t old_cap = _htable_cap(meta);
    if (new_cap == old_cap && meta->payloads != nullptr) {
        return;
    }

    uint32_t *new_used = (uint32_t *)_haste_xcalloc(_htable_used_words(new_cap), sizeof(uint32_t));
    char *new_payloads = (char *)_haste_xmalloc(payload_size * new_cap);
    size_t new_mask = new_cap - 1U;

    for (size_t j = 0U; j < old_cap; ++j) {
        if (!_htable_is_used(meta->used, j)) {
            continue;
        }
        const char *src = meta->payloads + j * payload_size;
        size_t slot = _htable_h2b(hash_fn(src), new_bits);
        while (_htable_is_used(new_used, slot)) {
            slot = (slot + 1U) & new_mask;
        }
        memcpy(new_payloads + slot * payload_size, src, payload_size);
        _htable_set_used(new_used, slot);
    }

    free(meta->used);
    free(meta->payloads);
    meta->used = new_used;
    meta->payloads = new_payloads;
    meta->bits = new_bits;
}

static inline size_t _htable_get(
    const _htable_meta_t *meta,
    const void *key_ptr,
    size_t payload_size,
    _htable_hash_fn hash_fn,
    _htable_eq_fn eq_fn
) {
    if (meta->payloads == nullptr) {
        return 0U;
    }
    size_t n_buckets = _htable_cap(meta);
    size_t mask = n_buckets - 1U;
    size_t start = _htable_h2b(hash_fn(key_ptr), meta->bits);
    size_t i = start;

    while (_htable_is_used(meta->used, i)) {
        if (eq_fn(meta->payloads + i * payload_size, key_ptr)) {
            return i;
        }
        i = (i + 1U) & mask;
        if (i == start) {
            return n_buckets;
        }
    }
    return n_buckets;
}

static inline void *_htable_put_slot(
    _htable_meta_t *meta,
    const void *key_ptr,
    size_t key_size,
    size_t payload_size,
    _htable_hash_fn hash_fn,
    _htable_eq_fn eq_fn
) {
    size_t n_buckets = _htable_cap(meta);
    if (n_buckets == 0U || meta->size >= hm_max_load_factor(n_buckets)) {
        size_t target = n_buckets == 0U ? 4U : (n_buckets << 1U);
        _htable_resize(meta, payload_size, target, hash_fn);
        n_buckets = _htable_cap(meta);
    }

    size_t mask = n_buckets - 1U;
    size_t i = _htable_h2b(hash_fn(key_ptr), meta->bits);
    while (_htable_is_used(meta->used, i)) {
        if (eq_fn(meta->payloads + i * payload_size, key_ptr)) {
            return meta->payloads + i * payload_size;
        }
        i = (i + 1U) & mask;
    }

    char *dst = meta->payloads + i * payload_size;
    memset(dst, 0, payload_size);
    memcpy(dst, key_ptr, key_size);
    _htable_set_used(meta->used, i);
    ++meta->size;
    return dst;
}

static inline void _htable_remove_at(
    _htable_meta_t *meta,
    size_t payload_size,
    size_t i,
    _htable_hash_fn hash_fn
) {
    size_t n_buckets = _htable_cap(meta);
    HASTE_ASSERT(meta->payloads != nullptr && i < n_buckets, "hmap/hset remove out of bounds");
    HASTE_ASSERT(_htable_is_used(meta->used, i), "hmap/hset remove on unused iterator");

    size_t mask = n_buckets - 1U;
    size_t j = i;
    while (true) {
        j = (j + 1U) & mask;
        if (j == i || !_htable_is_used(meta->used, j)) {
            break;
        }
        size_t k = _htable_h2b(hash_fn(meta->payloads + j * payload_size), meta->bits);
        if ((j > i && (k <= i || k > j)) || (j < i && (k <= i && k > j))) {
            memcpy(meta->payloads + i * payload_size, meta->payloads + j * payload_size, payload_size);
            i = j;
        }
    }
    _htable_set_unused(meta->used, i);
    --meta->size;
}

static inline bool _htable_remove_key(
    _htable_meta_t *meta,
    const void *key_ptr,
    size_t payload_size,
    _htable_hash_fn hash_fn,
    _htable_eq_fn eq_fn
) {
    size_t it = _htable_get(meta, key_ptr, payload_size, hash_fn, eq_fn);
    if (it == _htable_cap(meta)) {
        return false;
    }
    _htable_remove_at(meta, payload_size, it, hash_fn);
    return true;
}

static inline bool _htable_exists(
    const _htable_meta_t *meta,
    const void *key_ptr,
    size_t payload_size,
    _htable_hash_fn hash_fn,
    _htable_eq_fn eq_fn
) {
    return _htable_get(meta, key_ptr, payload_size, hash_fn, eq_fn) != _htable_cap(meta);
}

static inline void *_htable_iter_slot(
    _htable_meta_t *meta,
    size_t payload_size,
    size_t it,
    const char *msg
) {
    HASTE_ASSERT(it < _htable_cap(meta) && _htable_is_used(meta->used, it), msg);
    return meta->payloads + it * payload_size;
}

static inline const void *_htable_iter_slot_const(
    const _htable_meta_t *meta,
    size_t payload_size,
    size_t it,
    const char *msg
) {
    HASTE_ASSERT(it < _htable_cap(meta) && _htable_is_used(meta->used, it), msg);
    return meta->payloads + it * payload_size;
}

static inline void *_htable_add_kv(
    _htable_meta_t *meta,
    const void *key_ptr,
    size_t key_size,
    const void *val_ptr,
    size_t val_offset,
    size_t val_size,
    size_t payload_size,
    _htable_hash_fn hash_fn,
    _htable_eq_fn eq_fn
) {
    char *slot = (char *)_htable_put_slot(meta, key_ptr, key_size, payload_size, hash_fn, eq_fn);
    memcpy(slot + val_offset, val_ptr, val_size);
    return slot;
}

static inline void *_htable_require_val_slot(
    _htable_meta_t *meta,
    const void *key_ptr,
    size_t payload_size,
    _htable_hash_fn hash_fn,
    _htable_eq_fn eq_fn
) {
    size_t it = _htable_get(meta, key_ptr, payload_size, hash_fn, eq_fn);
    HASTE_ASSERT(it < _htable_cap(meta), "hmap hm_A key does not exist");
    return meta->payloads + it * payload_size;
}

/**************************
 * Public hmap_t API      *
 **************************/
#define hmap_t(key_type, value_type)        \
    struct {                                \
        _htable_meta_t meta;                \
        struct {                            \
            key_type key;                   \
            value_type val;                 \
        } *slots;                           \
    }

typedef size_t hmiter_t;

#define _hm_slot_t(h)     HASTE_TYPEOF(*(h).slots)
#define _hm_key_t(h)      HASTE_TYPEOF((h).slots->key)
#define _hm_val_t(h)      HASTE_TYPEOF((h).slots->val)
#define _hm_hash(h)       _htable_hash_for_type(_hm_key_t(h))
#define _hm_eq(h)         _htable_eq_for_type(_hm_key_t(h))
#define _hm_key_ptr(h, k) _HTABLE_KEY_TMP(_hm_key_t(h), (k))
#define _hm_val_ptr(h, v) HASTE_VAL_PTR(_hm_val_t(h), (v))

#define hm_size(h)    ((h).meta.size)
#define hm_cap(h)     _htable_cap(&(h).meta)
#define hm_begin(h)   ((hmiter_t)(sizeof(h) * 0U))
#define hm_end(h)     hm_cap(h)

#define hm_clear(h)   _htable_clear(&(h).meta)
#define hm_destroy(h) _htable_destroy(&(h).meta)
#define hm_resize(h, n_buckets) \
    _htable_resize(&(h).meta, sizeof(_hm_slot_t(h)), (size_t)(n_buckets), _hm_hash(h))

#define hm_get(h, k) \
    _htable_get(&(h).meta, _hm_key_ptr((h), (k)), sizeof(_hm_slot_t(h)), _hm_hash(h), _hm_eq(h))

#define hm_exists(h, k) \
    _htable_exists(&(h).meta, _hm_key_ptr((h), (k)), sizeof(_hm_slot_t(h)), _hm_hash(h), _hm_eq(h))

#define hm_a(h, k) ((_hm_slot_t(h) *)_htable_put_slot(                          \
    &(h).meta,                                                                  \
    _hm_key_ptr((h), (k)),                                                      \
    sizeof(_hm_key_t(h)),                                                       \
    sizeof(_hm_slot_t(h)),                                                      \
    _hm_hash(h),                                                                \
    _hm_eq(h)                                                                   \
))->val

#define hm_A(h, k) ((_hm_slot_t(h) *)_htable_require_val_slot(                  \
    &(h).meta,                                                                  \
    _hm_key_ptr((h), (k)),                                                      \
    sizeof(_hm_slot_t(h)),                                                      \
    _hm_hash(h),                                                                \
    _hm_eq(h)                                                                   \
))->val

#define hm_add(h, k, v) ((void)_htable_add_kv(                                  \
    &(h).meta,                                                                  \
    _hm_key_ptr((h), (k)),                                                      \
    sizeof(_hm_key_t(h)),                                                       \
    _hm_val_ptr((h), (v)),                                                      \
    offsetof(_hm_slot_t(h), val),                                               \
    sizeof(_hm_val_t(h)),                                                       \
    sizeof(_hm_slot_t(h)),                                                      \
    _hm_hash(h),                                                                \
    _hm_eq(h)                                                                   \
))

#define hm_key(h, it) (((const _hm_slot_t(h) *)_htable_iter_slot_const(         \
    &(h).meta,                                                                  \
    sizeof(_hm_slot_t(h)),                                                      \
    (size_t)(it),                                                               \
    "hmap hm_key on invalid iterator"                                           \
))->key)

#define hm_val(h, it) (((_hm_slot_t(h) *)_htable_iter_slot(                     \
    &(h).meta,                                                                  \
    sizeof(_hm_slot_t(h)),                                                      \
    (size_t)(it),                                                               \
    "hmap hm_val on invalid iterator"                                           \
))->val)

#define hm_remove(h, it) \
    _htable_remove_at(&(h).meta, sizeof(_hm_slot_t(h)), (size_t)(it), _hm_hash(h))

#define hm_remove_key(h, k) \
    _htable_remove_key(&(h).meta, _hm_key_ptr((h), (k)), sizeof(_hm_slot_t(h)), _hm_hash(h), _hm_eq(h))

#define _hm_foreach_impl(it, h, meta_ptr, idx_var, keep_var)                            \
    for (const _htable_meta_t *meta_ptr = &(h).meta; meta_ptr != nullptr; meta_ptr = nullptr) \
        for (size_t idx_var = 0U, keep_var = 1U;                                       \
             keep_var && idx_var < _htable_cap(meta_ptr);                               \
             ++idx_var)                                                                 \
            if (!_htable_is_used(meta_ptr->used, idx_var)) {}                           \
            else if ((keep_var = 0U), false) {}                                         \
            else for (it = idx_var; !keep_var; keep_var = 1U)

#define hm_foreach(it, h) \
    _hm_foreach_impl(it, (h), HASTE_SYM(_hm_ptr_), HASTE_SYM(_hm_idx_), HASTE_SYM(_hm_keep_))

#endif
