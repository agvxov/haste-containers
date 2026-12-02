#include "hstack.h"

// --- @FAIL-TEST

int main(void) {
    hstack_t(int, 4) s = {};
    hs_add(s, "wrong-type");
    return 0;
}
