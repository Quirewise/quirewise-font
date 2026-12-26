#include "quirewise/font/font.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef QWF_CFF_FIXTURE_DIR
#error "QWF_CFF_FIXTURE_DIR must name the CFF fixture directory"
#endif
static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { failures++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static uint8_t *load(const char *name, size_t *out_size) {
    char path[1024];
    FILE *f; long n; uint8_t *d;
    snprintf(path, sizeof(path), "%s/%s", QWF_CFF_FIXTURE_DIR, name);
    f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (n = ftell(f)) <= 0 || fseek(f, 0, SEEK_SET)) { fclose(f); return NULL; }
    d = (uint8_t *)malloc((size_t)n);
    if (!d || fread(d, 1u, (size_t)n, f) != (size_t)n) { fclose(f); free(d); return NULL; }
    fclose(f); *out_size = (size_t)n; return d;
}

static void check_minimal(void) {
    size_t size = 0u, i, cut;
    uint8_t *d = load("minimal.cff", &size);
    QwfCffGlyph g;
    double m[6], a, dd;
    uint32_t gid = 99u;
    CHECK(d != NULL);
    if (!d) return;
    CHECK(qwf_cff_glyph_count(d, size) == 2u);
    memset(&g, 0, sizeof(g));
    CHECK(qwf_cff_glyph_outline(d, size, 1u, &g) == 1);
    CHECK(g.count == 4u && g.contour_count == 1u && g.units_per_em == 1000);
    CHECK(g.contour_end[0] == 3u);
    CHECK(g.x[0] == 0.0f && g.y[0] == 0.0f);
    CHECK(g.x[1] == 500.0f && g.y[1] == 0.0f);
    CHECK(g.x[2] == 500.0f && g.y[2] == 500.0f);
    CHECK(g.x[3] == 0.0f && g.y[3] == 500.0f);
    qwf_cff_glyph_free(&g);
    CHECK(g.count == 0u && g.x == NULL && g.y == NULL && g.contour_end == NULL);
    CHECK(qwf_cff_glyph_outline(d, size, 99u, &g) == 0 && g.count == 0u);
    CHECK(qwf_cff_glyph_count(NULL, 0u) == 0u);
    CHECK(qwf_cff_glyph_outline(NULL, size, 0u, &g) == 0);
    qwf_cff_font_transform(d, size, m);
    CHECK(m[0] == 0.001 && m[1] == 0.0 && m[2] == 0.0 && m[3] == 0.001 && m[4] == 0.0 && m[5] == 0.0);
    qwf_cff_font_matrix(NULL, 0u, &a, &dd);
    CHECK(a == 0.001 && dd == 0.001);
    qwf_cff_font_transform(NULL, 0u, NULL);
    if (qwf_cff_gid_for_name(d, size, ".notdef", &gid)) CHECK(gid == 0u);
    gid = 77u;
    CHECK(qwf_cff_gid_for_name(d, size, "no-such-glyph", &gid) == 0 && gid == 77u);
    CHECK(qwf_cff_gid_for_cid(d, size, 0u, &gid) == 1 && gid == 0u);
    gid = 77u;
    CHECK(qwf_cff_gid_for_cid(d, size, 99u, &gid) == 0 && gid == 77u);
    for (cut = 0u; cut < size; cut++) {
        QwfCffGlyph t;
        memset(&t, 0, sizeof(t));
        (void)qwf_cff_glyph_count(d, cut);
        (void)qwf_cff_glyph_outline(d, cut, 1u, &t);
        qwf_cff_glyph_free(&t);
        (void)qwf_cff_font_transform(d, cut, m);
        (void)qwf_cff_gid_for_name(d, cut, "space", &gid);
        (void)qwf_cff_gid_for_cid(d, cut, 1u, &gid);
    }
    for (i = 0u; i < 2u; i++) {
        memset(&g, 0, sizeof(g));
        CHECK(qwf_cff_glyph_outline(d, size, (uint32_t)i, &g) == 1);
        qwf_cff_glyph_free(&g);
    }
    free(d);
}

static void check_hvcurve(void) {
    size_t size = 0u;
    uint8_t *d = load("hvcurve.cff", &size);
    QwfCffGlyph g;
    CHECK(d != NULL);
    if (!d) return;
    memset(&g, 0, sizeof(g));
    CHECK(qwf_cff_glyph_outline(d, size, 1u, &g) == 1);
    CHECK(g.count > 0u);
    if (g.count > 0u) {
        CHECK(g.x[g.count - 1u] >= 1.99f && g.x[g.count - 1u] <= 2.01f);
        CHECK(g.y[g.count - 1u] >= 1.99f && g.y[g.count - 1u] <= 2.01f);
    }
    qwf_cff_glyph_free(&g);
    free(d);
}

static void check_callsubr(void) {
    size_t size = 0u;
    uint8_t *d = load("callsubr.cff", &size);
    QwfCffGlyph g;
    CHECK(d != NULL);
    if (!d) return;
    memset(&g, 0, sizeof(g));
    CHECK(qwf_cff_glyph_outline(d, size, 1u, &g) == 1);
    CHECK(g.count == 2u && g.x[0] == 0.0f && g.y[0] == 0.0f);
    if (g.count == 2u) {
        CHECK(g.x[1] >= 99.99f && g.x[1] <= 100.01f);
        CHECK(g.y[1] >= 49.99f && g.y[1] <= 50.01f);
    }
    qwf_cff_glyph_free(&g);
    free(d);
}

