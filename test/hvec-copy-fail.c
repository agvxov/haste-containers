#include "hvec.h"

// --- @FAIL-TEST

int main(void) {
    hvec_t(int) vd = {};
    hvec_t(double) vs = {};
    hv_copy(vd, vs);
    return 0;
}
