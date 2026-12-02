#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>

#include "hlist.h"

static inline uint32_t next_rng(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13U;
    x ^= x >> 17U;
    x ^= x << 5U;
    return (*state = x);
}

// --- @ATOMIC-TEST

Test(hlist, zero_init) {
    hlist_t(int) l = {};
    cr_assert_eq(hl_size(l), 0);
    cr_assert_eq(hl_cap(l), 0);
}

Test(hlist, empty_iterators_are_null) {
    hlist_t(int) l = {};
    cr_assert_null(hl_begin(l));
    cr_assert_null(hl_end(l));
    cr_assert_null(hl_head(l));
    cr_assert_null(hl_tail(l));
}

Test(hlist, destroy_empty) {
    hlist_t(int) l = {};
    hl_destroy(l);
    cr_assert_eq(hl_size(l), 0);
    cr_assert_eq(hl_cap(l), 0);
}

Test(hlist, clear_empty) {
    hlist_t(int) l = {};
    hl_clear(l);
    cr_assert_eq(hl_size(l), 0);
}

Test(hlist, clear_populated) {
    hlist_t(int) l = {};
    hl_add(l, 10);
    hl_add(l, 20);
    size_t cap = hl_cap(l);
    hl_clear(l);
    cr_assert_eq(hl_size(l), 0);
    cr_assert_null(hl_head(l));
    cr_assert_null(hl_tail(l));
    cr_assert_eq(hl_cap(l), cap);
    hl_destroy(l);
}

Test(hlist, add_single) {
    hlist_t(int) l = {};
    hl_add(l, 42);
    cr_assert_eq(hl_size(l), 1);
    cr_assert_eq(hl_front(l), 42);
    cr_assert_eq(hl_top(l), 42);
    cr_assert_eq(hl_head(l), hl_tail(l));
    hl_destroy(l);
}

Test(hlist, add_front_single) {
    hlist_t(int) l = {};
    hl_add_front(l, 77);
    cr_assert_eq(hl_size(l), 1);
    cr_assert_eq(hl_front(l), 77);
    cr_assert_eq(hl_top(l), 77);
    hl_destroy(l);
}

Test(hlist, pop_single) {
    hlist_t(int) l = {};
    hl_add(l, 42);
    cr_assert_eq(hl_pop(l), 42);
    cr_assert_eq(hl_size(l), 0);
    cr_assert_null(hl_head(l));
    cr_assert_null(hl_tail(l));
    hl_destroy(l);
}

Test(hlist, pop_front_single) {
    hlist_t(int) l = {};
    hl_add(l, 42);
    cr_assert_eq(hl_pop_front(l), 42);
    cr_assert_eq(hl_size(l), 0);
    cr_assert_null(hl_head(l));
    cr_assert_null(hl_tail(l));
    hl_destroy(l);
}

Test(hlist, pop_lifo_order) {
    hlist_t(int) l = {};
    hl_add(l, 1);
    hl_add(l, 2);
    hl_add(l, 3);
    cr_assert_eq(hl_pop(l), 3);
    cr_assert_eq(hl_pop(l), 2);
    cr_assert_eq(hl_pop(l), 1);
    cr_assert_eq(hl_size(l), 0);
    hl_destroy(l);
}

Test(hlist, top_lvalue) {
    hlist_t(int) l = {};
    hl_add(l, 10);
    hl_add(l, 20);
    hl_top(l) = 99;
    cr_assert_eq(hl_val(hl_tail(l)), 99);
    hl_destroy(l);
}

Test(hlist, front_lvalue) {
    hlist_t(int) l = {};
    hl_add(l, 10);
    hl_add(l, 20);
    hl_front(l) = 88;
    cr_assert_eq(hl_d(hl_head(l)), 88);
    hl_destroy(l);
}

