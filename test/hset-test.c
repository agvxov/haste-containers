#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>

#include "hset.h"

static inline uint32_t next_rng(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13U;
    x ^= x >> 17U;
    x ^= x << 5U;
    return (*state = x);
}

// --- @ATOMIC-TEST

Test(hset, zero_init) {
    hset_t(int32_t) s = {};
    cr_assert_eq(hset_size(s), 0);
    cr_assert_eq(hset_cap(s), 0);
    cr_assert_eq(hset_begin(s), hset_end(s));
}

Test(hset, destroy_empty) {
    hset_t(int32_t) s = {};
    hset_destroy(s);
    cr_assert_eq(hset_size(s), 0);
    cr_assert_eq(hset_cap(s), 0);
}

Test(hset, clear_empty) {
    hset_t(int32_t) s = {};
    hset_clear(s);
    cr_assert_eq(hset_size(s), 0);
    cr_assert_eq(hset_cap(s), 0);
}

Test(hset, clear_populated) {
    hset_t(int32_t) s = {};
    hset_add(s, 1);
    hset_add(s, 2);
    size_t cap = hset_cap(s);
    hset_clear(s);
    cr_assert_eq(hset_size(s), 0);
    cr_assert_eq(hset_cap(s), cap);
    cr_assert_not(hset_exists(s, 1));
    hset_destroy(s);
}

Test(hset, add_single) {
    hset_t(int32_t) s = {};
    hset_add(s, 42);
    cr_assert_eq(hset_size(s), 1);
    cr_assert(hset_exists(s, 42));
    hset_destroy(s);
}

Test(hset, add_duplicate_preserves_size) {
    hset_t(int32_t) s = {};
    hset_add(s, 42);
    hset_add(s, 42);
    cr_assert_eq(hset_size(s), 1);
    hset_destroy(s);
}

Test(hset, get_missing_on_empty) {
    hset_t(int32_t) s = {};
    cr_assert_eq(hset_get(s, 10), hset_end(s));
}

Test(hset, get_existing_and_missing) {
    hset_t(int32_t) s = {};
    hset_add(s, 15);
    hsetiter_t it = hset_get(s, 15);
    cr_assert_neq(it, hset_end(s));
    cr_assert_eq(hset_key(s, it), 15);
    cr_assert_eq(hset_get(s, 99), hset_end(s));
    hset_destroy(s);
}

Test(hset, exists_true_and_false) {
    hset_t(int32_t) s = {};
    hset_add(s, 7);
    cr_assert(hset_exists(s, 7));
    cr_assert_not(hset_exists(s, 8));
    hset_destroy(s);
}

Test(hset, remove_by_iter) {
    hset_t(int32_t) s = {};
    hset_add(s, 10);
    hset_add(s, 20);
    hset_remove(s, hset_get(s, 10));
    cr_assert_eq(hset_size(s), 1);
    cr_assert_not(hset_exists(s, 10));
    cr_assert(hset_exists(s, 20));
    hset_destroy(s);
}

Test(hset, remove_key_existing) {
    hset_t(int32_t) s = {};
    hset_add(s, 10);
    cr_assert(hset_remove_key(s, 10));
    cr_assert_eq(hset_size(s), 0);
    cr_assert_not(hset_exists(s, 10));
    hset_destroy(s);
}

Test(hset, remove_key_missing) {
    hset_t(int32_t) s = {};
    cr_assert_not(hset_remove_key(s, 10));
    hset_add(s, 1);
    cr_assert_not(hset_remove_key(s, 10));
    hset_destroy(s);
}

Test(hset, resize_preallocate) {
    hset_t(int32_t) s = {};
    hset_resize(s, 32);
    cr_assert_eq(hset_cap(s), 32);
    cr_assert_eq(hset_size(s), 0);
    hset_destroy(s);
}

Test(hset, resize_shrink_preserves_entries) {
    hset_t(int32_t) s = {};
    hset_resize(s, 64);
    for (int32_t i = 0; i < 8; ++i) {
        hset_add(s, i);
    }
    hset_resize(s, 16);
    cr_assert_eq(hset_cap(s), 16);
    cr_assert_eq(hset_size(s), 8);
    for (int32_t i = 0; i < 8; ++i) {
        cr_assert(hset_exists(s, i));
    }
    hset_destroy(s);
}

Test(hset, resize_same_cap_noop) {
    hset_t(int32_t) s = {};
    hset_resize(s, 16);
    char *before = s.meta.payloads;
    hset_resize(s, 16);
    cr_assert_eq(s.meta.payloads, before);
    hset_destroy(s);
}

