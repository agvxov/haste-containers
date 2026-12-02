#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>

#include "hringbuffer.h"

static inline uint32_t next_rng(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13U;
    x ^= x >> 17U;
    x ^= x << 5U;
    return (*state = x);
}

// --- @ATOMIC-TEST

Test(hringbuffer, zero_init) {
    hringbuffer_t(int, 5) rb = {};
    cr_assert_eq(hrb_size(rb), 0);
    cr_assert_eq(hrb_cap(rb), 5);
    cr_assert_not(hrb_full(rb));
}

Test(hringbuffer, clear_empty) {
    hringbuffer_t(int, 4) rb = {};
    hrb_clear(rb);
    cr_assert_eq(hrb_size(rb), 0);
    cr_assert_eq(hrb_cap(rb), 4);
}

Test(hringbuffer, clear_populated) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, 10);
    hrb_add(rb, 20);
    hrb_clear(rb);
    cr_assert_eq(hrb_size(rb), 0);
    cr_assert_not(hrb_full(rb));
}

Test(hringbuffer, add_single) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, 42);
    cr_assert_eq(hrb_size(rb), 1);
    cr_assert_eq(hrb_A(rb, 0), 42);
}

Test(hringbuffer, pop_single) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, 42);
    cr_assert_eq(hrb_pop(rb), 42);
    cr_assert_eq(hrb_size(rb), 0);
}

Test(hringbuffer, pop_fifo_order) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, 1);
    hrb_add(rb, 2);
    hrb_add(rb, 3);
    cr_assert_eq(hrb_pop(rb), 1);
    cr_assert_eq(hrb_pop(rb), 2);
    cr_assert_eq(hrb_pop(rb), 3);
    cr_assert_eq(hrb_size(rb), 0);
}

Test(hringbuffer, top_lvalue) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, 10);
    hrb_add(rb, 20);
    cr_assert_eq(hrb_top(rb), 20);
    hrb_top(rb) = 99;
    cr_assert_eq(hrb_A(rb, 1), 99);
}

Test(hringbuffer, front_lvalue) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, 10);
    hrb_add(rb, 20);
    cr_assert_eq(hrb_front(rb), 10);
    hrb_front(rb) = 77;
    cr_assert_eq(hrb_pop(rb), 77);
}

Test(hringbuffer, access_A_lvalue) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, 5);
    hrb_add(rb, 15);
    hrb_A(rb, 1) += 5;
    cr_assert_eq(hrb_A(rb, 1), 20);
}

Test(hringbuffer, access_a_lvalue) {
    hringbuffer_t(int, 5) rb = {};
    hrb_add(rb, 10);
    hrb_add(rb, 20);
    hrb_add(rb, 30);
    /* Index 4 wraps modulo live size (3) -> index 1 */
    hrb_a(rb, 4) += 5;
    cr_assert_eq(hrb_A(rb, 1), 25);
}

Test(hringbuffer, full_predicate_transitions) {
    hringbuffer_t(int, 2) rb = {};
    cr_assert_not(hrb_full(rb));
    hrb_add(rb, 1);
    cr_assert_not(hrb_full(rb));
    hrb_add(rb, 2);
    cr_assert(hrb_full(rb));
    (void)hrb_pop(rb);
    cr_assert_not(hrb_full(rb));
}

Test(hringbuffer, overwrite_when_full_advances_front) {
    hringbuffer_t(int, 3) rb = {};
    hrb_add(rb, 10);
    hrb_add(rb, 20);
    hrb_add(rb, 30);
    hrb_add(rb, 40);
    cr_assert_eq(hrb_size(rb), 3);
    cr_assert_eq(hrb_front(rb), 20);
    cr_assert_eq(hrb_top(rb), 40);
}

Test(hringbuffer, pop_then_add_wraps_physically) {
    hringbuffer_t(int, 3) rb = {};
    hrb_add(rb, 1);
    hrb_add(rb, 2);
    hrb_add(rb, 3);
    cr_assert_eq(hrb_pop(rb), 1);
    cr_assert_eq(hrb_pop(rb), 2);
    hrb_add(rb, 4);
    hrb_add(rb, 5);
    cr_assert_eq(hrb_A(rb, 0), 3);
    cr_assert_eq(hrb_A(rb, 1), 4);
    cr_assert_eq(hrb_A(rb, 2), 5);
}

