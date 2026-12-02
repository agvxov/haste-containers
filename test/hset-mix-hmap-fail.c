#include "hset.h"

// --- @FAIL-TEST

int main(void) {
    /* hset_t and hmap_t have distinct type-guard fields and must never mix */
    hset_t(int) s = {};
    hm_add(s, 1, 2);
    return 0;
}