Test(hset, resize_clamps_to_load_factor) {
    hset_t(int32_t) s = {};
    for (int32_t i = 0; i < 10; ++i) {
        hset_add(s, i);
    }
    hset_resize(s, 2);
    cr_assert_eq(hset_cap(s), 16);
    hset_destroy(s);
}

Test(hset, key_bool) {
    hset_t(bool) s = {};
    hset_add(s, true);
    cr_assert(hset_exists(s, true));
    cr_assert_not(hset_exists(s, false));
    hset_destroy(s);
}

Test(hset, key_u8_i8) {
    hset_t(uint8_t) su = {};
    hset_t(int8_t) si = {};
    hset_add(su, 200);
    hset_add(si, -100);
    cr_assert(hset_exists(su, 200));
    cr_assert(hset_exists(si, -100));
    hset_destroy(su);
    hset_destroy(si);
}

Test(hset, key_u16_i16) {
    hset_t(uint16_t) su = {};
    hset_t(int16_t) si = {};
    hset_add(su, 50000);
    hset_add(si, -25000);
    cr_assert(hset_exists(su, 50000));
    cr_assert(hset_exists(si, -25000));
    hset_destroy(su);
    hset_destroy(si);
}

Test(hset, key_u32_i32) {
    hset_t(uint32_t) su = {};
    hset_t(int32_t) si = {};
    hset_add(su, 0xCAFEBABEU);
    hset_add(si, -1234567);
    cr_assert(hset_exists(su, 0xCAFEBABEU));
    cr_assert(hset_exists(si, -1234567));
    hset_destroy(su);
    hset_destroy(si);
}

Test(hset, key_u64_i64) {
    hset_t(uint64_t) su = {};
    hset_t(int64_t) si = {};
    hset_add(su, 0x0123456789ABCDEFULL);
    hset_add(si, -9876543210LL);
    cr_assert(hset_exists(su, 0x0123456789ABCDEFULL));
    cr_assert(hset_exists(si, -9876543210LL));
    hset_destroy(su);
    hset_destroy(si);
}

Test(hset, key_float_signed_zero) {
    hset_t(float) s = {};
    hset_add(s, -0.0f);
    hset_add(s, +0.0f);
    cr_assert_eq(hset_size(s), 1);
    cr_assert(hset_exists(s, 0.0f));
    hset_destroy(s);
}

Test(hset, key_double_signed_zero) {
    hset_t(double) s = {};
    hset_add(s, -0.0);
    hset_add(s, +0.0);
    cr_assert_eq(hset_size(s), 1);
    cr_assert(hset_exists(s, 0.0));
    hset_destroy(s);
}

Test(hset, key_cstr_by_content) {
    hset_t(const char *) s = {};
    char a[] = "token";
    char b[] = "token";
    hset_add(s, a);
    hset_add(s, b);
    cr_assert_eq(hset_size(s), 1);
    cr_assert(hset_exists(s, "token"));
    hset_destroy(s);
}

Test(hset, key_mut_char_ptr) {
    hset_t(char *) s = {};
    char a[] = "mut-key";
    char b[] = "mut-key";
    hset_add(s, a);
    cr_assert(hset_exists(s, b));
    hset_destroy(s);
}

Test(hset, key_void_ptr) {
    int x = 0, y = 0;
    hset_t(const void *) s = {};
    hset_add(s, &x);
    cr_assert(hset_exists(s, &x));
    cr_assert_not(hset_exists(s, &y));
    hset_destroy(s);
}

Test(hset, foreach_empty) {
    hset_t(int) s = {};
    int visits = 0;
    hset_foreach(auto it, s) {
        (void)it;
        ++visits;
    }
    cr_assert_eq(visits, 0);
}

Test(hset, foreach_decl_iter) {
    hset_t(int) s = {};
    hset_add(s, 2);
    hset_add(s, 4);
    hset_add(s, 6);
    int sum = 0;
    hset_foreach(auto it, s) {
        sum += hset_key(s, it);
    }
    cr_assert_eq(sum, 12);
    hset_destroy(s);
}

Test(hset, foreach_reuse_iter) {
    hset_t(int) s = {};
    hset_add(s, 5);
    hset_add(s, 9);
    hsetiter_t it = 0;
    int sum = 0;
    hset_foreach(it, s) {
        sum += hset_key(s, it);
    }
    cr_assert_eq(sum, 14);
    hset_destroy(s);
}

