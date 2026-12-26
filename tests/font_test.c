#include "quirewise/font/font.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { failures++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void w16(uint8_t *p, size_t off, unsigned v) {
    p[off] = (uint8_t)(v >> 8); p[off + 1u] = (uint8_t)v;
}
static void w32(uint8_t *p, size_t off, unsigned v) {
    p[off] = (uint8_t)(v >> 24); p[off + 1u] = (uint8_t)(v >> 16);
    p[off + 2u] = (uint8_t)(v >> 8); p[off + 3u] = (uint8_t)v;
}
static void i16(uint8_t *p, size_t off, int v) { w16(p, off, (unsigned)(v & 0xffff)); }
static void table_record(uint8_t *font, size_t index, const char *tag,
                         size_t offset, size_t length) {
    size_t r = 12u + index * 16u;
    memcpy(font + r, tag, 4u);
    w32(font, r + 4u, 1u); /* checksum unused by the API */
    w32(font, r + 8u, (unsigned)offset);
    w32(font, r + 12u, (unsigned)length);
}

/* Builds a tiny sfnt: cmap A/B => gid1/2; gid1 triangle, gid2 empty contours,
 * gid3 composite of three translated copies (including a skipped 2x2 record). */
static size_t build_font(uint8_t *font) {
    size_t base = 128u, cmap = base, glyf, head, hhea, hmtx, loca;
    size_t glyph2, glyph3;
    memset(font, 0, 1024u);
    w32(font, 0u, 0x00010000u);
    w16(font, 4u, 6u);
    glyph2 = 30u; glyph3 = 40u;
    /* glyf */
    glyf = base + 64u; /* cmap at base length 44, aligned to 64 */
    {
        uint8_t *g = font + glyf;
        i16(g, 0u, 1); i16(g, 2u, 0); i16(g, 4u, 0); i16(g, 6u, 100); i16(g, 8u, 100);
        w16(g, 10u, 2u); w16(g, 12u, 0u);
        g[14] = 0x01u; g[15] = 0x01u; g[16] = 0x01u;
        i16(g, 17u, 0); i16(g, 19u, 100); i16(g, 21u, -50);
        i16(g, 23u, 0); i16(g, 25u, 0); i16(g, 27u, 100);
        /* padding at 29 */
        g[glyph2] = 0; g[glyph2 + 1u] = 0; /* contours=0, rest header zero */
        {
            uint8_t *c = g + glyph3; size_t p = 0u;
            i16(c, 0u, -1); w16(c, 10u, 0x0023u); w16(c, 12u, 1u); i16(c, 14u, 10); i16(c, 16u, 20);
            w16(c, 18u, 0x0023u); w16(c, 20u, 1u); i16(c, 22u, 100); i16(c, 24u, 0);
            w16(c, 26u, 0x0083u); w16(c, 28u, 1u); i16(c, 30u, -5); i16(c, 32u, -5);
            memset(c + 34u, 0, 8u); /* skipped 2x2 transform payload */
            (void)p;
        }
    }
    /* loca: 5 uint16 offsets /2 for gids 0..3 */
    loca = 380u;
    w16(font, loca + 0u, 0u); w16(font, loca + 2u, 0u);
    w16(font, loca + 4u, (unsigned)(glyph2 / 2u));
    w16(font, loca + 6u, (unsigned)(glyph3 / 2u));
    w16(font, loca + 8u, (unsigned)((glyph3 + 42u) / 2u));
    /* head */
    head = 276u;
    w32(font, head, 0x00010000u); w16(font, head + 18u, 1000u);
    i16(font, head + 40u, 100); i16(font, head + 42u, 100);
    w16(font, head + 50u, 0u); /* short loca */
    /* hhea: 36 bytes, numberOfHMetrics at +34 = 2 */
    hhea = 332u; w16(font, hhea + 34u, 2u);
    /* hmtx: 2 long metrics */
    hmtx = 368u; w16(font, hmtx, 500u); w16(font, hmtx + 4u, 700u);
    /* cmap at base: one Windows Unicode BMP format 4 subtable at +12 */
    w16(font, cmap, 0u); w16(font, cmap + 2u, 1u);
    w16(font, cmap + 4u, 3u); w16(font, cmap + 6u, 1u); w32(font, cmap + 8u, 12u);
    {
        uint8_t *s = font + cmap + 12u;
        w16(s, 0u, 4u); w16(s, 2u, 32u); w16(s, 4u, 0u);
        w16(s, 6u, 4u); w16(s, 8u, 4u); w16(s, 10u, 1u); w16(s, 12u, 0u);
        w16(s, 14u, 66u); w16(s, 16u, 0xFFFFu); /* endCode */
        w16(s, 18u, 0u);                         /* reservedPad */
        w16(s, 20u, 65u); w16(s, 22u, 0xFFFFu); /* startCode */
        w16(s, 24u, (unsigned)(-64 & 0xffff)); w16(s, 26u, 1u); /* idDelta */
        w16(s, 28u, 0u); w16(s, 30u, 0u);       /* idRangeOffset */
    }
    table_record(font, 0u, "cmap", cmap, 44u);
    table_record(font, 1u, "glyf", glyf, 82u);
    table_record(font, 2u, "head", head, 54u);
    table_record(font, 3u, "hhea", hhea, 36u);
    table_record(font, 4u, "hmtx", hmtx, 8u);
    table_record(font, 5u, "loca", loca, 10u);
    return base + 264u;
}

