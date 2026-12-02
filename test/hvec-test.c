#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>

#include "hvec.h"

typedef struct {
    int id;
    double score;
} sample_pair_t;

static inline uint32_t next_rng(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13U;
    x ^= x >> 17U;
    x ^= x << 5U;
    return (*state = x);
}

// --- @ATOMIC-TEST

Test(hvec, zero_init) {
    hvec_t(int) v = {};
    cr_assert_eq(hv_size(v), 0);
    cr_assert_eq(hv_cap(v), 0);
    cr_assert_null(v.meta.a);
}

Test(hvec, destroy_empty) {
    hvec_t(int) v = {};
    hv_destroy(v);
    cr_assert_eq(hv_size(v), 0);
    cr_assert_eq(hv_cap(v), 0);
    cr_assert_null(v.meta.a);
}

Test(hvec, clear_empty) {
    hvec_t(int) v = {};
    hv_clear(v);
    cr_assert_eq(hv_size(v), 0);
    cr_assert_eq(hv_cap(v), 0);
}

Test(hvec, clear_populated) {
    hvec_t(int) v = {};
    hv_add(v, 10);
    hv_add(v, 20);
    size_t cap = hv_cap(v);
    hv_clear(v);
    cr_assert_eq(hv_size(v), 0);
    cr_assert_eq(hv_cap(v), cap);
    hv_destroy(v);
}

Test(hvec, add_single) {
    hvec_t(int) v = {};
    hv_add(v, 42);
    cr_assert_eq(hv_size(v), 1);
    cr_assert_eq(hv_A(v, 0), 42);
    hv_destroy(v);
}

Test(hvec, pop_single) {
    hvec_t(int) v = {};
    hv_add(v, 42);
    cr_assert_eq(hv_pop(v), 42);
    cr_assert_eq(hv_size(v), 0);
    hv_destroy(v);
}

Test(hvec, pop_lifo_order) {
    hvec_t(int) v = {};
    hv_add(v, 1);
    hv_add(v, 2);
    hv_add(v, 3);
    cr_assert_eq(hv_pop(v), 3);
    cr_assert_eq(hv_pop(v), 2);
    cr_assert_eq(hv_pop(v), 1);
    cr_assert_eq(hv_size(v), 0);
    hv_destroy(v);
}

Test(hvec, top_lvalue) {
    hvec_t(int) v = {};
    hv_add(v, 10);
    hv_add(v, 20);
    cr_assert_eq(hv_top(v), 20);
    hv_top(v) = 99;
    cr_assert_eq(hv_A(v, 1), 99);
    hv_destroy(v);
}

Test(hvec, access_A_lvalue) {
    hvec_t(int) v = {};
    hv_add(v, 5);
    hv_A(v, 0) += 7;
    cr_assert_eq(hv_A(v, 0), 12);
    hv_destroy(v);
}

Test(hvec, access_a_lvalue) {
    hvec_t(int) v = {};
    hv_a(v, 3) = 50;
    hv_a(v, 3) += 5;
    cr_assert_eq(hv_size(v), 4);
    cr_assert_eq(hv_A(v, 3), 55);
    hv_destroy(v);
}

Test(hvec, access_a_index_zero) {
    hvec_t(int) v = {};
    hv_a(v, 0) = 11;
    cr_assert_eq(hv_size(v), 1);
    cr_assert_eq(hv_cap(v), 2);
    cr_assert_eq(hv_A(v, 0), 11);
    hv_destroy(v);
}

Test(hvec, access_a_zeroes_gap_on_realloc) {
    hvec_t(int) v = {};
    hv_add(v, 9);
    hv_a(v, 6) = 99;
    cr_assert_eq(hv_size(v), 7);
    cr_assert_eq(hv_A(v, 0), 9);
    for (size_t i = 1; i < 6; ++i) {
        cr_assert_eq(hv_A(v, i), 0);
    }
    cr_assert_eq(hv_A(v, 6), 99);
    hv_destroy(v);
}