/* Bounds come from every stored flattened-outline point. */
static void check_bounds(void) {
    size_t size = 0u;
    uint8_t *d = load("minimal.cff", &size);
    QwfCffGlyph g;
    float sx[4] = {-10.0f, 20.0f, -5.5f, 15.0f};
    float sy[4] = {5.0f, -30.0f, 40.25f, -3.0f};
    double b[4] = {-99.0, -99.0, -99.0, -99.0};
    CHECK(d != NULL);
    if (!d) return;
    memset(&g, 0, sizeof(g));
    CHECK(qwf_cff_glyph_outline(d, size, 1u, &g) == 1);
    CHECK(qwf_cff_glyph_bounds(&g, b) == 1);
    CHECK(b[0] == 0.0 && b[1] == 0.0 && b[2] == 500.0 && b[3] == 500.0);
    qwf_cff_glyph_free(&g);

    /* The emptied glyph has no ink: no bounds are written. */
    b[0] = -99.0;
    b[1] = -98.0;
    b[2] = -97.0;
    b[3] = -96.0;
    CHECK(qwf_cff_glyph_bounds(&g, b) == 0 && b[0] == -99.0 && b[1] == -98.0 &&
          b[2] == -97.0 && b[3] == -96.0);

    /* Synthetic outline with negative coordinates and non-integer values. */
    g.x = sx;
    g.y = sy;
    g.count = 4u;
    CHECK(qwf_cff_glyph_bounds(&g, b) == 1 && b[0] == -10.0 &&
          b[1] == -30.0 && b[2] == 20.0 && b[3] == 40.25);

    /* NULL arguments, missing arrays and empty count: return 0, untouched. */
    b[0] = -7.0;
    b[1] = -7.0;
    b[2] = -7.0;
    b[3] = -7.0;
    CHECK(qwf_cff_glyph_bounds(NULL, b) == 0 && b[0] == -7.0 && b[3] == -7.0);
    CHECK(qwf_cff_glyph_bounds(&g, NULL) == 0);
    g.x = NULL;
    CHECK(qwf_cff_glyph_bounds(&g, b) == 0 && b[0] == -7.0 && b[3] == -7.0);
    g.x = sx;
    g.y = NULL;
    CHECK(qwf_cff_glyph_bounds(&g, b) == 0 && b[0] == -7.0 && b[3] == -7.0);
    g.y = sy;
    g.count = 0u;
    CHECK(qwf_cff_glyph_bounds(&g, b) == 0 && b[0] == -7.0 && b[3] == -7.0);

    /* Any non-finite coordinate rejects the whole bounds, untouched. */
    g.count = 4u;
    sx[1] = NAN;
    CHECK(qwf_cff_glyph_bounds(&g, b) == 0 && b[0] == -7.0 && b[3] == -7.0);
    sx[1] = 20.0f;
    sy[2] = INFINITY;
    CHECK(qwf_cff_glyph_bounds(&g, b) == 0 && b[0] == -7.0 && b[3] == -7.0);
    sx[3] = -INFINITY;
    sy[2] = 40.25f;
    CHECK(qwf_cff_glyph_bounds(&g, b) == 0 && b[0] == -7.0 && b[3] == -7.0);
    sx[3] = 15.0f;
    CHECK(qwf_cff_glyph_bounds(&g, b) == 1 && b[0] == -10.0 && b[3] == 40.25);
    free(d);
}

static void check_subset(void) {
    uint16_t ids[] = {1u, 1u, 2u};
    size_t n = 0, cut;
    uint8_t *data = load("minimal.cff", &n);
    uint8_t *copy = (uint8_t *)malloc(n);
    QwfCffGlyph g = {0};
    CHECK(data && copy);
    if (!data || !copy) { free(data); free(copy); return; }
    memcpy(copy, data, n);
    for (cut = 0; cut < n; ++cut) {
        CHECK(!qwf_cff_subset_keep_gids(copy, cut, ids, 1u));
        CHECK(!memcmp(copy, data, n));
    }
    CHECK(!qwf_cff_subset_keep_gids(copy, n, NULL, 1u));
    CHECK(!qwf_cff_subset_keep_gids(copy, n, ids, 3u));
    CHECK(!memcmp(copy, data, n));
    CHECK(qwf_cff_subset_keep_gids(copy, n, ids, 2u));
    CHECK(!memcmp(copy, data, n));
    CHECK(qwf_cff_glyph_outline(copy, n, 1u, &g) && g.count == 4u);
    qwf_cff_glyph_free(&g);
    CHECK(qwf_cff_subset_keep_gids(copy, n, NULL, 0u));
    CHECK(qwf_cff_glyph_count(copy, n) == 2u);
    CHECK(qwf_cff_glyph_outline(copy, n, 1u, &g) && g.count == 0u);
    qwf_cff_glyph_free(&g);
    CHECK(memcmp(copy, data, n) != 0);
    CHECK(qwf_cff_subset_keep_gids(copy, n, NULL, 0u));
    free(data);
    free(copy);
}

int main(void) {
    check_subset();
    check_minimal();
    check_hvcurve();
    check_callsubr();
    check_bounds();
    if (failures) { fprintf(stderr, "cff_test: %d failures/%d checks\n", failures, checks); return 1; }
    printf("cff_test: %d checks passed\n", checks);
    return 0;
}
