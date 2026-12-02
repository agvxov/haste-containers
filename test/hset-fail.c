#include "hset.h"

// --- @FAIL-TEST

int main(void) {
    hset_t(int) s = {};
    hset_add(s, "wrong-key-type");
    return 0;
}
