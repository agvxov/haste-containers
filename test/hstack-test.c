#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <signal.h>
#include <stdint.h>

#include "hstack.h"

static inline uint32_t next_rng(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13U;
    x ^= x >> 17U;
    x ^= x << 5U;
    return (*state = x);
}

// --- @ATOMIC-TEST

Test(hstack, zero_init) {
    hstack_t(int, 8) s = {};
    cr_assert_eq(hs_size(s), 0);
}

Test(hstack, cap_matches_static_max) {
    hstack_t(double, 13) s = {};
    cr_assert_eq(hs_cap(s), 13);
}

Test(hstack, clear_empty) {
    hstack_t(int, 4) s = {};
    hs_clear(s);
    cr_assert_eq(hs_size(s), 0);
    cr_assert_eq(hs_cap(s), 4);
}

Test(hstack, clear_populated) {
    hstack_t(int, 4) s = {};
    hs_add(s, 10);
    hs_add(s, 20);
    hs_clear(s);
    cr_assert_eq(hs_size(s), 0);
    cr_assert_eq(hs_cap(s), 4);
}

Test(hstack, add_single) {
    hstack_t(int, 4) s = {};
    hs_add(s, 42);
    cr_assert_eq(hs_size(s), 1);
    cr_assert_eq(hs_A(s, 0), 42);
}

Test(hstack, pop_single) {
    hstack_t(int, 4) s = {};
    hs_add(s, 42);
    cr_assert_eq(hs_pop(s), 42);
    cr_assert_eq(hs_size(s), 0);
}

Test(hstack, pop_lifo_order) {
    hstack_t(int, 4) s = {};
    hs_add(s, 1);
    hs_add(s, 2);
    hs_add(s, 3);
    cr_assert_eq(hs_pop(s), 3);
    cr_assert_eq(hs_pop(s), 2);
    cr_assert_eq(hs_pop(s), 1);
    cr_assert_eq(hs_size(s), 0);
}

Test(hstack, fill_to_exact_cap) {
    hstack_t(int, 4) s = {};
    for (int i = 0; i < 4; ++i) {
        hs_add(s, i * 10);
    }
    cr_assert_eq(hs_size(s), hs_cap(s));
    cr_assert_eq(hs_top(s), 30);
}

Test(hstack, top_lvalue) {
    hstack_t(int, 4) s = {};
    hs_add(s, 10);
    hs_add(s, 20);
    cr_assert_eq(hs_top(s), 20);
    hs_top(s) = 99;
    cr_assert_eq(hs_A(s, 1), 99);
}

Test(hstack, access_A_lvalue) {
    hstack_t(int, 4) s = {};
    hs_add(s, 5);
    hs_A(s, 0) += 9;
    cr_assert_eq(hs_A(s, 0), 14);
}

Test(hstack, foreach_empty) {
    hstack_t(int, 4) s = {};
    int visits = 0;
    hs_foreach(auto it, s) {
        (void)it;
        ++visits;
    }
    cr_assert_eq(visits, 0);
}

Test(hstack, foreach_decl_iter) {
    hstack_t(int, 4) s = {};
    hs_add(s, 2);
    hs_add(s, 4);
    hs_add(s, 6);
    int sum = 0;
    hs_foreach(auto it, s) {
        sum += hs_A(s, it);
    }
    cr_assert_eq(sum, 12);
}

Test(hstack, foreach_reuse_iter) {
    hstack_t(int, 4) s = {};
    hs_add(s, 3);
    hs_add(s, 7);
    hsiter_t it = 99;
    int sum = 0;
    hs_foreach(it, s) {
        sum += hs_A(s, it);
    }
    cr_assert_eq(sum, 10);
    cr_assert_eq(it, 1);
}

Test(hstack, foreach_continue) {
    hstack_t(int, 4) s = {};
    hs_add(s, 1);
    hs_add(s, 2);
    hs_add(s, 3);
    int sum = 0;
    hs_foreach(auto it, s) {
        if (hs_A(s, it) == 2) {
            continue;
        }
        sum += hs_A(s, it);
    }
    cr_assert_eq(sum, 4);
}

Test(hstack, foreach_break) {
    hstack_t(int, 4) s = {};
    hs_add(s, 1);
    hs_add(s, 2);
    hs_add(s, 3);
    int sum = 0;
    hs_foreach(auto it, s) {
        if (hs_A(s, it) == 3) {
            break;
        }
        sum += hs_A(s, it);
    }
    cr_assert_eq(sum, 3);
}

Test(hstack, foreach_nested) {
    hstack_t(int, 4) a = {};
    hstack_t(int, 4) b = {};
    hs_add(a, 2);
    hs_add(a, 3);
    hs_add(b, 10);
    hs_add(b, 20);
    int sum = 0;
    hs_foreach(auto ia, a) {
        hs_foreach(auto ib, b) {
            sum += hs_A(a, ia) * hs_A(b, ib);
        }
    }
    cr_assert_eq(sum, 150);
}

