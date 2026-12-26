/*
 * Quirewise Font - dependency-free sfnt/TrueType data access (prototype).
 *
 * First extraction slice: table directory lookup, units-per-em, cmap code ->
 * glyph id, hmtx advance normalized to 1000 units, and glyf simple/composite
 * outlines. No PDF objects, font caches, shaping or text layout. The input is
 * a caller-owned complete sfnt byte range; bytes are never retained.
 *
 * No global state. Outline storage uses malloc/realloc and is owned by the
 * caller, released with qwf_outline_free. Malformed fonts are rejected with
 * zero/0 where documented; inherited clamping/fallbacks are listed in
 * docs/API.md. Version 0.1 / ABI 1 is experimental.
 */
#ifndef QUIREWISE_FONT_FONT_H
#define QUIREWISE_FONT_FONT_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) && defined(QUIREWISE_FONT_SHARED)
#if defined(QUIREWISE_FONT_EXPORTS)
#define QWF_API __declspec(dllexport)
#else
#define QWF_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) && defined(QUIREWISE_FONT_SHARED)
#define QWF_API __attribute__((visibility("default")))
#else
#define QWF_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define QWF_VERSION_STRING "0.1.0"
#define QWF_ABI_VERSION 1u

/*
 * TrueType quadratic outline in font units. `x`/`y`/`on_curve` have `count`
 * entries; control points remain off-curve. `contour_end` has
 * `contour_count` exclusive end indices in point order (monotonic; last end
 * normally equals count). All four pointers are malloc-owned.
 * x_min/x_max/y_min/y_max are the extrema of the stored (transformed,
 * rounded and clamped) points; all four stay zero for an empty glyph.
 */
typedef struct QwfOutline {
    int16_t *x;
    int16_t *y;
    uint8_t *on_curve;
    size_t count;
    size_t capacity;
    size_t *contour_end;
    size_t contour_count;
    size_t contour_capacity;
    int16_t x_min;
    int16_t y_min;
    int16_t x_max;
    int16_t y_max;
} QwfOutline;

QWF_API uint32_t qwf_abi_version(void);
QWF_API const char *qwf_version_string(void);

/*
 * All functions accept font=NULL / too-short data as invalid. Read-only, no
 * retained pointer. Integers in sfnt are big-endian; offsets are bounds
 * checked against font_size before reads.
 */

/* head.unitsPerEm, or 1000 when head is unavailable/zero/malformed. */
QWF_API uint16_t qwf_truetype_units_per_em(const uint8_t *font,
                                           size_t font_size);

/* Unicode scalar -> GID using the font's preferred cmap subtable (Unicode
 * formats and legacy Mac Roman); 0 when unmapped/unsupported/malformed. */
QWF_API uint32_t qwf_truetype_gid_for_code(const uint8_t *font,
                                           size_t font_size, uint32_t code);

/* hmtx advance for gid normalized to 1000/em units; GIDs beyond the last
 * long metric clamp to the last long metric. 0 when hhea/hmtx are unavailable. */
QWF_API uint16_t qwf_truetype_advance_1000(const uint8_t *font,
                                           size_t font_size, uint32_t gid);

/* Extracts glyph outline into caller-owned `outline` (must be zeroed or
 * previously produced by this API and cleared with qwf_outline_free; other
 * pointer values are not accepted). Returns 1 on success, 0 on malformed/
 * unsupported input or allocation failure. An empty glyph (no contours) is
 * valid success with count=0 and metrics from glyf. Composite glyphs recurse
 * bounded at nesting depth 8; component translation and the scale,
 * x-and-y-scale and two-by-two transforms are applied. Offsets are scaled
 * only when SCALED_COMPONENT_OFFSET is set without UNSCALED_COMPONENT_OFFSET.
 * Point-matching (non-XY) arguments name one point in the parent outline
 * built so far and one in the transformed component; the component is
 * translated so the two points coincide (out-of-range indices fail).
 * Transformed coordinates are rounded to nearest int16 (halves away from
 * zero) then clamped. On failure the outline is left in a valid freeable
 * state (possibly points
 * accumulated before the error). */
QWF_API int qwf_truetype_outline(const uint8_t *font, size_t font_size,
                                 uint32_t gid, QwfOutline *outline);
