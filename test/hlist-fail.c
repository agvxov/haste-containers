#include "hlist.h"

// --- @FAIL-TEST

int main(void) {
    hlist_t(int) l = {};
    hl_add(l, "wrong-type");
    return 0;
}
