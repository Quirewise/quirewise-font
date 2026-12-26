#include "quirewise/font/font.h"
#include <stdio.h>
#include <string.h>

static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { failures++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

int main(void) {
    static const char *names[15] = {NULL, "Helvetica", "Helvetica-Bold",
        "Helvetica-Oblique", "Helvetica-BoldOblique", "Times-Roman",
        "Times-Bold", "Times-Italic", "Times-BoldItalic", "Courier",
        "Courier-Bold", "Courier-Oblique", "Courier-BoldOblique", "Symbol",
        "ZapfDingbats"};
    int i;
    uint32_t u = 0u;
    CHECK(QWF_STD14_COUNT == 15 && QWF_STD14_NONE == 0 && QWF_STD14_SYMBOL == 13);
    CHECK(qwf_std14_identify(NULL, NULL) == QWF_STD14_NONE);
    CHECK(qwf_std14_identify("NotAFont", NULL) == QWF_STD14_NONE);
    CHECK(qwf_std14_identify("ABCDEF+Helvetica", NULL) == QWF_STD14_HELVETICA);
    CHECK(qwf_std14_identify("times-bolditalic", NULL) == QWF_STD14_TIMES_BOLD_ITALIC);
    CHECK(qwf_std14_identify("Courier,Bold", NULL) == QWF_STD14_COURIER_BOLD);
    CHECK(qwf_std14_identify(NULL, "Symbol") == QWF_STD14_SYMBOL);
    CHECK(qwf_std14_identify(NULL, "ZapfDingbats") == QWF_STD14_ZAPF_DINGBATS);
    for (i = 1; i < 15; i++) {
        QwfStd14Font f = (QwfStd14Font)i;
        CHECK(qwf_std14_identify(names[i], NULL) == f);
        CHECK(strcmp(qwf_std14_canonical_name(f), names[i]) == 0);
        CHECK(qwf_std14_family(f) != NULL);
        CHECK(qwf_std14_weight(f) == 400 || qwf_std14_weight(f) == 700);
        CHECK((qwf_std14_is_symbolic(f) != 0) == (i >= 13));
        CHECK((qwf_std14_is_text(f) != 0) == (i < 13));
        CHECK(qwf_std14_host_family(f, 0u) == NULL || qwf_std14_host_family(f, 0u)[0] != '\0');
    }
    CHECK(qwf_std14_identify(NULL, NULL) == QWF_STD14_NONE);
    CHECK(qwf_std14_canonical_name(QWF_STD14_NONE) == NULL);
    CHECK(qwf_std14_family(QWF_STD14_NONE) == NULL);
    CHECK(qwf_std14_is_symbolic(QWF_STD14_NONE) == 0);
    CHECK(qwf_std14_is_text(QWF_STD14_NONE) == 0);
    CHECK(qwf_std14_weight(QWF_STD14_NONE) == 0);
    CHECK(qwf_std14_italic(QWF_STD14_NONE) == 0);
    CHECK(qwf_std14_monospace(QWF_STD14_NONE) == 0);
    CHECK(qwf_std14_serif(QWF_STD14_NONE) == 0);
    CHECK(qwf_std14_replacement_builtin(QWF_STD14_NONE) == NULL);
    CHECK(qwf_std14_host_family(QWF_STD14_NONE, 0u) == NULL);
    CHECK(qwf_std14_afm_width(QWF_STD14_NONE, 'A') == 0u);
    CHECK(qwf_std14_symbol_unicode(QWF_STD14_NONE, 0x61u, &u) == 0);
    CHECK(qwf_std14_symbol_name(QWF_STD14_NONE, 0x61u) == NULL);

    CHECK(qwf_std14_weight(QWF_STD14_HELVETICA_BOLD) == 700);
    CHECK(qwf_std14_italic(QWF_STD14_HELVETICA_OBLIQUE) == 1);
    CHECK(qwf_std14_monospace(QWF_STD14_COURIER) == 1);
    CHECK(qwf_std14_serif(QWF_STD14_TIMES_ROMAN) == 1);
    CHECK(strcmp(qwf_std14_family(QWF_STD14_TIMES_BOLD), "Times") == 0);
    CHECK(strcmp(qwf_std14_replacement_builtin(QWF_STD14_HELVETICA), "noto-sans") == 0);
    CHECK(qwf_std14_replacement_builtin(QWF_STD14_ZAPF_DINGBATS) == NULL);
    CHECK(strcmp(qwf_std14_host_family(QWF_STD14_HELVETICA, 1u), "Arial") == 0);
    CHECK(qwf_std14_host_family(QWF_STD14_HELVETICA, 3u) == NULL);
    CHECK(qwf_std14_host_family(QWF_STD14_SYMBOL, 0u) == NULL);

    CHECK(qwf_std14_afm_width(QWF_STD14_HELVETICA, ' ') == 278u);
    CHECK(qwf_std14_afm_width(QWF_STD14_HELVETICA, 'A') == 667u);
    CHECK(qwf_std14_afm_width(QWF_STD14_HELVETICA, 31u) == 0u);
    CHECK(qwf_std14_afm_width(QWF_STD14_HELVETICA, 127u) == 0u);
    CHECK(qwf_std14_afm_width(QWF_STD14_COURIER, ' ') == 600u);
    CHECK(qwf_std14_afm_width(QWF_STD14_COURIER, '~') == 600u);
    CHECK(qwf_std14_afm_width(QWF_STD14_SYMBOL, 0x61u) != 0u);
    CHECK(qwf_std14_symbol_unicode(QWF_STD14_SYMBOL, 0x61u, &u) == 1 && u == 0x03B1u);
    CHECK(strcmp(qwf_std14_symbol_name(QWF_STD14_SYMBOL, 0x61u), "alpha") == 0);
    CHECK(qwf_std14_symbol_unicode(QWF_STD14_SYMBOL, 31u, &u) == 0);
    CHECK(qwf_std14_symbol_unicode(QWF_STD14_ZAPF_DINGBATS, 0x20u, &u) == 1);
    CHECK(qwf_std14_symbol_name(QWF_STD14_ZAPF_DINGBATS, 0x20u) != NULL);
    CHECK(qwf_std14_symbol_name(QWF_STD14_HELVETICA, 0x61u) == NULL);
    CHECK(qwf_std14_symbol_name(QWF_STD14_SYMBOL, 300u) == NULL);
    {
        uint32_t code = 77u;
        size_t k;
        int round = 1;
        static const QwfStd14Font symbol_fonts[2] = {QWF_STD14_SYMBOL,
                                                     QWF_STD14_ZAPF_DINGBATS};
        CHECK(qwf_std14_symbol_code(QWF_STD14_SYMBOL, 0x03B1u, &code) == 1 &&
              code == 0x61u);
        code = 77u;
        CHECK(qwf_std14_symbol_code(QWF_STD14_SYMBOL, 0x1F600u, &code) == 0 &&
              code == 77u);
        CHECK(qwf_std14_symbol_code(QWF_STD14_SYMBOL, 0u, &code) == 0 &&
              qwf_std14_symbol_code(QWF_STD14_HELVETICA, 0x03B1u, &code) == 0 &&
              code == 77u);
        CHECK(qwf_std14_symbol_code(QWF_STD14_SYMBOL, 0x03B1u, NULL) == 1);
        /* `u` holds the Unicode of ZapfDingbats code 0x20 from above. */
        code = 77u;
        CHECK(qwf_std14_symbol_code(QWF_STD14_ZAPF_DINGBATS, u, &code) == 1 &&
              code >= 32u && code <= 255u);
        for (k = 0u; k < 2u; ++k) {
            uint32_t c;
            for (c = 32u; c <= 255u; ++c) {
                uint32_t first = 0u, back = 0u, again = 0u;
                if (qwf_std14_symbol_unicode(symbol_fonts[k], c, &first) ==
                    0) {
                    continue;
                }
                if (qwf_std14_symbol_code(symbol_fonts[k], first, &back) !=
                        1 ||
                    qwf_std14_symbol_unicode(symbol_fonts[k], back, &again) !=
                        1 ||
                    again != first || back > c) {
                    round = 0;
                }
            }
        }
        CHECK(round == 1);
    }
    {
        uint32_t code = 77u;
        size_t k;
        int round = 1;
        static const QwfStd14Font symbol_fonts[2] = {QWF_STD14_SYMBOL,
                                                     QWF_STD14_ZAPF_DINGBATS};
        CHECK(qwf_std14_symbol_code_by_name(QWF_STD14_SYMBOL, "alpha",
                                            &code) == 1 &&
              code == 0x61u);
        code = 77u;
        CHECK(qwf_std14_symbol_code_by_name(QWF_STD14_SYMBOL, "no-such-glyph",
                                            &code) == 0 &&
              code == 77u);
        CHECK(qwf_std14_symbol_code_by_name(QWF_STD14_SYMBOL, "", &code) ==
                  0 &&
              qwf_std14_symbol_code_by_name(QWF_STD14_SYMBOL, NULL, &code) ==
                  0 &&
              qwf_std14_symbol_code_by_name(QWF_STD14_HELVETICA, "alpha",
                                            &code) == 0 &&
              code == 77u);
        CHECK(qwf_std14_symbol_code_by_name(QWF_STD14_SYMBOL, "alpha", NULL) ==
              1);
        for (k = 0u; k < 2u; ++k) {
            uint32_t c;
            for (c = 32u; c <= 255u; ++c) {
                const char *nm = qwf_std14_symbol_name(symbol_fonts[k], c);
                uint32_t back = 0u;
                if (nm == NULL) continue;
                if (qwf_std14_symbol_code_by_name(symbol_fonts[k], nm,
                                                 &back) != 1) {
                    round = 0;
                } else {
                    const char *again =
                        qwf_std14_symbol_name(symbol_fonts[k], back);
                    if (again == NULL || strcmp(again, nm) != 0 || back > c) {
                        round = 0;
                    }
                }
            }
        }
        CHECK(round == 1);
    }
    {
        size_t k;
        int ok = 1;
        uint32_t zu = 0u;
        static const QwfStd14Font symbol_fonts[2] = {QWF_STD14_SYMBOL,
                                                     QWF_STD14_ZAPF_DINGBATS};
        CHECK(strcmp(qwf_std14_symbol_name_by_unicode(QWF_STD14_SYMBOL,
                                                      0x03B1u),
                     "alpha") == 0);
        CHECK(qwf_std14_symbol_name_by_unicode(QWF_STD14_SYMBOL, 0x1F600u) ==
                  NULL &&
              qwf_std14_symbol_name_by_unicode(QWF_STD14_SYMBOL, 0u) ==
                  NULL &&
              qwf_std14_symbol_name_by_unicode(QWF_STD14_HELVETICA,
                                               0x03B1u) == NULL);
        /* ZapfDingbats code 0x20's Unicode resolves to that code's name
         * (or to an equal-named lowest duplicate). */
        CHECK(qwf_std14_symbol_unicode(QWF_STD14_ZAPF_DINGBATS, 0x20u,
                                       &zu) == 1 &&
              qwf_std14_symbol_name_by_unicode(QWF_STD14_ZAPF_DINGBATS, zu) !=
                  NULL);
        for (k = 0u; k < 2u; ++k) {
            uint32_t cc, uu = 0u;
            for (cc = 32u; cc <= 255u; ++cc) {
                const char *nm = qwf_std14_symbol_name(symbol_fonts[k], cc);
                if (nm == NULL) continue;
                if (qwf_std14_symbol_unicode(symbol_fonts[k], cc, &uu) != 1 ||
                    qwf_std14_symbol_name_by_unicode(symbol_fonts[k], uu) ==
                        NULL) {
                    ok = 0;
                }
            }
        }
        CHECK(ok == 1);
        /* Consistency with the documented lowest-code rule. */
        ok = 1;
        for (k = 0u; k < 2u; ++k) {
            uint32_t cc, uu = 0u, back = 0u;
            for (cc = 32u; cc <= 255u; ++cc) {
                const char *nm = qwf_std14_symbol_name(symbol_fonts[k], cc);
                const char *sn;
                if (nm == NULL) continue;
                if (qwf_std14_symbol_unicode(symbol_fonts[k], cc, &uu) != 1 ||
                    qwf_std14_symbol_code(symbol_fonts[k], uu, &back) != 1) {
                    ok = 0;
                    continue;
                }
                sn = qwf_std14_symbol_name(symbol_fonts[k], back);
                if (sn == NULL ||
                    strcmp(qwf_std14_symbol_name_by_unicode(symbol_fonts[k],
                                                            uu),
                           sn) != 0) {
                    ok = 0;
                }
            }
        }
        CHECK(ok == 1);
    }
    if (failures) { fprintf(stderr, "standard14_test: %d failures/%d checks\n", failures, checks); return 1; }
    printf("standard14_test: %d checks passed\n", checks);
    return 0;
}
