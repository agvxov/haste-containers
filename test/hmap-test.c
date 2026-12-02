#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hmap.h"

static inline uint32_t next_rng(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13U;
    x ^= x >> 17U;
    x ^= x << 5U;
    return (*state = x);
}

// --- @ATOMIC-TEST

Test(hmap, zero_init) {
    hmap_t(int32_t, int32_t) m = {};
    cr_assert_eq(hm_size(m), 0);
    cr_assert_eq(hm_cap(m), 0);
    cr_assert_eq(hm_begin(m), hm_end(m));
}

Test(hmap, destroy_empty) {
    hmap_t(int32_t, int32_t) m = {};
    hm_destroy(m);
    cr_assert_eq(hm_size(m), 0);
    cr_assert_eq(hm_cap(m), 0);
}

Test(hmap, clear_empty) {
    hmap_t(int32_t, int32_t) m = {};
    hm_clear(m);
    cr_assert_eq(hm_size(m), 0);
    cr_assert_eq(hm_cap(m), 0);
}

Test(hmap, clear_populated) {
    hmap_t(int32_t, int32_t) m = {};
    hm_add(m, 1, 10);
    hm_add(m, 2, 20);
    size_t cap = hm_cap(m);
    hm_clear(m);
    cr_assert_eq(hm_size(m), 0);
    cr_assert_eq(hm_cap(m), cap);
    cr_assert_not(hm_exists(m, 1));
    hm_destroy(m);
}

Test(hmap, add_single) {
    hmap_t(int32_t, int32_t) m = {};
    hm_add(m, 7, 70);
    cr_assert_eq(hm_size(m), 1);
    cr_assert_eq(hm_A(m, 7), 70);
    hm_destroy(m);
}

Test(hmap, access_a_lvalue) {
    hmap_t(int32_t, int32_t) m = {};
    /* Fresh slot is zero-initialized before compound update */
    hm_a(m, 12) += 45;
    cr_assert_eq(hm_size(m), 1);
    cr_assert_eq(hm_A(m, 12), 45);
    hm_destroy(m);
}

Test(hmap, access_A_lvalue) {
    hmap_t(int32_t, int32_t) m = {};
    hm_add(m, 12, 40);
    hm_A(m, 12) += 5;
    cr_assert_eq(hm_A(m, 12), 45);
    hm_destroy(m);
}

Test(hmap, overwrite_preserves_size) {
    hmap_t(int32_t, int32_t) m = {};
    hm_a(m, 10) = 100;
    hm_a(m, 10) = 200;
    hm_add(m, 10, 300);
    cr_assert_eq(hm_size(m), 1);
    cr_assert_eq(hm_A(m, 10), 300);
    hm_destroy(m);
}

Test(hmap, get_missing_on_empty) {
    hmap_t(int32_t, int32_t) m = {};
    cr_assert_eq(hm_get(m, 42), hm_end(m));
}

Test(hmap, get_existing_and_missing) {
    hmap_t(int32_t, int32_t) m = {};
    hm_add(m, 5, 50);
    hmiter_t it = hm_get(m, 5);
    cr_assert_neq(it, hm_end(m));
    cr_assert_eq(hm_key(m, it), 5);
    cr_assert_eq(hm_val(m, it), 50);
    cr_assert_eq(hm_get(m, 99), hm_end(m));
    hm_destroy(m);
}

Test(hmap, exists_true_and_false) {
    hmap_t(int32_t, int32_t) m = {};
    hm_add(m, 11, 1);
    cr_assert(hm_exists(m, 11));
    cr_assert_not(hm_exists(m, 12));
    hm_destroy(m);
}

Test(hmap, remove_by_iter) {
    hmap_t(int32_t, int32_t) m = {};
    hm_add(m, 1, 10);
    hm_add(m, 2, 20);
    hmiter_t it = hm_get(m, 1);
    hm_remove(m, it);
    cr_assert_eq(hm_size(m), 1);
    cr_assert_not(hm_exists(m, 1));
    cr_assert(hm_exists(m, 2));
    hm_destroy(m);
}

Test(hmap, remove_key_existing) {
    hmap_t(int32_t, int32_t) m = {};
    hm_add(m, 8, 80);
    cr_assert(hm_remove_key(m, 8));
    cr_assert_eq(hm_size(m), 0);
    cr_assert_not(hm_exists(m, 8));
    hm_destroy(m);
}

Test(hmap, remove_key_missing) {
    hmap_t(int32_t, int32_t) m = {};
    cr_assert_not(hm_remove_key(m, 8));
    hm_add(m, 1, 10);
    cr_assert_not(hm_remove_key(m, 8));
    hm_destroy(m);
}