/* Minimal sfnt with a triangle (gid1) and composite glyphs exercising the
 * one-value scale, x/y scale, two-by-two and nested translation forms. Only
 * glyf/head/loca are present; outlines are requested by gid. */
static size_t build_transform_font(uint8_t *font) {
    const size_t glyf = 128u, head = 336u, loca = 400u;
    static const int offsets[11] = {0, 10, 40, 58, 78, 102, 120,
                                    138, 164, 186, 204};
    uint8_t *g = font + glyf;
    size_t i;
    memset(font, 0, 1024u);
    w32(font, 0u, 0x00010000u);
    w16(font, 4u, 3u);
    /* gid0: empty contour header. */
    i16(g, 0u, 0);
    /* gid1: triangle (0,0) (100,0) (50,100), 29 bytes + pad. */
    i16(g, 10u, 1); i16(g, 12u, 0); i16(g, 14u, 0);
    i16(g, 16u, 100); i16(g, 18u, 100);
    w16(g, 20u, 2u); w16(g, 22u, 0u);
    g[24] = 0x01u; g[25] = 0x01u; g[26] = 0x01u;
    i16(g, 27u, 0); i16(g, 29u, 100); i16(g, 31u, -50);
    i16(g, 33u, 0); i16(g, 35u, 0); i16(g, 37u, 100);
    /* gid2: gid1 with WE_HAVE_A_SCALE 0.5 and offset (10,20). */
    i16(g, 40u, -1);
    w16(g, 50u, 0x000Au); w16(g, 52u, 1u);
    g[54] = 10u; g[55] = 20u;
    w16(g, 56u, 0x2000u);
    /* gid3: gid1 with WE_HAVE_AN_X_AND_Y_SCALE 0.5 / 1.5, zero offset. */
    i16(g, 58u, -1);
    w16(g, 68u, 0x0042u); w16(g, 70u, 1u);
    g[72] = 0u; g[73] = 0u;
    w16(g, 74u, 0x2000u); w16(g, 76u, 0x6000u);
    /* gid4: gid1 with WE_HAVE_A_TWO_BY_TWO xscale 0, scale01 0.5,
     * scale10 -0.5, yscale 0, zero offset. */
    i16(g, 78u, -1);
    w16(g, 88u, 0x0082u); w16(g, 90u, 1u);
    g[92] = 0u; g[93] = 0u;
    w16(g, 94u, 0x0000u); w16(g, 96u, 0x2000u);
    w16(g, 98u, 0xE000u); w16(g, 100u, 0x0000u);
    /* gid5: gid1 with WE_HAVE_A_SCALE 0.25 (rounding of 12.5). */
    i16(g, 102u, -1);
    w16(g, 112u, 0x000Au); w16(g, 114u, 1u);
    g[116] = 0u; g[117] = 0u;
    w16(g, 118u, 0x1000u);
    /* gid6: nested composite referencing gid2 with a word offset (100,0). */
    i16(g, 120u, -1);
    w16(g, 130u, 0x0003u); w16(g, 132u, 2u);
    w16(g, 134u, 100u); w16(g, 136u, 0u);
    /* gid7: gid1 translated by (10,20), then a second gid1 positioned by
     * point matching: parent point 1 (110,20) meets child point 0 (0,0),
     * giving offset (110,20). Both argument pairs are 16-bit words. */
    i16(g, 138u, -1);
    w16(g, 148u, 0x0023u); w16(g, 150u, 1u);
    w16(g, 152u, 10u); w16(g, 154u, 20u);
    w16(g, 156u, 0x0001u); w16(g, 158u, 1u);
    w16(g, 160u, 1u); w16(g, 162u, 0u);
    /* gid8: same as gid7 with byte-sized arguments. */
    i16(g, 164u, -1);
    w16(g, 174u, 0x0022u); w16(g, 176u, 1u);
    g[178] = 10u; g[179] = 20u;
    w16(g, 180u, 0x0000u); w16(g, 182u, 1u);
    g[184] = 1u; g[185] = 0u;
    /* gid9: single component with an out-of-range parent point index. */
    i16(g, 186u, -1);
    w16(g, 196u, 0x0001u); w16(g, 198u, 1u);
    w16(g, 200u, 99u); w16(g, 202u, 0u);
    for (i = 0u; i < 11u; ++i) {
        w16(font, loca + i * 2u, (unsigned)(offsets[i] / 2));
    }
    w32(font, head, 0x00010000u);
    w16(font, head + 18u, 1000u);
    w16(font, head + 50u, 0u);
    table_record(font, 0u, "glyf", glyf, 204u);
    table_record(font, 1u, "head", head, 54u);
    table_record(font, 2u, "loca", loca, 22u);
    return 422u;
}