Test(hvec, access_a_zeroes_gap_within_cap) {
    hvec_t(int) v = {};
    hv_resize(v, 16);
    hv_add(v, 1);
    hv_add(v, 2);
    /* Dirty the memory beyond size via add/pop, then jump with hv_a */
    hv_add(v, 777);
    hv_add(v, 888);
    (void)hv_pop(v);
    (void)hv_pop(v);
    hv_a(v, 5) = 42;
    cr_assert_eq(hv_A(v, 2), 0);
    cr_assert_eq(hv_A(v, 3), 0);
    cr_assert_eq(hv_A(v, 4), 0);
    cr_assert_eq(hv_A(v, 5), 42);
    hv_destroy(v);
}

Test(hvec, addp_struct_slot) {
    hvec_t(sample_pair_t) v = {};
    sample_pair_t *slot = hv_addp(v);
    slot->id = 7;
    slot->score = 3.5;
    cr_assert_eq(hv_size(v), 1);
    cr_assert_eq(hv_A(v, 0).id, 7);
    cr_assert_float_eq(hv_A(v, 0).score, 3.5, 1e-9);
    hv_destroy(v);
}

Test(hvec, type_cstr_elements) {
    hvec_t(const char *) v = {};
    hv_add(v, "alpha");
    hv_add(v, "beta");
    cr_assert_str_eq(hv_A(v, 0), "alpha");
    cr_assert_str_eq(hv_A(v, 1), "beta");
    hv_destroy(v);
}

Test(hvec, resize_reserve) {
    hvec_t(int) v = {};
    hv_resize(v, 12);
    cr_assert_eq(hv_cap(v), 12);
    cr_assert_eq(hv_size(v), 0);
    hv_destroy(v);
}

Test(hvec, resize_never_shrinks) {
    hvec_t(int) v = {};
    hv_resize(v, 16);
    hv_resize(v, 4);
    cr_assert_eq(hv_cap(v), 16);
    hv_destroy(v);
}

Test(hvec, copy_empty_to_empty) {
    hvec_t(int) src = {};
    hvec_t(int) dst = {};
    hv_copy(dst, src);
    cr_assert_eq(hv_size(dst), 0);
}

Test(hvec, copy_into_smaller_cap) {
    hvec_t(int) src = {};
    hvec_t(int) dst = {};
    hv_add(src, 10);
    hv_add(src, 20);
    hv_add(src, 30);
    hv_copy(dst, src);
    cr_assert_eq(hv_size(dst), 3);
    cr_assert_eq(hv_A(dst, 0), 10);
    cr_assert_eq(hv_A(dst, 1), 20);
    cr_assert_eq(hv_A(dst, 2), 30);
    hv_destroy(src);
    hv_destroy(dst);
}

Test(hvec, copy_into_larger_cap) {
    hvec_t(int) src = {};
    hvec_t(int) dst = {};
    hv_resize(dst, 32);
    hv_add(dst, 999);
    hv_add(src, 4);
    hv_add(src, 8);
    hv_copy(dst, src);
    cr_assert_eq(hv_cap(dst), 32);
    cr_assert_eq(hv_size(dst), 2);
    cr_assert_eq(hv_A(dst, 0), 4);
    cr_assert_eq(hv_A(dst, 1), 8);
    hv_destroy(src);
    hv_destroy(dst);
}

Test(hvec, merge_empty_into_empty) {
    hvec_t(int) src = {};
    hvec_t(int) dst = {};
    hv_merge(dst, src);
    cr_assert_eq(hv_size(dst), 0);
}

Test(hvec, merge_empty_into_populated) {
    hvec_t(int) src = {};
    hvec_t(int) dst = {};
    hv_add(dst, 7);
    hv_merge(dst, src);
    cr_assert_eq(hv_size(dst), 1);
    cr_assert_eq(hv_A(dst, 0), 7);
    hv_destroy(dst);
}