Test(hstack, foreach_dangling_else) {
    hstack_t(int, 4) s = {};
    hs_add(s, 1);
    bool cond = false;
    int branch = 0;
    if (cond)
        hs_foreach(auto it, s) { branch += hs_A(s, it); }
    else
        branch = 55;
    cr_assert_eq(branch, 55);
}

Test(hstack, assert_add_overflow, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hstack_t(int, 2) s = {};
    hs_add(s, 1);
    hs_add(s, 2);
    hs_add(s, 3);
}

Test(hstack, assert_pop_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hstack_t(int, 2) s = {};
    (void)hs_pop(s);
}

Test(hstack, assert_top_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hstack_t(int, 2) s = {};
    (void)hs_top(s);
}

Test(hstack, assert_A_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hstack_t(int, 2) s = {};
    (void)hs_A(s, 0);
}

Test(hstack, assert_A_oob, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hstack_t(int, 4) s = {};
    hs_add(s, 10);
    (void)hs_A(s, 1);
}

Test(hstack, single_evaluation_of_arguments) {
    typedef hstack_t(int, 8) int_stack_t;
    int_stack_t arr[4] = {};
    size_t c = 0, idx = 0;
    int val = 10;

    hs_add(arr[c++], val++);
    cr_assert_eq(c, 1);
    cr_assert_eq(val, 11);

    c = 0;
    hs_add(arr[c++], val++);
    cr_assert_eq(c, 1);
    cr_assert_eq(val, 12);

    c = 0;
    hs_A(arr[c++], idx++) += 3;
    cr_assert_eq(c, 1);
    cr_assert_eq(idx, 1);

    c = 0;
    hs_top(arr[c++]) += 4;
    cr_assert_eq(c, 1);

    c = 0;
    int visits = 0;
    hs_foreach(auto it, arr[c++]) {
        (void)it;
        ++visits;
    }
    cr_assert_eq(c, 1);
    cr_assert_eq(visits, 2);

    c = 0;
    (void)hs_pop(arr[c++]);
    cr_assert_eq(c, 1);

    c = 0;
    hs_clear(arr[c++]);
    cr_assert_eq(c, 1);
}

// --- @STRESS-TEST

/* Random bytecode-VM style stack thrashing:
 * pushes, pops, binary ALU ops (`hs_add(s, hs_pop(s) + hs_pop(s))`), in-place `hs_A`
 * frame mutations, `hs_top` tweaks, mid-loop `hs_foreach` sweeps, and random `hs_clear`
 * checked step-by-step against a shadow stack. */
Test(hstack, stress_vm_stack_thrash) {
    enum { CAP = 47 };
    hstack_t(int32_t, CAP) s = {};
    int32_t ref[CAP] = {};
    size_t ref_n = 0;

    uint32_t rng = 0xDEADBEEFU;

    for (int step = 0; step < 8000; ++step) {
        uint32_t op = next_rng(&rng) % 7U;
        int32_t imm = (int32_t)(next_rng(&rng) & 0x7FFFU) - 16384;

        switch (op) {
            case 0:
            case 1:
            case 2:
                if (ref_n < CAP) {
                    hs_add(s, imm);
                    ref[ref_n++] = imm;
                }
                break;
            case 3:
                if (ref_n > 0) {
                    cr_assert_eq(hs_pop(s), ref[--ref_n]);
                }
                break;
            case 4:
                if (ref_n >= 2U) {
                    int32_t b = hs_pop(s);
                    int32_t a = hs_pop(s);
                    int32_t rb = ref[--ref_n];
                    int32_t ra = ref[--ref_n];
                    cr_assert_eq(a, ra);
                    cr_assert_eq(b, rb);
                    int32_t res = (int32_t)((uint32_t)a * 31U ^ (uint32_t)b);
                    hs_add(s, res);
                    ref[ref_n++] = res;
                }
                break;
            case 5:
                if (ref_n > 0) {
                    size_t idx = next_rng(&rng) % ref_n;
                    hs_A(s, idx) ^= imm;
                    ref[idx] ^= imm;
                    hs_top(s) += 17;
                    ref[ref_n - 1U] += 17;
                }
                break;
            case 6:
                if ((next_rng(&rng) & 15U) == 0U) {
                    hs_clear(s);
                    ref_n = 0;
                } else {
                    hsiter_t it = 0;
                    hs_foreach(it, s) {
                        hs_A(s, it) ^= (int32_t)it;
                        ref[it] ^= (int32_t)it;
                    }
                }
                break;
        }

        cr_assert_eq(hs_size(s), ref_n);
        if (ref_n > 0) {
            cr_assert_eq(hs_top(s), ref[ref_n - 1U]);
        }
    }

    while (ref_n > 0) {
        cr_assert_eq(hs_pop(s), ref[--ref_n]);
    }
    cr_assert_eq(hs_size(s), 0);
}