int main(void) {
    uint8_t font[1024];
    size_t size = build_font(font), cut;
    QwfOutline o;
    memset(&o, 0, sizeof(o));
    CHECK(qwf_abi_version() == 1u);
    CHECK(strcmp(qwf_version_string(), "0.1.0") == 0);
    CHECK(qwf_truetype_units_per_em(NULL, 0u) == 1000u);
    CHECK(qwf_truetype_units_per_em(font, size) == 1000u);
    CHECK(qwf_truetype_gid_for_code(font, size, 'A') == 1u);
    CHECK(qwf_truetype_gid_for_code(font, size, 'B') == 2u);
    CHECK(qwf_truetype_gid_for_code(font, size, 'C') == 0u);
    CHECK(qwf_truetype_gid_for_code(NULL, size, 'A') == 0u);
    CHECK(qwf_truetype_advance_1000(font, size, 0u) == 500u);
    CHECK(qwf_truetype_advance_1000(font, size, 1u) == 700u);
    CHECK(qwf_truetype_advance_1000(font, size, 2u) == 700u);
    CHECK(qwf_truetype_advance_1000(font, size, 999u) == 700u);
    w32(font, 12u + 4u * 16u + 12u, 4u);
    CHECK(qwf_truetype_advance_1000(font, size, 1u) == 0u);
    w32(font, 12u + 4u * 16u + 12u, 8u);
    CHECK(qwf_truetype_advance_1000(NULL, 0u, 1u) == 0u);

    CHECK(qwf_truetype_outline(font, size, 1u, &o) == 1);
    CHECK(o.count == 3u && o.contour_count == 1u && o.contour_end[0] == 2u);
    CHECK(o.x[0] == 0 && o.y[0] == 0 && o.x[1] == 100 && o.y[1] == 0 &&
          o.x[2] == 50 && o.y[2] == 100);
    CHECK(o.on_curve[0] == 1u && o.on_curve[1] == 1u && o.on_curve[2] == 1u);
    CHECK(o.x_min == 0 && o.x_max == 100 && o.y_min == 0 && o.y_max == 100);
    {
        double b[4] = {9.0, 8.0, 7.0, 6.0};
        CHECK(qwf_outline_bounds(&o, b) == 1 && b[0] == 0.0 && b[1] == 0.0 &&
              b[2] == 100.0 && b[3] == 100.0);
        o.x_min = 999; /* stale header bbox is not consulted */
        CHECK(qwf_outline_bounds(&o, b) == 1 && b[0] == 0.0 && b[1] == 0.0 &&
              b[2] == 100.0 && b[3] == 100.0);
    }
    qwf_outline_free(&o);
    CHECK(o.count == 0u && o.contour_end == NULL && o.contour_count == 0u);

    CHECK(qwf_truetype_outline(font, size, 2u, &o) == 1);
    CHECK(o.count == 0u && o.contour_count == 0u);
    {
        double b[4] = {9.0, 8.0, 7.0, 6.0};
        CHECK(qwf_outline_bounds(&o, b) == 0 && b[0] == 9.0 && b[1] == 8.0 &&
              b[2] == 7.0 && b[3] == 6.0);
        CHECK(qwf_outline_bounds(NULL, b) == 0 &&
              qwf_outline_bounds(&o, NULL) == 0 && b[0] == 9.0);
    }
    qwf_outline_free(&o);

    CHECK(qwf_truetype_outline(font, size, 3u, &o) == 1);
    if (o.count != 9u || o.contour_count != 3u) {
        size_t q;
        fprintf(stderr, "DBG composite count=%zu contours=%zu\n", o.count, o.contour_count);
        for (q = 0u; q < o.count; q++) fprintf(stderr, " p%zu=(%d,%d,%u)\n", q, o.x[q], o.y[q], o.on_curve[q]);
        for (q = 0u; q < o.contour_count; q++) fprintf(stderr, " end%zu=%zu\n", q, o.contour_end[q]);
    }
    CHECK(o.count == 9u && o.contour_count == 3u);
    CHECK(o.contour_end[0] == 2u && o.contour_end[1] == 5u && o.contour_end[2] == 8u);
    {
        /* The third component's inherited 2x2 payload is all zero, so its
         * three points collapse to the translation (-5,-5). */
        static const int ex[9] = {10,110,60,100,200,150,-5,-5,-5};
        static const int ey[9] = {20,20,120,0,0,100,-5,-5,-5};
        size_t i;
        for (i = 0u; i < 9u; i++) CHECK(o.x[i] == ex[i] && o.y[i] == ey[i] && o.on_curve[i] == 1u);
        CHECK(o.x_min == -5 && o.x_max == 200 && o.y_min == -5 && o.y_max == 120);
        {
            double b[4];
            CHECK(qwf_outline_bounds(&o, b) == 1 && b[0] == -5.0 &&
                  b[1] == -5.0 && b[2] == 200.0 && b[3] == 120.0);
        }
    }
    qwf_outline_free(&o);

    {
        /* Off-curve control points participate, like the CFF/Type 1 bounds. */
        int16_t xs[3] = {-10, 30, 70};
        int16_t ys[3] = {5, -20, 90};
        uint8_t on[3] = {0u, 0u, 1u};
        QwfOutline fake = {0};
        double b[4] = {9.0, 8.0, 7.0, 6.0};
        fake.x = xs;
        fake.y = ys;
        fake.on_curve = on;
        fake.count = 3u;
        fake.x_min = -999;
        fake.y_min = 999;
        CHECK(qwf_outline_bounds(&fake, b) == 1 && b[0] == -10.0 &&
              b[1] == -20.0 && b[2] == 70.0 && b[3] == 90.0);
        fake.x = NULL;
        b[0] = 9.0;
        CHECK(qwf_outline_bounds(&fake, b) == 0 && b[0] == 9.0);
    }

    CHECK(qwf_truetype_outline(font, size, 4u, &o) == 0 && o.count == 0u);
    CHECK(qwf_truetype_outline(NULL, size, 1u, &o) == 0);
    CHECK(qwf_truetype_outline(font, size, 1u, NULL) == 0);

    {
        uint8_t tf[1024];
        size_t tsize = build_transform_font(tf);
        size_t k;
        static const int g2x[3] = {10, 60, 35};
        static const int g2y[3] = {20, 20, 70};
        static const int g3x[3] = {0, 50, 25};
        static const int g3y[3] = {0, 0, 150};
        static const int g4x[3] = {0, 0, -50};
        static const int g4y[3] = {0, 50, 25};
        static const int g5x[3] = {0, 25, 13};
        static const int g5y[3] = {0, 0, 25};
        static const int g6x[3] = {110, 160, 135};
        static const int g6y[3] = {20, 20, 70};
        static const int g7x[6] = {10, 110, 60, 110, 210, 160};
        static const int g7y[6] = {20, 20, 120, 20, 20, 120};
        CHECK(qwf_truetype_outline(tf, tsize, 1u, &o) == 1 && o.count == 3u &&
              o.x_min == 0 && o.x_max == 100 && o.y_min == 0 && o.y_max == 100);
        qwf_outline_free(&o);
        CHECK(qwf_truetype_outline(tf, tsize, 2u, &o) == 1 && o.count == 3u &&
              o.contour_count == 1u);
        for (k = 0u; k < 3u; ++k) CHECK(o.x[k] == g2x[k] && o.y[k] == g2y[k]);
        CHECK(o.x_min == 10 && o.x_max == 60 && o.y_min == 20 && o.y_max == 70);
        qwf_outline_free(&o);
        CHECK(qwf_truetype_outline(tf, tsize, 3u, &o) == 1 && o.count == 3u);
        for (k = 0u; k < 3u; ++k) CHECK(o.x[k] == g3x[k] && o.y[k] == g3y[k]);
        CHECK(o.x_min == 0 && o.x_max == 50 && o.y_min == 0 && o.y_max == 150);
        qwf_outline_free(&o);
        CHECK(qwf_truetype_outline(tf, tsize, 4u, &o) == 1 && o.count == 3u);
        for (k = 0u; k < 3u; ++k) CHECK(o.x[k] == g4x[k] && o.y[k] == g4y[k]);
        CHECK(o.x_min == -50 && o.x_max == 0 && o.y_min == 0 && o.y_max == 50);
        qwf_outline_free(&o);
        CHECK(qwf_truetype_outline(tf, tsize, 5u, &o) == 1 && o.count == 3u);
        for (k = 0u; k < 3u; ++k) CHECK(o.x[k] == g5x[k] && o.y[k] == g5y[k]);
        CHECK(o.x_min == 0 && o.x_max == 25 && o.y_min == 0 && o.y_max == 25);
        qwf_outline_free(&o);
        CHECK(qwf_truetype_outline(tf, tsize, 6u, &o) == 1 && o.count == 3u &&
              o.contour_count == 1u);
        for (k = 0u; k < 3u; ++k) CHECK(o.x[k] == g6x[k] && o.y[k] == g6y[k]);
        CHECK(o.x_min == 110 && o.x_max == 160 && o.y_min == 20 && o.y_max == 70);
        qwf_outline_free(&o);
        CHECK(qwf_truetype_outline(tf, tsize, 7u, &o) == 1 && o.count == 6u &&
              o.contour_count == 2u && o.contour_end[0] == 2u &&
              o.contour_end[1] == 5u);
        for (k = 0u; k < 6u; ++k) CHECK(o.x[k] == g7x[k] && o.y[k] == g7y[k]);
        CHECK(o.x_min == 10 && o.x_max == 210 && o.y_min == 20 && o.y_max == 120);
        qwf_outline_free(&o);
        CHECK(qwf_truetype_outline(tf, tsize, 8u, &o) == 1 && o.count == 6u &&
              o.contour_count == 2u && o.contour_end[1] == 5u);
        for (k = 0u; k < 6u; ++k) CHECK(o.x[k] == g7x[k] && o.y[k] == g7y[k]);
        CHECK(o.x_min == 10 && o.x_max == 210 && o.y_min == 20 && o.y_max == 120);
        qwf_outline_free(&o);
        CHECK(qwf_truetype_outline(tf, tsize, 9u, &o) == 0 && o.count == 0u);
        CHECK(qwf_truetype_outline(tf, tsize, 10u, &o) == 0 && o.count == 0u);
    }

    /* Every truncation must be memory-safe and leave a freeable outline. */
    for (cut = 0u; cut < size; cut++) {
        QwfOutline t;
        memset(&t, 0, sizeof(t));
        (void)qwf_truetype_units_per_em(font, cut);
        (void)qwf_truetype_gid_for_code(font, cut, 'A');
        (void)qwf_truetype_advance_1000(font, cut, 1u);
        (void)qwf_truetype_outline(font, cut, 3u, &t);
        qwf_outline_free(&t);
    }
    qwf_outline_free(NULL);
    if (failures) { fprintf(stderr, "font_test: %d failures/%d checks\n", failures, checks); return 1; }
    printf("font_test: %d checks passed\n", checks);
    return 0;
}