QWF_API void qwf_outline_free(QwfOutline *outline);
/*
 * Tight integer bounds of a TrueType outline in font units (x_min, y_min,
 * x_max, y_max written to bounds[0..3]); computed from every stored point,
 * on-curve or off-curve. The header fields x_min/y_min/x_max/y_max are NOT
 * consulted (they may be stale or the font's declared bbox), and
 * contour_end/on_curve are ignored. Returns 1 on success; 0 with bounds
 * untouched when outline or bounds is NULL, count is 0, or x/y is NULL with
 * count > 0. Each int16_t coordinate is finite by construction. No
 * allocation, O(count).
 */
QWF_API int qwf_outline_bounds(const QwfOutline *outline,
                               double bounds[4]);

/* ---- CFF (Type 2 charstrings), flattened to polylines ------------------- */
/*
 * Coordinates are charstring units (float); use qwf_cff_font_transform to
 * scale to em space (default matrix scale 0.001). Quadratic/cubic curves are
 * flattened into line vertices using the inherited fixed subdivision. Arrays
 * are malloc/realloc-owned and released by qwf_cff_glyph_free.
 */
typedef struct QwfCffGlyph {
    float *x;
    float *y;
    size_t count;
    size_t capacity;
    size_t *contour_end;       /* inclusive last point index per contour */
    size_t contour_count;
    size_t contour_capacity;
    int16_t units_per_em;      /* initialized to 1000 by outline extraction */
} QwfCffGlyph;

/* Subset a bare CFF 1 table in place, keeping glyph IDs and byte length.
 * Retain .notdef plus gids[count], blank all other Type 2 programs with
 * endchar, and zero the unused CharStrings payload. The caller supplies
 * composite dependencies and owns the buffer. Failure (0) leaves it intact.
 * A NULL gids list is valid only for count zero. No sfnt checksum updates. */
QWF_API int qwf_cff_subset_keep_gids(uint8_t *cff, size_t size,
                                      const uint16_t *gids, size_t count);

/* Number of charstrings in a bare CFF table, 0 when invalid. */
QWF_API uint32_t qwf_cff_glyph_count(const uint8_t *cff, size_t cff_size);

/* Extracts/flattened gid outline into caller-owned storage (zeroed or cleared;
 * the function resets the structure without freeing prior pointers). Returns
 * 1 on success, 0 on invalid/unsupported/subroutine-depth-exceeded/OOM. */
QWF_API int qwf_cff_glyph_outline(const uint8_t *cff, size_t cff_size,
                                 uint32_t gid, QwfCffGlyph *glyph);
QWF_API void qwf_cff_glyph_free(QwfCffGlyph *glyph);

/*
 * Tight axis-aligned bounds of the flattened outline in the glyph's own
 * units (charstring units; no font matrix is applied): bounds[0..3] receive
 * x_min, y_min, x_max, y_max. Returns 1 when glyph is non-NULL, bounds is
 * non-NULL, count > 0, x and y are non-NULL and every coordinate is finite;
 * otherwise returns 0 and leaves bounds untouched. An empty glyph (count 0)
 * has no ink and returns 0. Off-line points (the flattened curve vertices)
 * all participate; contour_end is not consulted, so bounds cover every
 * stored point. No allocation, O(count).
 */
QWF_API int qwf_cff_glyph_bounds(const QwfCffGlyph *glyph, double bounds[4]);

/* Charset lookup by PostScript glyph name (standard strings 0..94 or string
 * index) or CID (for CID-keyed CFF); returns 1 and writes out_gid on match,
 * 0 leaves *out_gid untouched when no match/invalid input. */
QWF_API int qwf_cff_gid_for_name(const uint8_t *cff, size_t cff_size,
                                const char *name, uint32_t *out_gid);
QWF_API int qwf_cff_gid_for_cid(const uint8_t *cff, size_t cff_size,
                               uint32_t cid, uint32_t *out_gid);

/* 2x3 affine [a b c d e f] (or diagonal a,d) from top dict; invalid CFF
 * falls back to [0.001 0 0 0.001 0 0]. NULL output pointers are ignored. */
QWF_API void qwf_cff_font_transform(const uint8_t *cff, size_t cff_size,
                                   double matrix[6]);