Test(hset, foreach_continue) {
    hset_t(int) s = {};
    hset_add(s, 1);
    hset_add(s, 2);
    hset_add(s, 3);
    int sum = 0;
    hset_foreach(auto it, s) {
        if (hset_key(s, it) == 2) {
            continue;
        }
        sum += hset_key(s, it);
    }
    cr_assert_eq(sum, 4);
    hset_destroy(s);
}

Test(hset, foreach_break) {
    hset_t(int) s = {};
    hset_add(s, 1);
    hset_add(s, 2);
    int count = 0;
    hset_foreach(auto it, s) {
        (void)it;
        ++count;
        break;
    }
    cr_assert_eq(count, 1);
    hset_destroy(s);
}

Test(hset, foreach_nested) {
    hset_t(int) a = {};
    hset_t(int) b = {};
    hset_add(a, 2);
    hset_add(a, 3);
    hset_add(b, 10);
    hset_add(b, 20);
    int sum = 0;
    hset_foreach(auto ia, a) {
        hset_foreach(auto ib, b) {
            sum += hset_key(a, ia) * hset_key(b, ib);
        }
    }
    cr_assert_eq(sum, 150);
    hset_destroy(a);
    hset_destroy(b);
}

Test(hset, foreach_dangling_else) {
    hset_t(int) s = {};
    hset_add(s, 1);
    bool cond = false;
    int branch = 0;
    if (cond)
        hset_foreach(auto it, s) { branch += hset_key(s, it); }
    else
        branch = 99;
    cr_assert_eq(branch, 99);
    hset_destroy(s);
}

Test(hset, assert_key_invalid_iter, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hset_t(int) s = {};
    (void)hset_key(s, 0);
}

Test(hset, assert_remove_invalid_iter, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hset_t(int) s = {};
    hset_remove(s, 0);
}

Test(hset, assert_null_cstr_key, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hset_t(const char *) s = {};
    const char *bad = nullptr;
    hset_add(s, bad);
}

Test(hset, single_evaluation_of_arguments) {
    typedef hset_t(int) int_set_t;
    int_set_t arr[4] = {};
    size_t c = 0, cap_arg = 8;
    int k = 10;

    hset_resize(arr[c++], cap_arg++);
    cr_assert_eq(c, 1);
    cr_assert_eq(cap_arg, 9);

    c = 0;
    hset_add(arr[c++], k++);
    cr_assert_eq(c, 1);
    cr_assert_eq(k, 11);

    c = 0;
    hset_add(arr[c++], k++);
    cr_assert_eq(c, 1);
    cr_assert_eq(k, 12);

    c = 0;
    int probe_k = 10;
    cr_assert(hset_exists(arr[c++], probe_k++));
    cr_assert_eq(c, 1);
    cr_assert_eq(probe_k, 11);

    c = 0;
    probe_k = 10;
    hsetiter_t it = hset_get(arr[c++], probe_k++);
    cr_assert_eq(c, 1);
    cr_assert_eq(probe_k, 11);

    c = 0;
    hsetiter_t it_copy = it;
    (void)hset_key(arr[c++], it_copy++);
    cr_assert_eq(c, 1);
    cr_assert_eq(it_copy, it + 1U);

    c = 0;
    int visits = 0;
    hset_foreach(auto iter, arr[c++]) {
        (void)iter;
        ++visits;
    }
    cr_assert_eq(c, 1);
    cr_assert_eq(visits, 2);

    c = 0;
    it_copy = it;
    hset_remove(arr[c++], it_copy++);
    cr_assert_eq(c, 1);
    cr_assert_eq(it_copy, it + 1U);

    c = 0;
    probe_k = 11;
    cr_assert(hset_remove_key(arr[c++], probe_k++));
    cr_assert_eq(c, 1);
    cr_assert_eq(probe_k, 12);

    c = 0;
    hset_clear(arr[c++]);
    cr_assert_eq(c, 1);

    c = 0;
    hset_destroy(arr[c++]);
    cr_assert_eq(c, 1);
}

// --- @STRESS-TEST

/* Bitset-oracle random toggle storm:
 * hammers a 512-element universe with random adds, duplicate adds, `hset_remove_key`,
 * `hset_get`+`hset_remove`, violent `hset_resize` oscillations, `hset_foreach` XOR-checksum
 * sweeps, and sudden `hset_clear`/`hset_destroy` wipes. */