Test(hmap, resize_preallocate) {
    hmap_t(int32_t, int32_t) m = {};
    hm_resize(m, 64);
    cr_assert_eq(hm_cap(m), 64);
    cr_assert_eq(hm_size(m), 0);
    hm_destroy(m);
}

Test(hmap, resize_shrink_preserves_entries) {
    hmap_t(int32_t, int32_t) m = {};
    hm_resize(m, 64);
    for (int32_t i = 1; i <= 8; ++i) {
        hm_add(m, i, i * 10);
    }
    hm_resize(m, 16);
    cr_assert_eq(hm_cap(m), 16);
    cr_assert_eq(hm_size(m), 8);
    for (int32_t i = 1; i <= 8; ++i) {
        cr_assert_eq(hm_A(m, i), i * 10);
    }
    hm_destroy(m);
}

Test(hmap, resize_same_cap_noop) {
    hmap_t(int32_t, int32_t) m = {};
    hm_resize(m, 16);
    char *before = m.meta.payloads;
    hm_resize(m, 16);
    cr_assert_eq(m.meta.payloads, before);
    hm_destroy(m);
}

Test(hmap, resize_clamps_to_load_factor) {
    hmap_t(int32_t, int32_t) m = {};
    for (int32_t i = 0; i < 10; ++i) {
        hm_add(m, i, i);
    }
    /* 10 items cannot fit in 75% of 8 (6), so resize(2) must clamp to 16 */
    hm_resize(m, 2);
    cr_assert_eq(hm_cap(m), 16);
    cr_assert_eq(hm_size(m), 10);
    hm_destroy(m);
}

Test(hmap, key_bool) {
    hmap_t(bool, int) m = {};
    hm_add(m, true, 1);
    hm_add(m, false, 2);
    cr_assert_eq(hm_A(m, true), 1);
    cr_assert_eq(hm_A(m, false), 2);
    hm_destroy(m);
}

Test(hmap, key_u8_i8) {
    hmap_t(uint8_t, int) mu = {};
    hmap_t(int8_t, int) mi = {};
    hm_add(mu, 250, 1);
    hm_add(mi, -120, 2);
    cr_assert_eq(hm_A(mu, 250), 1);
    cr_assert_eq(hm_A(mi, -120), 2);
    hm_destroy(mu);
    hm_destroy(mi);
}

Test(hmap, key_u16_i16) {
    hmap_t(uint16_t, int) mu = {};
    hmap_t(int16_t, int) mi = {};
    hm_add(mu, 65000, 7);
    hm_add(mi, -30000, 9);
    cr_assert_eq(hm_A(mu, 65000), 7);
    cr_assert_eq(hm_A(mi, -30000), 9);
    hm_destroy(mu);
    hm_destroy(mi);
}

Test(hmap, key_u32_i32) {
    hmap_t(uint32_t, int) mu = {};
    hmap_t(int32_t, int) mi = {};
    hm_add(mu, 0xF0000001U, 3);
    hm_add(mi, -1000000, 4);
    cr_assert_eq(hm_A(mu, 0xF0000001U), 3);
    cr_assert_eq(hm_A(mi, -1000000), 4);
    hm_destroy(mu);
    hm_destroy(mi);
}

Test(hmap, key_u64_i64) {
    hmap_t(uint64_t, int) mu = {};
    hmap_t(int64_t, int) mi = {};
    hm_add(mu, 0xDEADBEEFCAFEBABEULL, 11);
    hm_add(mi, -9000000000LL, 22);
    cr_assert_eq(hm_A(mu, 0xDEADBEEFCAFEBABEULL), 11);
    cr_assert_eq(hm_A(mi, -9000000000LL), 22);
    hm_destroy(mu);
    hm_destroy(mi);
}

Test(hmap, key_float_signed_zero) {
    hmap_t(float, int) m = {};
    hm_add(m, -0.0f, 55);
    cr_assert(hm_exists(m, +0.0f));
    cr_assert_eq(hm_A(m, 0.0f), 55);
    hm_destroy(m);
}

Test(hmap, key_double_signed_zero) {
    hmap_t(double, int) m = {};
    hm_add(m, -0.0, 123);
    cr_assert(hm_exists(m, +0.0));
    cr_assert_eq(hm_A(m, 0.0), 123);
    hm_destroy(m);
}