QWF_API void qwf_cff_font_matrix(const uint8_t *cff, size_t cff_size,
                                double *a, double *d);

/* ---- Type 1 (/FontFile) charstrings, flattened to polylines ------------ */
/*
 * Accepts a complete synthetic/embedded Type 1 program (clear-text header,
 * eexec private section, charstrings). Coordinates are float in 1/1000-em
 * units, y up; contour_end is the inclusive last point per contour.
 */
typedef struct QwfType1Glyph {
    float *x;
    float *y;
    size_t count;
    size_t capacity;
    size_t *contour_end;
    size_t contour_count;
    size_t contour_capacity;
    int16_t units_per_em;
} QwfType1Glyph;

/* 1 when the bytes start like a supported Type 1 font program. */
QWF_API int qwf_type1_probe(const uint8_t *data, size_t size);
/* Number of charstrings declared in the private CharStrings dict; 0 invalid. */
QWF_API uint32_t qwf_type1_glyph_count(const uint8_t *data, size_t size);
/* Glyph name lookup; returns 1 and writes out_gid on match, else 0 unchanged. */
QWF_API int qwf_type1_gid_for_name(const uint8_t *data, size_t size,
                                  const char *name, uint32_t *out_gid);
/* Extracts one flattened glyph; resets caller-owned storage without freeing
 * prior pointers (pass zeroed/cleared storage). Arrays are malloc-owned.
 * Returns 1 on success, 0 on invalid/unsupported/corrupt/OOM input. */
QWF_API int qwf_type1_glyph_outline(const uint8_t *data, size_t size,
                                   uint32_t gid, QwfType1Glyph *glyph);
QWF_API void qwf_type1_glyph_free(QwfType1Glyph *glyph);

/*
 * Same contract as qwf_cff_glyph_bounds, for a Type 1 glyph's flattened
 * outline: tight x_min, y_min, x_max, y_max in charstring units written to
 * bounds[0..3]; returns 1 on success, 0 (bounds untouched) for NULL
 * glyph/bounds, count 0, NULL x/y with count > 0, or any non-finite
 * coordinate. Every stored outline point participates. No allocation.
 */
QWF_API int qwf_type1_glyph_bounds(const QwfType1Glyph *glyph,
                                   double bounds[4]);

/* ---- Standard-14 PDF font metadata and built-in metrics --------------- */
/*
 * Public-standard data authored in this project (not copied from a font
 * package). `NONE=0`; 14 faces follow. Fonts are identified from PDF
 * /BaseFont names (case/separators/subset prefix tolerated) or built-in
 * Symbol/ZapfDingbats encoding names. Widths are 1/1000 em for the built-in
 * ASCII/Symbol ranges; 0 means no built-in metric (caller's /Widths wins).
 */
typedef enum QwfStd14Font {
    QWF_STD14_NONE = 0,
    QWF_STD14_HELVETICA,
    QWF_STD14_HELVETICA_BOLD,
    QWF_STD14_HELVETICA_OBLIQUE,
    QWF_STD14_HELVETICA_BOLD_OBLIQUE,
    QWF_STD14_TIMES_ROMAN,
    QWF_STD14_TIMES_BOLD,
    QWF_STD14_TIMES_ITALIC,
    QWF_STD14_TIMES_BOLD_ITALIC,
    QWF_STD14_COURIER,
    QWF_STD14_COURIER_BOLD,
    QWF_STD14_COURIER_OBLIQUE,
    QWF_STD14_COURIER_BOLD_OBLIQUE,
    QWF_STD14_SYMBOL,
    QWF_STD14_ZAPF_DINGBATS
} QwfStd14Font;
#define QWF_STD14_COUNT 15
#define QWF_STD14_ASCII_FIRST 32u
#define QWF_STD14_ASCII_LAST 126u
#define QWF_STD14_SYMBOL_FIRST 32u
#define QWF_STD14_SYMBOL_LAST 255u

QWF_API QwfStd14Font qwf_std14_identify(const char *base_font,
                                       const char *encoding_name);
