#include "quirewise/font/font.h"
#include <stdio.h>
int main(void) {
    QwfOutline outline;
    outline.x = NULL; outline.y = NULL; outline.on_curve = NULL; outline.contour_end = NULL;
    qwf_outline_free(&outline);
    printf("Quirewise Font %s ABI %u; default units=%u\n",
           qwf_version_string(), qwf_abi_version(), (unsigned)qwf_truetype_units_per_em(NULL, 0u));
    return 0;
}
