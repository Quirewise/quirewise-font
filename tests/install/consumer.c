#include "quirewise/font/font.h"
#include <stdio.h>
int main(void) {
    QwfOutline o = {0};
    if (qwf_abi_version() != 1u || qwf_truetype_units_per_em(NULL, 0u) != 1000u) return 1;
    if (qwf_truetype_gid_for_code(NULL, 0u, 'A') != 0u) return 2;
    qwf_outline_free(&o);
    printf("font installed C consumer ok: %s\n", qwf_version_string());
    return 0;
}