QWF_API const char *qwf_std14_canonical_name(QwfStd14Font font);
QWF_API const char *qwf_std14_family(QwfStd14Font font);
QWF_API int qwf_std14_is_symbolic(QwfStd14Font font);
QWF_API int qwf_std14_is_text(QwfStd14Font font);
QWF_API int qwf_std14_weight(QwfStd14Font font);
QWF_API int qwf_std14_italic(QwfStd14Font font);
QWF_API int qwf_std14_monospace(QwfStd14Font font);
QWF_API int qwf_std14_serif(QwfStd14Font font);
QWF_API const char *qwf_std14_replacement_builtin(QwfStd14Font font);
QWF_API const char *qwf_std14_host_family(QwfStd14Font font, size_t index);
QWF_API uint16_t qwf_std14_afm_width(QwfStd14Font font, uint32_t code);
QWF_API int qwf_std14_symbol_unicode(QwfStd14Font font, uint32_t code,
                                     uint32_t *out_unicode);
/*
 * Reverse Symbol/ZapfDingbats mapping: returns 1 and writes out_code (when
 * non-NULL) with the LOWEST code in 32..255 whose built-in symbol table maps
 * to `unicode`; returns 0 without touching out_code when `unicode` is 0 or
 * absent, or when `font` is not Symbol/ZapfDingbats. Pure scan of the
 * existing 224-entry tables, O(224); no allocation.
 */
QWF_API int qwf_std14_symbol_code(QwfStd14Font font, uint32_t unicode,
                                  uint32_t *out_code);
/*
 * Glyph-name → code reverse lookup for the same Symbol/ZapfDingbats
 * tables: returns 1 and writes out_code (when non-NULL) with the LOWEST code
 * in 32..255 whose qwf_std14_symbol_name() equals `name` (exact,
 * case-sensitive strcmp); 0 without touching out_code for NULL/empty or
 * unknown names, non-symbol fonts, or codes whose name entry is NULL. Pure
 * scan of the existing tables, O(224); no allocation.
 */
QWF_API int qwf_std14_symbol_code_by_name(QwfStd14Font font, const char *name,
                                          uint32_t *out_code);
/*
 * Convenience: glyph-name for a Unicode value in Symbol/ZapfDingbats.
 * Uses qwf_std14_symbol_code() (LOWEST code 32..255 mapping to `unicode`)
 * and returns qwf_std14_symbol_name() for that code, or NULL when `unicode`
 * is 0/unmapped or the font is not Symbol/ZapfDingbats. The returned pointer
 * is the built-in static table string; no allocation. When several codes
 * share a Unicode value the name of the lowest code is returned (which may
 * differ from the name of a higher duplicate code).
 */
QWF_API const char *qwf_std14_symbol_name_by_unicode(QwfStd14Font font,
                                                     uint32_t unicode);
QWF_API const char *qwf_std14_symbol_name(QwfStd14Font font, uint32_t code);

/* ---- Advance-width precedence (PDF original first, estimates last) ------ */
/*
 * The original PDF /Widths entry always wins. Only a non-embedded
 * Standard-14 font falls back to its built-in AFM width; a replacement face
 * metric is an informational estimate and never rewrites an original width.
 * Final fallback is a 500-unit estimate. All advances are 1/1000 em.
 */
typedef enum QwfWidthSource {
    QWF_WIDTH_SOURCE_NONE = 0,
    QWF_WIDTH_SOURCE_PDF = 1,
    QWF_WIDTH_SOURCE_STANDARD14_AFM = 2,
    QWF_WIDTH_SOURCE_REPLACEMENT = 3,
    QWF_WIDTH_SOURCE_DEFAULT = 4
} QwfWidthSource;

typedef struct QwfWidthInput {
    size_t struct_size;
    QwfStd14Font standard14;
    int has_pdf_width;
    double pdf_width;
    uint32_t code;
    int replacement_known;
    double replacement_advance;
    int embedded;
} QwfWidthInput;

typedef struct QwfWidth {
    size_t struct_size;
    double original_advance;    /* used for original PDF positioning */
    double replacement_advance; /* selected replacement estimate, 0 unknown */
    QwfWidthSource source;
    int width_is_estimate;
} QwfWidth;

QWF_API void qwf_width_input_init(QwfWidthInput *input);
/* Returns 1 on success; NULL out/input returns 0, with out zeroed if present. */
QWF_API int qwf_width_resolve(const QwfWidthInput *input, QwfWidth *out);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_FONT_FONT_H */
