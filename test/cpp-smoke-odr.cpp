#include <cstdint>

#include "haste.h"
#include "cpp-smoke.hpp"

// --- @SMOKE-TEST

int run_cpp_smoke_other_tu() {
    hmap_t(int32_t, double) m = {};
    hm_a(m, 5) = 2.5;
    bool ok = hm_exists(m, 5) && hm_A(m, 5) == 2.5;
    hm_destroy(m);

    hset_t(const char *) s = {};
    hset_add(s, "odr-check");
    ok = ok && hset_exists(s, "odr-check");
    hset_destroy(s);

    return ok ? 0 : 1;
}
