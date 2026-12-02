#include "hringbuffer.h"

// --- @FAIL-TEST

int main(void) {
    hringbuffer_t(int, 4) rb = {};
    hrb_add(rb, "wrong-type");
    return 0;
}