Test(hmap, key_cstr_by_content) {
    hmap_t(const char *, int) m = {};
    char k1[] = "same-text";
    char k2[] = "same-text";
    hm_add(m, k1, 42);
    cr_assert(hm_exists(m, k2));
    hm_a(m, k2) = 84;
    cr_assert_eq(hm_size(m), 1);
    cr_assert_eq(hm_A(m, "same-text"), 84);
    hm_destroy(m);
}

Test(hmap, key_mut_char_ptr) {
    hmap_t(char *, int) m = {};
    char k1[] = "mutable";
    char k2[] = "mutable";
    hm_add(m, k1, 9);
    cr_assert_eq(hm_A(m, k2), 9);
    hm_destroy(m);
}

Test(hmap, key_void_ptr) {
    int a = 0, b = 0;
    hmap_t(const void *, int) m = {};
    hm_add(m, &a, 10);
    hm_add(m, &b, 20);
    cr_assert_eq(hm_A(m, &a), 10);
    cr_assert_eq(hm_A(m, &b), 20);
    hm_destroy(m);
}

Test(hmap, foreach_empty) {
    hmap_t(int, int) m = {};
    int visits = 0;
    hm_foreach(auto it, m) {
        (void)it;
        ++visits;
    }
    cr_assert_eq(visits, 0);
}

Test(hmap, foreach_decl_iter) {
    hmap_t(int, int) m = {};
    hm_add(m, 1, 10);
    hm_add(m, 2, 20);
    hm_add(m, 3, 30);
    int ksum = 0, vsum = 0;
    hm_foreach(auto it, m) {
        ksum += hm_key(m, it);
        vsum += hm_val(m, it);
    }
    cr_assert_eq(ksum, 6);
    cr_assert_eq(vsum, 60);
    hm_destroy(m);
}

Test(hmap, foreach_reuse_iter) {
    hmap_t(int, int) m = {};
    hm_add(m, 4, 40);
    hm_add(m, 6, 60);
    hmiter_t it = 0;
    int vsum = 0;
    hm_foreach(it, m) {
        vsum += hm_val(m, it);
    }
    cr_assert_eq(vsum, 100);
    hm_destroy(m);
}

Test(hmap, foreach_continue) {
    hmap_t(int, int) m = {};
    hm_add(m, 1, 10);
    hm_add(m, 2, 20);
    hm_add(m, 3, 30);
    int vsum = 0;
    hm_foreach(auto it, m) {
        if (hm_key(m, it) == 2) {
            continue;
        }
        vsum += hm_val(m, it);
    }
    cr_assert_eq(vsum, 40);
    hm_destroy(m);
}

Test(hmap, foreach_break) {
    hmap_t(int, int) m = {};
    hm_add(m, 1, 10);
    hm_add(m, 2, 20);
    int count = 0;
    hm_foreach(auto it, m) {
        (void)it;
        ++count;
        break;
    }
    cr_assert_eq(count, 1);
    hm_destroy(m);
}

Test(hmap, foreach_nested) {
    hmap_t(int, int) a = {};
    hmap_t(int, int) b = {};
    hm_add(a, 1, 2);
    hm_add(a, 2, 3);
    hm_add(b, 1, 10);
    hm_add(b, 2, 20);
    int sum = 0;
    hm_foreach(auto ia, a) {
        hm_foreach(auto ib, b) {
            sum += hm_val(a, ia) * hm_val(b, ib);
        }
    }
    cr_assert_eq(sum, 150);
    hm_destroy(a);
    hm_destroy(b);
}

Test(hmap, foreach_dangling_else) {
    hmap_t(int, int) m = {};
    hm_add(m, 1, 1);
    bool cond = false;
    int branch = 0;
    if (cond)
        hm_foreach(auto it, m) { branch += hm_val(m, it); }
    else
        branch = 88;
    cr_assert_eq(branch, 88);
    hm_destroy(m);
}

Test(hmap, assert_A_missing_key, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hmap_t(int, int) m = {};
    hm_add(m, 1, 2);
    (void)hm_A(m, 999);
}

Test(hmap, assert_key_invalid_iter, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hmap_t(int, int) m = {};
    (void)hm_key(m, 0);
}

Test(hmap, assert_val_invalid_iter, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hmap_t(int, int) m = {};
    (void)hm_val(m, 0);
}

Test(hmap, assert_remove_invalid_iter, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hmap_t(int, int) m = {};
    hm_remove(m, 0);
}

Test(hmap, assert_null_cstr_key, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hmap_t(const char *, int) m = {};
    const char *bad = nullptr;
    hm_add(m, bad, 1);
}