Test(hvec, merge_populated_into_populated) {
    hvec_t(int) src = {};
    hvec_t(int) dst = {};
    hv_add(dst, 1);
    hv_add(dst, 2);
    hv_add(src, 3);
    hv_add(src, 4);
    hv_merge(dst, src);
    cr_assert_eq(hv_size(dst), 4);
    cr_assert_eq(hv_A(dst, 0), 1);
    cr_assert_eq(hv_A(dst, 1), 2);
    cr_assert_eq(hv_A(dst, 2), 3);
    cr_assert_eq(hv_A(dst, 3), 4);
    hv_destroy(src);
    hv_destroy(dst);
}

Test(hvec, foreach_empty) {
    hvec_t(int) v = {};
    int visits = 0;
    hv_foreach(auto it, v) {
        (void)it;
        ++visits;
    }
    cr_assert_eq(visits, 0);
}

Test(hvec, foreach_decl_iter) {
    hvec_t(int) v = {};
    hv_add(v, 2);
    hv_add(v, 4);
    hv_add(v, 6);
    int sum = 0;
    hv_foreach(auto it, v) {
        sum += hv_A(v, it);
    }
    cr_assert_eq(sum, 12);
    hv_destroy(v);
}

Test(hvec, foreach_reuse_iter) {
    hvec_t(int) v = {};
    hv_add(v, 3);
    hv_add(v, 5);
    hviter_t it = 99;
    int sum = 0;
    hv_foreach(it, v) {
        sum += hv_A(v, it);
    }
    cr_assert_eq(sum, 8);
    cr_assert_eq(it, 1);
    hv_destroy(v);
}

Test(hvec, foreach_continue) {
    hvec_t(int) v = {};
    hv_add(v, 1);
    hv_add(v, 2);
    hv_add(v, 3);
    int sum = 0;
    hv_foreach(auto it, v) {
        if (hv_A(v, it) == 2) {
            continue;
        }
        sum += hv_A(v, it);
    }
    cr_assert_eq(sum, 4);
    hv_destroy(v);
}

Test(hvec, foreach_break) {
    hvec_t(int) v = {};
    hv_add(v, 1);
    hv_add(v, 2);
    hv_add(v, 3);
    int sum = 0;
    hv_foreach(auto it, v) {
        if (hv_A(v, it) == 3) {
            break;
        }
        sum += hv_A(v, it);
    }
    cr_assert_eq(sum, 3);
    hv_destroy(v);
}

Test(hvec, foreach_nested) {
    hvec_t(int) a = {};
    hvec_t(int) b = {};
    hv_add(a, 2);
    hv_add(a, 3);
    hv_add(b, 10);
    hv_add(b, 20);
    int sum = 0;
    hv_foreach(auto ia, a) {
        hv_foreach(auto ib, b) {
            sum += hv_A(a, ia) * hv_A(b, ib);
        }
    }
    cr_assert_eq(sum, 150);
    hv_destroy(a);
    hv_destroy(b);
}

Test(hvec, foreach_dangling_else) {
    hvec_t(int) v = {};
    hv_add(v, 1);
    bool cond = false;
    int branch = 0;
    if (cond)
        hv_foreach(auto it, v) { branch += hv_A(v, it); }
    else
        branch = 77;
    cr_assert_eq(branch, 77);
    hv_destroy(v);
}

