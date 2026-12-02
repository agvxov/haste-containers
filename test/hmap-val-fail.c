#include "hmap.h"

// --- @FAIL-TEST

int main(void) {
    hmap_t(const char *, int) m = {};
    hm_a(m, "key") = "wrong-value-type";
    return 0;
}
