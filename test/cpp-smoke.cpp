#include <cassert>
#include <cstdint>
#include <cstring>

#include "haste.h"
#include "cpp-smoke.hpp"

// --- @SMOKE-TEST

int main() {
    /* hvec */
    hvec_t(int) v = {};
    hv_resize(v, 8);
    hv_add(v, 10);
    hv_add(v, 20);
    hv_a(v, 4) = 50;
    assert(hv_size(v) == 5);
    assert(hv_A(v, 0) == 10);
    assert(hv_top(v) == 50);
    int v_sum = 0;
    hv_foreach(auto i, v) {
        v_sum += hv_A(v, i);
    }
    hviter_t vi = 0;
    hv_foreach(vi, v) {
        v_sum += hv_A(v, vi);
    }
    assert(v_sum == 160);
    (void)hv_pop(v);
    hv_destroy(v);

    /* hstack */
    hstack_t(int, 4) s = {};
    hs_add(s, 3);
    hs_add(s, 7);
    hsiter_t si = 0;
    int s_sum = 0;
    hs_foreach(si, s) {
        s_sum += hs_A(s, si);
    }
    assert(s_sum == 10);
    assert(hs_size(s) == 2);
    assert(hs_cap(s) == 4);
    assert(hs_pop(s) == 7);
    hs_clear(s);

    /* hringbuffer */
    hringbuffer_t(int, 3) rb = {};
    hrb_add(rb, 1);
    hrb_add(rb, 2);
    hrb_add(rb, 3);
    hrb_add(rb, 4);
    hrbiter_t rbi = 0;
    int rb_sum = 0;
    hrb_foreach(rbi, rb) {
        rb_sum += hrb_A(rb, rbi);
    }
    assert(rb_sum == 9);
    assert(hrb_full(rb));
    assert(hrb_front(rb) == 2);
    assert(hrb_top(rb) == 4);
    assert(hrb_pop(rb) == 2);
    hrb_clear(rb);

    /* hlist */
    hlist_t(int) l = {};
    hl_add(l, 1);
    hl_add(l, 2);
    hl_add_front(l, 0);
    assert(hl_size(l) == 3);
    hliter_t(l) li = nullptr;
    hl_foreach(li, l) {
        if (hl_val(li) == 1) {
            hl_remove(l, li);
        }
    }
    assert(hl_pop(l) == 2);
    assert(hl_pop_front(l) == 0);
    hl_destroy(l);

    /* hmap */
    hmap_t(const char *, int) m = {};
    hm_a(m, "one") = 1;
    hm_add(m, "two", 2);
    assert(hm_exists(m, "one"));
    assert(hm_A(m, "two") == 2);
    assert(hm_remove_key(m, "one"));
    int m_count = 0;
    hmiter_t mi = 0;
    hm_foreach(mi, m) {
        assert(std::strcmp(hm_key(m, mi), "two") == 0);
        assert(hm_val(m, mi) == 2);
        ++m_count;
    }
    assert(m_count == 1);
    hm_destroy(m);

    /* hset */
    hset_t(uint64_t) set = {};
    hset_add(set, 42ULL);
    assert(hset_exists(set, 42ULL));
    hsetiter_t seti = 0;
    uint64_t set_acc = 0;
    hset_foreach(seti, set) {
        set_acc += hset_key(set, seti);
    }
    assert(set_acc == 42ULL);
    assert(hset_remove_key(set, 42ULL));
    hset_destroy(set);

    assert(run_cpp_smoke_other_tu() == 0);
    return 0;
}
