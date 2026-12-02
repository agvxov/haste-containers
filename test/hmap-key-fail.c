#include "hmap.h"

// --- @FAIL-TEST

int main(void) {
    hmap_t(int, int) m = {};
    hm_a(m, "wrong-key-type") = 1;
    return 0;
}