Test(hvec, single_evaluation_of_arguments) {
    typedef hvec_t(int) int_vec_t;
    int_vec_t arr[8] = {};
    size_t c = 0, idx = 0, val = 10;

    /* Container + value/index expressions must evaluate strictly once per macro */
    hv_resize(arr[c++], 4 + (val++ - 10));
    cr_assert_eq(c, 1);
    cr_assert_eq(val, 11);

    c = 0;
    hv_add(arr[c++], (int)(val++));
    cr_assert_eq(c, 1);
    cr_assert_eq(val, 12);

    c = 0;
    *hv_addp(arr[c++]) = 20;
    cr_assert_eq(c, 1);

    c = 0;
    idx = 0;
    hv_a(arr[c++], ++idx + 2) = 99;
    cr_assert_eq(c, 1);
    cr_assert_eq(idx, 1);

    c = 0;
    idx = 0;
    hv_A(arr[c++], idx++) += 5;
    cr_assert_eq(c, 1);
    cr_assert_eq(idx, 1);

    c = 0;
    hv_top(arr[c++]) += 1;
    cr_assert_eq(c, 1);

    c = 0;
    (void)hv_pop(arr[c++]);
    cr_assert_eq(c, 1);

    /* hv_foreach must evaluate container expression once even across multiple elements */
    c = 0;
    int visits = 0;
    hv_foreach(auto it, arr[c++]) {
        (void)it;
        ++visits;
    }
    cr_assert_eq(c, 1);
    cr_assert_gt(visits, 1);

    /* hv_copy and hv_merge evaluate both vd and vs once */
    size_t d_eval = 1, s_eval = 0;
    hv_copy(arr[d_eval++], arr[s_eval++]);
    cr_assert_eq(d_eval, 2);
    cr_assert_eq(s_eval, 1);

    d_eval = 1;
    s_eval = 0;
    hv_merge(arr[d_eval++], arr[s_eval++]);
    cr_assert_eq(d_eval, 2);
    cr_assert_eq(s_eval, 1);

    c = 0;
    hv_clear(arr[c++]);
    cr_assert_eq(c, 1);

    c = 0;
    hv_destroy(arr[c++]);
    cr_assert_eq(c, 1);
    hv_destroy(arr[1]);
}

Test(hvec, assert_pop_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hvec_t(int) v = {};
    (void)hv_pop(v);
}

Test(hvec, assert_top_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hvec_t(int) v = {};
    (void)hv_top(v);
}

Test(hvec, assert_A_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hvec_t(int) v = {};
    (void)hv_A(v, 0);
}

Test(hvec, assert_A_oob, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hvec_t(int) v = {};
    hv_add(v, 1);
    (void)hv_A(v, 1);
}

// --- @STRESS-TEST

/* Random opcode fuzzer against a flat C oracle buffer:
 * mixes add, addp, pop, sparse hv_a jumps, in-place hv_A / hv_top mutations,
 * mid-flight hv_foreach reads, clear, and full destroy+reborn cycles. */
