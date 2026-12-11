#include <stdio.h>
#include "types.h"

int main(void) {
    gps_fix_t f;
    f.lat_e6 = -6890000;
    printf("%ld\n", (long)f.lat_e6);
    return 0;
}