Test(hlist, forward_and_reverse_traversal) {
    hlist_t(int) l = {};
    hl_add(l, 10);
    hl_add(l, 20);
    hl_add(l, 30);

    int fwd = 0;
    for (hliter_t(l) it = hl_begin(l); it != hl_end(l); it = hl_next(l, it)) {
        fwd = fwd * 100 + hl_val(it);
    }
    cr_assert_eq(fwd, 102030);

    int rev = 0;
    for (hliter_t(l) it = hl_tail(l); it != nullptr; it = hl_prev(l, it)) {
        rev = rev * 100 + hl_val(it);
    }
    cr_assert_eq(rev, 302010);
    hl_destroy(l);
}

Test(hlist, insert_before_null_appends) {
    hlist_t(int) l = {};
    hl_add(l, 1);
    hl_insert_before(l, nullptr, 2);
    cr_assert_eq(hl_front(l), 1);
    cr_assert_eq(hl_top(l), 2);
    hl_destroy(l);
}

Test(hlist, insert_before_head) {
    hlist_t(int) l = {};
    hl_add(l, 20);
    hl_insert_before(l, hl_head(l), 10);
    cr_assert_eq(hl_size(l), 2);
    cr_assert_eq(hl_front(l), 10);
    cr_assert_eq(hl_top(l), 20);
    hl_destroy(l);
}

Test(hlist, insert_before_middle) {
    hlist_t(int) l = {};
    hl_add(l, 10);
    hl_add(l, 30);
    hl_insert_before(l, hl_tail(l), 20);
    cr_assert_eq(hl_val(hl_next(l, hl_head(l))), 20);
    hl_destroy(l);
}

Test(hlist, insert_after_null_prepends) {
    hlist_t(int) l = {};
    hl_add(l, 2);
    hl_insert_after(l, nullptr, 1);
    cr_assert_eq(hl_front(l), 1);
    cr_assert_eq(hl_top(l), 2);
    hl_destroy(l);
}

Test(hlist, insert_after_tail) {
    hlist_t(int) l = {};
    hl_add(l, 10);
    hl_insert_after(l, hl_tail(l), 20);
    cr_assert_eq(hl_size(l), 2);
    cr_assert_eq(hl_front(l), 10);
    cr_assert_eq(hl_top(l), 20);
    hl_destroy(l);
}

Test(hlist, insert_after_middle) {
    hlist_t(int) l = {};
    hl_add(l, 10);
    hl_add(l, 30);
    hl_insert_after(l, hl_head(l), 20);
    cr_assert_eq(hl_val(hl_next(l, hl_head(l))), 20);
    hl_destroy(l);
}

Test(hlist, splice_macros_are_expressions) {
    hlist_t(int) l = {};
    /* Usable inside comma expressions, ternaries, and return/assignment contexts */
    hliter_t(l) n20 = (true ? hl_add(l, 20) : nullptr);
    hliter_t(l) n10 = ((void)0, hl_add_front(l, 10));
    cr_assert_eq(hl_val(n10), 10);
    cr_assert_eq(hl_val(n20), 20);

    /* Chained nested expression: insert 15 before tail, then 17 immediately after 15 */
    hliter_t(l) n17 = hl_insert_after(l, hl_insert_before(l, hl_tail(l), 15), 17);
    cr_assert_eq(hl_val(n17), 17);
    cr_assert_eq(hl_size(l), 4);

    /* Self-referential expression (`hl_add_front(l, hl_pop_front(l))`) */
    hliter_t(l) moved = hl_add(l, hl_pop_front(l));
    cr_assert_eq(hl_val(moved), 10);
    cr_assert_eq(hl_front(l), 15);
    cr_assert_eq(hl_top(l), 10);

    hl_destroy(l);
}

Test(hlist, remove_only_node) {
    hlist_t(int) l = {};
    hl_add(l, 99);
    hl_remove(l, hl_head(l));
    cr_assert_eq(hl_size(l), 0);
    cr_assert_null(hl_head(l));
    cr_assert_null(hl_tail(l));
    hl_destroy(l);
}

Test(hlist, remove_head) {
    hlist_t(int) l = {};
    hl_add(l, 1);
    hl_add(l, 2);
    hl_remove(l, hl_head(l));
    cr_assert_eq(hl_size(l), 1);
    cr_assert_eq(hl_front(l), 2);
    cr_assert_null(hl_prev(l, hl_head(l)));
    hl_destroy(l);
}