Test(hvec, stress_chaotic_single_vec_oracle) {
    enum { MAX_N = 1024 };
    int oracle[MAX_N] = {};
    size_t oracle_n = 0;

    hvec_t(int) v = {};
    uint32_t rng = 0xC0FFEE11U;

    for (int step = 0; step < 6000; ++step) {
        uint32_t op = next_rng(&rng) % 10U;
        int payload = (int)(next_rng(&rng) & 0xFFFFU) - 32768;

        switch (op) {
            case 0:
            case 1:
            case 2:
                if (oracle_n < MAX_N) {
                    hv_add(v, payload);
                    oracle[oracle_n++] = payload;
                }
                break;
            case 3:
                if (oracle_n < MAX_N) {
                    int *slot = hv_addp(v);
                    *slot = payload;
                    oracle[oracle_n++] = payload;
                }
                break;
            case 4:
            case 5:
                if (oracle_n > 0) {
                    int got = hv_pop(v);
                    int exp = oracle[--oracle_n];
                    cr_assert_eq(got, exp);
                }
                break;
            case 6: {
                size_t idx = (size_t)(next_rng(&rng) % 384U);
                if (idx >= oracle_n) {
                    memset(oracle + oracle_n, 0, (idx + 1U - oracle_n) * sizeof(int));
                    oracle_n = idx + 1U;
                }
                hv_a(v, idx) += payload;
                oracle[idx] += payload;
                break;
            }
            case 7:
                if (oracle_n > 0) {
                    size_t idx = (size_t)(next_rng(&rng) % oracle_n);
                    hv_A(v, idx) ^= payload;
                    oracle[idx] ^= payload;
                    hv_top(v) -= 3;
                    oracle[oracle_n - 1U] -= 3;
                }
                break;
            case 8:
                if ((next_rng(&rng) & 7U) == 0U) {
                    hv_clear(v);
                    oracle_n = 0;
                } else {
                    hv_resize(v, next_rng(&rng) % 512U);
                }
                break;
            case 9:
                if ((next_rng(&rng) & 15U) == 0U) {
                    hv_destroy(v);
                    oracle_n = 0;
                } else {
                    long long sum_v = 0, sum_o = 0;
                    hviter_t it = 0;
                    hv_foreach(it, v) {
                        sum_v += hv_A(v, it);
                    }
                    for (size_t i = 0; i < oracle_n; ++i) {
                        sum_o += oracle[i];
                    }
                    cr_assert_eq(sum_v, sum_o);
                }
                break;
        }

        cr_assert_eq(hv_size(v), oracle_n);
    }

    for (size_t i = 0; i < oracle_n; ++i) {
        cr_assert_eq(hv_A(v, i), oracle[i]);
    }
    hv_destroy(v);
}

/* Cross-pollination across 3 vectors:
 * random hv_copy, hv_merge, truncations, clears, and destroys checked against 3 shadow arrays. */
Test(hvec, stress_multi_vec_copy_merge_tangle) {
    enum { CAP_LIM = 2048 };
    hvec_t(int) vecs[3] = {};
    int ref[3][CAP_LIM] = {};
    size_t ref_n[3] = {};

    uint32_t rng = 0x9E3779B9U;

    for (int step = 0; step < 3000; ++step) {
        size_t a = next_rng(&rng) % 3U;
        size_t b = next_rng(&rng) % 3U;
        uint32_t op = next_rng(&rng) % 6U;
        int val = (int)(next_rng(&rng) % 10000U);

        switch (op) {
            case 0:
            case 1:
                if (ref_n[a] < CAP_LIM) {
                    hv_add(vecs[a], val);
                    ref[a][ref_n[a]++] = val;
                }
                break;
            case 2:
                if (ref_n[a] > 0) {
                    cr_assert_eq(hv_pop(vecs[a]), ref[a][--ref_n[a]]);
                }
                break;
            case 3:
                if (a != b) {
                    hv_copy(vecs[a], vecs[b]);
                    ref_n[a] = ref_n[b];
                    if (ref_n[b] > 0) {
                        memcpy(ref[a], ref[b], ref_n[b] * sizeof(int));
                    }
                }
                break;
            case 4:
                if (a != b && ref_n[a] + ref_n[b] <= CAP_LIM) {
                    hv_merge(vecs[a], vecs[b]);
                    if (ref_n[b] > 0) {
                        memcpy(ref[a] + ref_n[a], ref[b], ref_n[b] * sizeof(int));
                    }
                    ref_n[a] += ref_n[b];
                }
                break;
            case 5:
                if (next_rng(&rng) & 1U) {
                    hv_clear(vecs[a]);
                } else {
                    hv_destroy(vecs[a]);
                }
                ref_n[a] = 0;
                break;
        }

        for (size_t k = 0; k < 3U; ++k) {
            cr_assert_eq(hv_size(vecs[k]), ref_n[k]);
        }
    }

    for (size_t k = 0; k < 3U; ++k) {
        for (size_t i = 0; i < ref_n[k]; ++i) {
            cr_assert_eq(hv_A(vecs[k], i), ref[k][i]);
        }
        hv_destroy(vecs[k]);
    }
}