Test(hmap, single_evaluation_of_arguments) {
    typedef hmap_t(int, int) int_map_t;
    int_map_t arr[4] = {};
    size_t c = 0, cap_arg = 8;
    int k = 1, v = 100;

    hm_resize(arr[c++], cap_arg++);
    cr_assert_eq(c, 1);
    cr_assert_eq(cap_arg, 9);

    c = 0;
    hm_add(arr[c++], k++, v++);
    cr_assert_eq(c, 1);
    cr_assert_eq(k, 2);
    cr_assert_eq(v, 101);

    c = 0;
    hm_a(arr[c++], k++) = v++;
    cr_assert_eq(c, 1);
    cr_assert_eq(k, 3);
    cr_assert_eq(v, 102);

    c = 0;
    int probe_k = 1;
    hm_A(arr[c++], probe_k++) += 5;
    cr_assert_eq(c, 1);
    cr_assert_eq(probe_k, 2);

    c = 0;
    probe_k = 2;
    cr_assert(hm_exists(arr[c++], probe_k++));
    cr_assert_eq(c, 1);
    cr_assert_eq(probe_k, 3);

    c = 0;
    probe_k = 1;
    hmiter_t it = hm_get(arr[c++], probe_k++);
    cr_assert_eq(c, 1);
    cr_assert_eq(probe_k, 2);

    c = 0;
    hmiter_t it_copy = it;
    (void)hm_key(arr[c++], it_copy++);
    cr_assert_eq(c, 1);
    cr_assert_eq(it_copy, it + 1U);

    c = 0;
    it_copy = it;
    hm_val(arr[c++], it_copy++) += 1;
    cr_assert_eq(c, 1);
    cr_assert_eq(it_copy, it + 1U);

    c = 0;
    int visits = 0;
    hm_foreach(auto iter, arr[c++]) {
        (void)iter;
        ++visits;
    }
    cr_assert_eq(c, 1);
    cr_assert_eq(visits, 2);

    c = 0;
    it_copy = it;
    hm_remove(arr[c++], it_copy++);
    cr_assert_eq(c, 1);
    cr_assert_eq(it_copy, it + 1U);

    c = 0;
    probe_k = 2;
    cr_assert(hm_remove_key(arr[c++], probe_k++));
    cr_assert_eq(c, 1);
    cr_assert_eq(probe_k, 3);

    c = 0;
    hm_clear(arr[c++]);
    cr_assert_eq(c, 1);

    c = 0;
    hm_destroy(arr[c++]);
    cr_assert_eq(c, 1);
}

// --- @STRESS-TEST

/* Random key-domain chaos fuzzer against a dense ground-truth oracle:
 * hammers a clustered 512-key domain (high probe collision density) with random `hm_a`
 * compound updates, `hm_add` overwrites, `hm_A` mutations, `hm_remove_key`, `hm_get`+`hm_remove`,
 * aggressive forced `hm_resize` expansions/contractions, `hm_foreach` value scrambles,
 * and sudden `hm_clear` / `hm_destroy` rebirths. */