Test(hlist, remove_middle) {
    hlist_t(int) l = {};
    hl_add(l, 1);
    hl_add(l, 2);
    hl_add(l, 3);
    hl_remove(l, hl_next(l, hl_head(l)));
    cr_assert_eq(hl_size(l), 2);
    cr_assert_eq(hl_val(hl_next(l, hl_head(l))), 3);
    cr_assert_eq(hl_val(hl_prev(l, hl_tail(l))), 1);
    hl_destroy(l);
}

Test(hlist, remove_tail) {
    hlist_t(int) l = {};
    hl_add(l, 1);
    hl_add(l, 2);
    hl_remove(l, hl_tail(l));
    cr_assert_eq(hl_size(l), 1);
    cr_assert_eq(hl_top(l), 1);
    cr_assert_null(hl_next(l, hl_tail(l)));
    hl_destroy(l);
}

Test(hlist, remove_during_foreach) {
    hlist_t(int) l = {};
    for (int i = 1; i <= 5; ++i) {
        hl_add(l, i);
    }
    hl_foreach(auto it, l) {
        if (hl_val(it) % 2 == 0) {
            hl_remove(l, it);
        }
    }
    cr_assert_eq(hl_size(l), 3);
    hl_destroy(l);
}

Test(hlist, freelist_reuses_unlinked_slot) {
    hlist_t(int) l = {};
    hl_resize(l, 4);
    for (int i = 0; i < 4; ++i) {
        hl_add(l, i);
    }
    hl_remove(l, hl_next(l, hl_head(l)));
    hl_add(l, 99);
    cr_assert_eq(hl_size(l), 4);
    cr_assert_eq(hl_cap(l), 4);
    hl_destroy(l);
}

Test(hlist, resize_preallocates_nodes) {
    hlist_t(int) l = {};
    hl_resize(l, 10);
    cr_assert_eq(hl_cap(l), 10);
    cr_assert_eq(hl_size(l), 0);
    hl_destroy(l);
}

Test(hlist, foreach_empty) {
    hlist_t(int) l = {};
    int visits = 0;
    hl_foreach(auto it, l) {
        (void)it;
        ++visits;
    }
    cr_assert_eq(visits, 0);
}

Test(hlist, foreach_decl_iter) {
    hlist_t(int) l = {};
    hl_add(l, 2);
    hl_add(l, 4);
    hl_add(l, 6);
    int sum = 0;
    hl_foreach(auto it, l) {
        sum += hl_val(it);
    }
    cr_assert_eq(sum, 12);
    hl_destroy(l);
}

Test(hlist, foreach_reuse_iter) {
    hlist_t(int) l = {};
    hl_add(l, 3);
    hl_add(l, 8);
    hliter_t(l) it = nullptr;
    int sum = 0;
    hl_foreach(it, l) {
        sum += hl_val(it);
    }
    cr_assert_eq(sum, 11);
    cr_assert_eq(it, hl_tail(l));
    hl_destroy(l);
}

Test(hlist, foreach_continue) {
    hlist_t(int) l = {};
    hl_add(l, 1);
    hl_add(l, 2);
    hl_add(l, 3);
    int sum = 0;
    hl_foreach(auto it, l) {
        if (hl_val(it) == 2) {
            continue;
        }
        sum += hl_val(it);
    }
    cr_assert_eq(sum, 4);
    hl_destroy(l);
}

Test(hlist, foreach_break) {
    hlist_t(int) l = {};
    hl_add(l, 1);
    hl_add(l, 2);
    hl_add(l, 3);
    int sum = 0;
    hl_foreach(auto it, l) {
        if (hl_val(it) == 3) {
            break;
        }
        sum += hl_val(it);
    }
    cr_assert_eq(sum, 3);
    hl_destroy(l);
}

Test(hlist, foreach_nested) {
    hlist_t(int) a = {};
    hlist_t(int) b = {};
    hl_add(a, 2);
    hl_add(a, 3);
    hl_add(b, 10);
    hl_add(b, 20);
    int sum = 0;
    hl_foreach(auto ia, a) {
        hl_foreach(auto ib, b) {
            sum += hl_val(ia) * hl_val(ib);
        }
    }
    cr_assert_eq(sum, 150);
    hl_destroy(a);
    hl_destroy(b);
}

