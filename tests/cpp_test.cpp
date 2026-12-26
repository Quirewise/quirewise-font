#include "quirewise/font/font.h"
#include <cstdio>
int main() {
    if (qwf_abi_version() != 1u || qwf_truetype_units_per_em(nullptr, 0) != 1000u) return 1;
    std::printf("font C++ consumer ok: %s\n", qwf_version_string());
    return 0;
}