Test(hset, stress_bitset_toggle_oracle) {
    enum { UNIV = 512 };
    bool present[UNIV] = {};
    size_t live = 0;
    uint64_t expected_xor = 0;

    hset_t(uint64_t) s = {};
    uint32_t rng = 0xFEEDFACEU;

    for (int step = 0; step < 12000; ++step) {
        size_t idx = next_rng(&rng) % UNIV;
        uint64_t key = ((uint64_t)idx * 0x9E3779B97F4A7C15ULL) ^ 0xA5A5A5A5ULL;
        uint32_t op = next_rng(&rng) % 7U;

        switch (op) {
            case 0:
            case 1:
                hset_add(s, key);
                if (!present[idx]) {
                    present[idx] = true;
                    ++live;
                    expected_xor ^= key;
                }
                break;
            case 2:
                cr_assert_eq(hset_remove_key(s, key), present[idx]);
                if (present[idx]) {
                    present[idx] = false;
                    --live;
                    expected_xor ^= key;
                }
                break;
            case 3:
                {
                    hsetiter_t it = hset_get(s, key);
                    if (present[idx]) {
                        cr_assert_neq(it, hset_end(s));
                        cr_assert_eq(hset_key(s, it), key);
                        hset_remove(s, it);
                        present[idx] = false;
                        --live;
                        expected_xor ^= key;
                    } else {
                        cr_assert_eq(it, hset_end(s));
                    }
                }
                break;
            case 4:
                cr_assert_eq(hset_exists(s, key), present[idx]);
                break;
            case 5:
                hset_resize(s, next_rng(&rng) % 96U);
                break;
            case 6:
                if ((next_rng(&rng) & 31U) == 0U) {
                    if (next_rng(&rng) & 1U) {
                        hset_clear(s);
                    } else {
                        hset_destroy(s);
                    }
                    memset(present, 0, sizeof(present));
                    live = 0;
                    expected_xor = 0;
                } else {
                    uint64_t got_xor = 0;
                    size_t visited = 0;
                    hsetiter_t it = 0;
                    hset_foreach(it, s) {
                        got_xor ^= hset_key(s, it);
                        ++visited;
                    }
                    cr_assert_eq(visited, live);
                    cr_assert_eq(got_xor, expected_xor);
                }
                break;
        }
        cr_assert_eq(hset_size(s), live);
    }

    hset_destroy(s);
}

/* Three-set algebraiccross-mutation (`A`, `B`, `symdiff`):
 * randomly mutates `A` and `B`, then recomputes symmetric difference `(A \ B) U (B \ A)`
 * in-place on a reused/resized/cleared `symdiff` set by cross-iterating `A` and `B` and
 * deleting/inserting live keys, verifying against exact De Morgan truth. */
Test(hset, stress_three_set_algebraic_scrambler) {
    enum { DOM = 256 };
    bool in_a[DOM] = {};
    bool in_b[DOM] = {};

    hset_t(int32_t) a = {};
    hset_t(int32_t) b = {};
    hset_t(int32_t) sym = {};

    uint32_t rng = 0x31415926U;

    for (int round = 0; round < 300; ++round) {
        /* Throw 25 random edits at A and B */
        for (int e = 0; e < 25; ++e) {
            int32_t k = (int32_t)(next_rng(&rng) % DOM);
            switch (next_rng(&rng) & 3U) {
                case 0: hset_add(a, k); in_a[k] = true; break;
                case 1: (void)hset_remove_key(a, k); in_a[k] = false; break;
                case 2: hset_add(b, k); in_b[k] = true; break;
                case 3: (void)hset_remove_key(b, k); in_b[k] = false; break;
            }
        }

        /* Rebuild `sym` via messy in-place set algebra instead of starting fresh */
        if ((round & 7) == 0) {
            hset_clear(sym);
        } else {
            /* Purge everything initially, then union A, then toggle B */
            for (int32_t k = 0; k < DOM; ++k) {
                (void)hset_remove_key(sym, k);
            }
        }

        hset_foreach(auto ia, a) {
            hset_add(sym, hset_key(a, ia));
        }
        hset_foreach(auto ib, b) {
            int32_t kb = hset_key(b, ib);
            if (!hset_remove_key(sym, kb)) {
                hset_add(sym, kb);
            }
        }

        if ((round & 3) == 0) {
            hset_resize(sym, next_rng(&rng) % 64U);
        }

        size_t exp_sym = 0;
        for (int32_t k = 0; k < DOM; ++k) {
            bool should = (in_a[k] != in_b[k]);
            cr_assert_eq(hset_exists(sym, k), should);
            exp_sym += should ? 1U : 0U;
        }
        cr_assert_eq(hset_size(sym), exp_sym);
    }

    hset_destroy(a);
    hset_destroy(b);
    hset_destroy(sym);
}