Test(hlist, foreach_dangling_else) {
    hlist_t(int) l = {};
    hl_add(l, 1);
    bool cond = false;
    int branch = 0;
    if (cond)
        hl_foreach(auto it, l) { branch += hl_val(it); }
    else
        branch = 66;
    cr_assert_eq(branch, 66);
    hl_destroy(l);
}

Test(hlist, single_evaluation_of_arguments) {
    typedef hlist_t(int) int_list_t;
    int_list_t arr[4] = {};
    size_t c = 0, cap_arg = 4;
    int val = 10;

    hl_resize(arr[c++], cap_arg++);
    cr_assert_eq(c, 1);
    cr_assert_eq(cap_arg, 5);

    c = 0;
    (void)hl_add(arr[c++], val++);
    cr_assert_eq(c, 1);
    cr_assert_eq(val, 11);

    c = 0;
    (void)hl_add_front(arr[c++], val++);
    cr_assert_eq(c, 1);
    cr_assert_eq(val, 12);

    c = 0;
    hliter_t(arr[0]) h = hl_head(arr[c++]);
    cr_assert_eq(c, 1);

    c = 0;
    hliter_t(arr[0]) t = hl_tail(arr[c++]);
    cr_assert_eq(c, 1);

    c = 0;
    size_t p_eval = 0;
    hliter_t(arr[0]) pos_arr[2] = {h, t};
    (void)hl_insert_before(arr[c++], pos_arr[p_eval++], val++);
    cr_assert_eq(c, 1);
    cr_assert_eq(p_eval, 1);
    cr_assert_eq(val, 13);

    c = 0;
    (void)hl_insert_after(arr[c++], pos_arr[p_eval++], val++);
    cr_assert_eq(c, 1);
    cr_assert_eq(p_eval, 2);
    cr_assert_eq(val, 14);

    c = 0;
    hl_front(arr[c++]) += 1;
    cr_assert_eq(c, 1);

    c = 0;
    hl_top(arr[c++]) += 2;
    cr_assert_eq(c, 1);

    c = 0;
    int visits = 0;
    hl_foreach(auto it, arr[c++]) {
        (void)it;
        ++visits;
    }
    cr_assert_eq(c, 1);
    cr_assert_eq(visits, 4);

    c = 0;
    hliter_t(arr[0]) mid = hl_next(arr[0], hl_head(arr[0]));
    size_t it_eval = 0;
    hliter_t(arr[0]) rm_arr[2] = {mid, nullptr};
    hl_remove(arr[c++], rm_arr[it_eval++]);
    cr_assert_eq(c, 1);
    cr_assert_eq(it_eval, 1);

    c = 0;
    (void)hl_pop(arr[c++]);
    cr_assert_eq(c, 1);

    c = 0;
    (void)hl_pop_front(arr[c++]);
    cr_assert_eq(c, 1);

    c = 0;
    hl_clear(arr[c++]);
    cr_assert_eq(c, 1);

    c = 0;
    hl_destroy(arr[c++]);
    cr_assert_eq(c, 1);
}

Test(hlist, assert_pop_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hlist_t(int) l = {};
    (void)hl_pop(l);
}

Test(hlist, assert_pop_front_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hlist_t(int) l = {};
    (void)hl_pop_front(l);
}

Test(hlist, assert_top_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hlist_t(int) l = {};
    (void)hl_top(l);
}

Test(hlist, assert_front_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hlist_t(int) l = {};
    (void)hl_front(l);
}

Test(hlist, assert_next_null, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hlist_t(int) l = {};
    hliter_t(l) it = nullptr;
    (void)hl_next(l, it);
}

Test(hlist, assert_prev_null, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hlist_t(int) l = {};
    hliter_t(l) it = nullptr;
    (void)hl_prev(l, it);
}

Test(hlist, assert_val_null, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hlist_t(int) l = {};
    hliter_t(l) it = nullptr;
    (void)hl_val(it);
}