Test(hringbuffer, access_A_logical_offset_after_wrap) {
    hringbuffer_t(int, 4) rb = {};
    for (int i = 1; i <= 7; ++i) {
        hrb_add(rb, i * 10);
    }
    cr_assert_eq(hrb_A(rb, 0), 40);
    cr_assert_eq(hrb_A(rb, 1), 50);
    cr_assert_eq(hrb_A(rb, 2), 60);
    cr_assert_eq(hrb_A(rb, 3), 70);
}

Test(hringbuffer, access_a_modulo_live_size) {
    hringbuffer_t(int, 5) rb = {};
    hrb_add(rb, 100);
    hrb_add(rb, 200);
    cr_assert_eq(hrb_a(rb, 0), 100);
    cr_assert_eq(hrb_a(rb, 1), 200);
    cr_assert_eq(hrb_a(rb, 2), 100);
    cr_assert_eq(hrb_a(rb, 99), 200);
}

Test(hringbuffer, foreach_empty) {
    hringbuffer_t(int, 4) rb = {};
    int visits = 0;
    hrb_foreach(auto it, rb) {
        (void)it;
        ++visits;
    }
    cr_assert_eq(visits, 0);
}

Test(hringbuffer, foreach_decl_iter) {
    hringbuffer_t(int, 3) rb = {};
    hrb_add(rb, 1);
    hrb_add(rb, 2);
    hrb_add(rb, 3);
    hrb_add(rb, 4); /* live: 2, 3, 4 */
    int acc = 0;
    hrb_foreach(auto it, rb) {
        acc = acc * 10 + hrb_A(rb, it);
    }
    cr_assert_eq(acc, 234);
}

Test(hringbuffer, foreach_reuse_iter) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, 4);
    hrb_add(rb, 6);
    hrbiter_t it = 99;
    int sum = 0;
    hrb_foreach(it, rb) {
        sum += hrb_A(rb, it);
    }
    cr_assert_eq(sum, 10);
    cr_assert_eq(it, 1);
}

Test(hringbuffer, foreach_continue) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, 1);
    hrb_add(rb, 2);
    hrb_add(rb, 3);
    int sum = 0;
    hrb_foreach(auto it, rb) {
        if (hrb_A(rb, it) == 2) {
            continue;
        }
        sum += hrb_A(rb, it);
    }
    cr_assert_eq(sum, 4);
}

Test(hringbuffer, foreach_break) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, 1);
    hrb_add(rb, 2);
    hrb_add(rb, 3);
    int sum = 0;
    hrb_foreach(auto it, rb) {
        if (hrb_A(rb, it) == 3) {
            break;
        }
        sum += hrb_A(rb, it);
    }
    cr_assert_eq(sum, 3);
}

Test(hringbuffer, foreach_nested) {
    hringbuffer_t(int, 3) a = {};
    hringbuffer_t(int, 3) b = {};
    hrb_add(a, 2);
    hrb_add(a, 3);
    hrb_add(b, 10);
    hrb_add(b, 20);
    int sum = 0;
    hrb_foreach(auto ia, a) {
        hrb_foreach(auto ib, b) {
            sum += hrb_A(a, ia) * hrb_A(b, ib);
        }
    }
    cr_assert_eq(sum, 150);
}

Test(hringbuffer, foreach_dangling_else) {
    hringbuffer_t(int, 3) rb = {};
    hrb_add(rb, 1);
    bool cond = false;
    int branch = 0;
    if (cond)
        hrb_foreach(auto it, rb) { branch += hrb_A(rb, it); }
    else
        branch = 44;
    cr_assert_eq(branch, 44);
}

Test(hringbuffer, assert_pop_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hringbuffer_t(int, 4) rb = {};
    (void)hrb_pop(rb);
}

Test(hringbuffer, assert_top_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hringbuffer_t(int, 4) rb = {};
    (void)hrb_top(rb);
}

Test(hringbuffer, assert_front_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hringbuffer_t(int, 4) rb = {};
    (void)hrb_front(rb);
}

Test(hringbuffer, assert_A_oob, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, 1);
    (void)hrb_A(rb, 1);
}

Test(hringbuffer, assert_a_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hringbuffer_t(int, 4) rb = {};
    (void)hrb_a(rb, 0);
}