Test(hmap, stress_clustered_probe_oracle) {
    enum { DOMAIN = 512 };
    bool ref_present[DOMAIN] = {};
    int32_t ref_val[DOMAIN] = {};
    size_t ref_n = 0;

    hmap_t(int32_t, int32_t) m = {};
    uint32_t rng = 0xBADC0DEDU;

    for (int step = 0; step < 12000; ++step) {
        uint32_t op = next_rng(&rng) % 10U;
        /* Deliberately multiply by a large constant to stress Fibonacci bucket mapping */
        size_t id = next_rng(&rng) % DOMAIN;
        int32_t key = (int32_t)(id * 65537U) - 100000;
        int32_t delta = (int32_t)(next_rng(&rng) & 0x3FFFU) - 8192;

        switch (op) {
            case 0:
            case 1:
                /* hm_a compound mutation (inserts 0 first if absent) */
                if (!ref_present[id]) {
                    ref_present[id] = true;
                    ref_val[id] = 0;
                    ++ref_n;
                }
                hm_a(m, key) += delta;
                ref_val[id] += delta;
                break;
            case 2:
                /* hm_add overwrite or insert */
                if (!ref_present[id]) {
                    ref_present[id] = true;
                    ++ref_n;
                }
                hm_add(m, key, delta);
                ref_val[id] = delta;
                break;
            case 3:
                /* hm_exists + hm_A in-place XOR */
                cr_assert_eq(hm_exists(m, key), ref_present[id]);
                if (ref_present[id]) {
                    cr_assert_eq(hm_A(m, key), ref_val[id]);
                    hm_A(m, key) ^= delta;
                    ref_val[id] ^= delta;
                }
                break;
            case 4:
            case 5:
                /* hm_remove_key */
                {
                    bool removed = hm_remove_key(m, key);
                    cr_assert_eq(removed, ref_present[id]);
                    if (ref_present[id]) {
                        ref_present[id] = false;
                        --ref_n;
                    }
                }
                break;
            case 6:
                /* hm_get + hm_remove by iterator */
                {
                    hmiter_t it = hm_get(m, key);
                    if (ref_present[id]) {
                        cr_assert_neq(it, hm_end(m));
                        cr_assert_eq(hm_key(m, it), key);
                        cr_assert_eq(hm_val(m, it), ref_val[id]);
                        hm_remove(m, it);
                        ref_present[id] = false;
                        --ref_n;
                    } else {
                        cr_assert_eq(it, hm_end(m));
                    }
                }
                break;
            case 7:
                /* Forced wild resize (often shrinking right down to load-factor limit) */
                hm_resize(m, next_rng(&rng) % 128U);
                break;
            case 8:
                /* Mutate all live values through hm_foreach */
                {
                    size_t seen = 0;
                    hmiter_t it = 0;
                    hm_foreach(it, m) {
                        hm_val(m, it) += 3;
                        ++seen;
                    }
                    cr_assert_eq(seen, ref_n);
                    for (size_t k = 0; k < DOMAIN; ++k) {
                        if (ref_present[k]) {
                            ref_val[k] += 3;
                        }
                    }
                }
                break;
            case 9:
                if ((next_rng(&rng) & 31U) == 0U) {
                    if (next_rng(&rng) & 1U) {
                        hm_clear(m);
                    } else {
                        hm_destroy(m);
                    }
                    memset(ref_present, 0, sizeof(ref_present));
                    ref_n = 0;
                }
                break;
        }

        cr_assert_eq(hm_size(m), ref_n);
    }

    for (size_t k = 0; k < DOMAIN; ++k) {
        int32_t key = (int32_t)(k * 65537U) - 100000;
        cr_assert_eq(hm_exists(m, key), ref_present[k]);
        if (ref_present[k]) {
            cr_assert_eq(hm_A(m, key), ref_val[k]);
        }
    }
    hm_destroy(m);
}

/* Heap-string key aliasing & rehash storm:
 * inserts keys via owned pool strings, probes/overwrites/deletes using stack-formatted
 * twin strings (different addresses, identical bytes) while forcing shrink/grow rehashes. */
Test(hmap, stress_aliased_cstr_churn) {
    enum { NSTR = 180 };
    char *pool[NSTR] = {};
    bool live[NSTR] = {};
    int expected[NSTR] = {};
    size_t live_n = 0;

    for (size_t i = 0; i < NSTR; ++i) {
        pool[i] = malloc(32);
        cr_assert_not_null(pool[i]);
        snprintf(pool[i], 32, "k-%03zu-hash-%zu", i, i * 97U);
    }

    hmap_t(const char *, int) m = {};
    uint32_t rng = 0x5A5A5A5AU;

    for (int step = 0; step < 6000; ++step) {
        size_t idx = next_rng(&rng) % NSTR;
        uint32_t op = next_rng(&rng) % 5U;
        int val = (int)(next_rng(&rng) % 100000U);

        char stack_copy[32];
        snprintf(stack_copy, sizeof(stack_copy), "k-%03zu-hash-%zu", idx, idx * 97U);

        switch (op) {
            case 0:
            case 1:
                /* Insert with pool pointer, or overwrite via stack twin if already live */
                if (!live[idx]) {
                    hm_add(m, pool[idx], val);
                    live[idx] = true;
                    ++live_n;
                } else {
                    hm_a(m, stack_copy) = val;
                }
                expected[idx] = val;
                break;
            case 2:
                /* Delete using stack twin (never the stored pointer!) */
                cr_assert_eq(hm_remove_key(m, stack_copy), live[idx]);
                if (live[idx]) {
                    live[idx] = false;
                    --live_n;
                }
                break;
            case 3:
                /* Verify via stack twin */
                cr_assert_eq(hm_exists(m, stack_copy), live[idx]);
                if (live[idx]) {
                    cr_assert_eq(hm_A(m, stack_copy), expected[idx]);
                }
                break;
            case 4:
                if ((next_rng(&rng) & 7U) == 0U) {
                    hm_resize(m, next_rng(&rng) % 64U);
                }
                break;
        }
        cr_assert_eq(hm_size(m), live_n);
    }

    hm_destroy(m);
    for (size_t i = 0; i < NSTR; ++i) {
        free(pool[i]);
    }
}