Test(hlist, assert_remove_null, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hlist_t(int) l = {};
    hl_add(l, 1);
    hliter_t(l) it = nullptr;
    hl_remove(l, it);
}

Test(hlist, assert_remove_empty, .signal = SIGABRT, .init = cr_redirect_stderr) {
    hlist_t(int) l = {};
    hl_add(l, 1);
    hliter_t(l) stale = hl_head(l);
    hl_clear(l);
    hl_remove(l, stale);
}

// --- @STRESS-TEST

/* Random walk cursor splice/unlink torture against a flat array oracle:
 * walks k steps from either head or tail, randomly inserts before/after cursor (including
 * across backing-vector reallocations!), removes arbitrary interior/boundary nodes, pops ends,
 * mutates front/top/cursor, sweeps with `hl_foreach` deleting matching predicates, and
 * cross-checks both forward (`hl_next`) and reverse (`hl_prev`) chains against the oracle. */
Test(hlist, stress_random_cursor_splice_oracle) {
    enum { MAX_N = 512 };
    hlist_t(int) l = {};
    int ref[MAX_N] = {};
    size_t ref_n = 0;

    uint32_t rng = 0xCAFEBABEU;

    for (int step = 0; step < 5000; ++step) {
        uint32_t op = next_rng(&rng) % 10U;
        int val = (int)(next_rng(&rng) & 0xFFFFU) - 32768;

        switch (op) {
            case 0:
                if (ref_n < MAX_N) {
                    hl_add(l, val);
                    ref[ref_n++] = val;
                }
                break;
            case 1:
                if (ref_n < MAX_N) {
                    hl_add_front(l, val);
                    memmove(ref + 1, ref, ref_n * sizeof(int));
                    ref[0] = val;
                    ++ref_n;
                }
                break;
            case 2:
                if (ref_n > 0) {
                    cr_assert_eq(hl_pop(l), ref[--ref_n]);
                }
                break;
            case 3:
                if (ref_n > 0) {
                    int got = hl_pop_front(l);
                    cr_assert_eq(got, ref[0]);
                    --ref_n;
                    memmove(ref, ref + 1, ref_n * sizeof(int));
                }
                break;
            case 4:
                /* Insert before kth element (or nullptr) */
                if (ref_n < MAX_N) {
                    size_t k = next_rng(&rng) % (ref_n + 1U);
                    hliter_t(l) pos = hl_head(l);
                    for (size_t i = 0; i < k; ++i) {
                        pos = hl_next(l, pos);
                    }
                    hl_insert_before(l, pos, val);
                    memmove(ref + k + 1, ref + k, (ref_n - k) * sizeof(int));
                    ref[k] = val;
                    ++ref_n;
                }
                break;
            case 5:
                /* Insert after kth element walked backward from tail (or nullptr) */
                if (ref_n < MAX_N) {
                    if (ref_n == 0 || (next_rng(&rng) & 7U) == 0U) {
                        hl_insert_after(l, nullptr, val);
                        memmove(ref + 1, ref, ref_n * sizeof(int));
                        ref[0] = val;
                        ++ref_n;
                    } else {
                        size_t k = next_rng(&rng) % ref_n;
                        hliter_t(l) pos = hl_tail(l);
                        for (size_t i = 0; i < (ref_n - 1U - k); ++i) {
                            pos = hl_prev(l, pos);
                        }
                        hl_insert_after(l, pos, val);
                        memmove(ref + k + 2, ref + k + 1, (ref_n - k - 1U) * sizeof(int));
                        ref[k + 1U] = val;
                        ++ref_n;
                    }
                }
                break;
            case 6:
                /* Unlink random kth node */
                if (ref_n > 0) {
                    size_t k = next_rng(&rng) % ref_n;
                    hliter_t(l) pos = hl_head(l);
                    for (size_t i = 0; i < k; ++i) {
                        pos = hl_next(l, pos);
                    }
                    cr_assert_eq(hl_val(pos), ref[k]);
                    hl_remove(l, pos);
                    memmove(ref + k, ref + k + 1, (ref_n - k - 1U) * sizeof(int));
                    --ref_n;
                }
                break;
            case 7:
                /* Sweep and delete nodes matching random low-bit mask during hl_foreach */
                {
                    int target_mod = (int)(next_rng(&rng) & 7U);
                    hliter_t(l) it = nullptr;
                    hl_foreach(it, l) {
                        if ((hl_val(it) & 7) == target_mod) {
                            hl_remove(l, it);
                        }
                    }
                    size_t dst = 0;
                    for (size_t src = 0; src < ref_n; ++src) {
                        if ((ref[src] & 7) != target_mod) {
                            ref[dst++] = ref[src];
                        }
                    }
                    ref_n = dst;
                }
                break;
            case 8:
                if (ref_n > 0) {
                    hl_front(l) ^= val;
                    ref[0] ^= val;
                    hl_top(l) += 13;
                    ref[ref_n - 1U] += 13;
                }
                break;
            case 9:
                if ((next_rng(&rng) & 31U) == 0U) {
                    if (next_rng(&rng) & 1U) {
                        hl_clear(l);
                    } else {
                        hl_destroy(l);
                    }
                    ref_n = 0;
                }
                break;
        }

        cr_assert_eq(hl_size(l), ref_n);
        if ((step & 63) == 0) {
            /* Full bidirectional link integrity verification */
            size_t idx = 0;
            for (hliter_t(l) it = hl_begin(l); it != hl_end(l); it = hl_next(l, it)) {
                cr_assert_eq(hl_val(it), ref[idx++]);
            }
            cr_assert_eq(idx, ref_n);

            for (hliter_t(l) it = hl_tail(l); it != nullptr; it = hl_prev(l, it)) {
                cr_assert_eq(hl_val(it), ref[--idx]);
            }
            cr_assert_eq(idx, 0);
        }
    }

    hl_destroy(l);
}

