#include "hvec.h"

// --- @FAIL-TEST

int main(void) {
    hvec_t(int) v = {};
    hv_add(v, "wrong-type");
    return 0;
}
