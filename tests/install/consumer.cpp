#include "quirewise/font/font.h"
#include <cstdio>
int main() {
    if (qwf_abi_version() != 1u) return 1;
    std::printf("font installed C++ consumer ok: %s\n", qwf_version_string());
    return 0;
}