/* Josephus / musical-chairs node ping-pong between two lists:
 * rotates elements front<->back, splices removed victims from list A into random positions
 * of list B while freelist slots recycle heavily, then drains and verifies conserved checksum. */
Test(hlist, stress_dual_list_josephus_shuffle) {
    hlist_t(int64_t) a = {};
    hlist_t(int64_t) b = {};
    int64_t expected_sum = 0;

    for (int64_t i = 1; i <= 300; ++i) {
        int64_t v = i * 101LL - 5000LL;
        hl_add(a, v);
        expected_sum += v;
    }

    uint32_t rng = 0x8BADF00DU;
    for (int round = 0; round < 2500; ++round) {
        if (hl_size(a) > 0) {
            /* Rotate a few times */
            uint32_t spins = next_rng(&rng) % 5U;
            for (uint32_t s = 0; s < spins; ++s) {
                if (next_rng(&rng) & 1U) {
                    hl_add(a, hl_pop_front(a));
                } else {
                    hl_add_front(a, hl_pop(a));
                }
            }
            /* Pluck a victim and drop into b */
            hliter_t(a) cur = hl_head(a);
            uint32_t hop = next_rng(&rng) % (uint32_t)hl_size(a);
            for (uint32_t h = 0; h < hop; ++h) {
                cur = hl_next(a, cur);
            }
            int64_t v = hl_val(cur);
            hl_remove(a, cur);
            if (next_rng(&rng) & 1U) {
                hl_insert_before(b, hl_head(b), v);
            } else {
                hl_insert_after(b, hl_tail(b), v);
            }
        }

        if (hl_size(b) > 20 && (next_rng(&rng) % 3U) == 0U) {
            /* Spill half of b back into a */
            size_t spill = hl_size(b) / 2U;
            for (size_t i = 0; i < spill; ++i) {
                hl_add(a, hl_pop_front(b));
            }
        }
    }

    cr_assert_eq(hl_size(a) + hl_size(b), 300);
    int64_t actual_sum = 0;
    hl_foreach(auto it, a) {
        actual_sum += hl_val(it);
    }
    hl_foreach(auto it, b) {
        actual_sum += hl_val(it);
    }
    cr_assert_eq(actual_sum, expected_sum);

    hl_destroy(a);
    hl_destroy(b);
}