Test(hringbuffer, single_evaluation_of_arguments) {
    typedef hringbuffer_t(int, 6) int_rb_t;
    int_rb_t arr[4] = {};
    size_t c = 0, idx = 0;
    int val = 10;

    hrb_add(arr[c++], val++);
    cr_assert_eq(c, 1);
    cr_assert_eq(val, 11);

    c = 0;
    hrb_add(arr[c++], val++);
    cr_assert_eq(c, 1);
    cr_assert_eq(val, 12);

    c = 0;
    (void)hrb_full(arr[c++]);
    cr_assert_eq(c, 1);

    c = 0;
    hrb_A(arr[c++], idx++) += 1;
    cr_assert_eq(c, 1);
    cr_assert_eq(idx, 1);

    c = 0;
    hrb_a(arr[c++], idx++) += 2;
    cr_assert_eq(c, 1);
    cr_assert_eq(idx, 2);

    c = 0;
    hrb_front(arr[c++]) += 3;
    cr_assert_eq(c, 1);

    c = 0;
    hrb_top(arr[c++]) += 4;
    cr_assert_eq(c, 1);

    c = 0;
    int visits = 0;
    hrb_foreach(auto it, arr[c++]) {
        (void)it;
        ++visits;
    }
    cr_assert_eq(c, 1);
    cr_assert_eq(visits, 2);

    c = 0;
    (void)hrb_pop(arr[c++]);
    cr_assert_eq(c, 1);

    c = 0;
    hrb_clear(arr[c++]);
    cr_assert_eq(c, 1);
}

// --- @STRESS-TEST

/* Chaotic prime-capacity ringbuffer fuzzing against a flat memmove'd deque oracle:
 * mixes burst overwrites, partial drains, wild `hrb_a(rb, huge_idx)` modulo mutations,
 * `hrb_front`/`hrb_top` compound edits, `hrb_foreach` in-place scrambles, and sudden clears. */
Test(hringbuffer, stress_prime_ring_chaos) {
    enum { CAP = 17 };
    hringbuffer_t(int32_t, CAP) rb = {};
    int32_t ref[CAP] = {};
    size_t ref_n = 0;

    uint32_t rng = 0x13579BDFU;

    for (int step = 0; step < 10000; ++step) {
        uint32_t op = next_rng(&rng) % 8U;
        int32_t val = (int32_t)(next_rng(&rng) & 0xFFFFU) - 32768;

        switch (op) {
            case 0:
            case 1:
            case 2:
                hrb_add(rb, val);
                if (ref_n < CAP) {
                    ref[ref_n++] = val;
                } else {
                    memmove(ref, ref + 1, (CAP - 1U) * sizeof(int32_t));
                    ref[CAP - 1U] = val;
                }
                break;
            case 3:
            case 4:
                if (ref_n > 0) {
                    int32_t got = hrb_pop(rb);
                    int32_t exp = ref[0];
                    cr_assert_eq(got, exp);
                    --ref_n;
                    if (ref_n > 0) {
                        memmove(ref, ref + 1, ref_n * sizeof(int32_t));
                    }
                }
                break;
            case 5:
                if (ref_n > 0) {
                    size_t wild = (size_t)next_rng(&rng);
                    hrb_a(rb, wild) ^= val;
                    ref[wild % ref_n] ^= val;
                }
                break;
            case 6:
                if (ref_n > 0) {
                    hrb_front(rb) += 11;
                    ref[0] += 11;
                    hrb_top(rb) -= 7;
                    ref[ref_n - 1U] -= 7;
                    size_t pos = next_rng(&rng) % ref_n;
                    hrb_A(rb, pos) += val;
                    ref[pos] += val;
                }
                break;
            case 7:
                if ((next_rng(&rng) & 15U) == 0U) {
                    hrb_clear(rb);
                    ref_n = 0;
                } else {
                    hrbiter_t it = 0;
                    hrb_foreach(it, rb) {
                        cr_assert_eq(hrb_A(rb, it), ref[it]);
                        hrb_A(rb, it) = (int32_t)((uint32_t)hrb_A(rb, it) + (uint32_t)it);
                        ref[it] = (int32_t)((uint32_t)ref[it] + (uint32_t)it);
                    }
                }
                break;
        }

        cr_assert_eq(hrb_size(rb), ref_n);
        cr_assert_eq(hrb_full(rb), ref_n == CAP);
        if (ref_n > 0) {
            cr_assert_eq(hrb_front(rb), ref[0]);
            cr_assert_eq(hrb_top(rb), ref[ref_n - 1U]);
        }
    }
}
