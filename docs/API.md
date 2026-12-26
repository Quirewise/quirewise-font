# API and inherited behavior

Header: `quirewise/font/font.h`; library `quirewise_font`; target
`Quirewise::Font`; all inputs are borrowed byte ranges, outputs caller-owned.

## Queries

- `qwf_truetype_units_per_em`: reads `head+18`; unavailable/malformed/zero
  returns fallback 1000.
- `qwf_truetype_gid_for_code`: scans cmap records twice. Pass 0 prefers
  Unicode platform 0 or Windows 3 encodings 1/10; pass 1 falls back to legacy
  Macintosh platform 1 encoding 0 or Windows symbol 3/0, translating through
  Mac Roman. Subtable formats 0, 6 and 4 with delta or glyph-index range are
  supported; unmapped code/glyph 0 returns 0.
- `qwf_truetype_advance_1000`: hhea `numberOfHMetrics` and hmtx first advance;
  gid beyond the last long metric clamps to the last long metric. Advances
  are normalized as `advance*1000/units`, truncated to uint16. Returns 0 when
  hhea/hmtx are unavailable or numberOfHMetrics is zero.

## Outline

`qwf_truetype_outline(font, size, gid, &outline)` resets `outline` (caller
must pass zeroed storage or an outline previously returned here after
freeing; any other pointer contents would be lost), locates loca offsets
(short or long format), reads glyf header and returns 1 on success.

- Simple glyph: contours become `contour_end` exclusive point indices;
  flags repeat and short/same x/y deltas are decoded; coordinates are
  accumulated and clamped to int16. Empty contours (`numberOfContours==0`)
  succeed with no points. Points >8192 and non-increasing contour ends fail.
- Composite glyph: each component with MORE_COMPONENTS recurses to depth 8.
  XY offsets in byte/short forms are applied to child points and contour
  ends. WE_HAVE_A_SCALE (one F2Dot14), WE_HAVE_AN_X_AND_Y_SCALE (two) and
  WE_HAVE_A_TWO_BY_TWO (xscale, scale01, scale10, yscale with
  x' = xscale*x + scale10*y, y' = scale01*x + yscale*y) are applied to every
  child point. Transformed coordinates are rounded to nearest int16 (halves
  away from zero) before the usual clamping. Offsets stay unscaled unless
  SCALED_COMPONENT_OFFSET (0x0800) is set without UNSCALED_COMPONENT_OFFSET
  (0x1000), in which case the offset vector is scaled by the same 2x2
  transform. Point arguments (non-XY) name a point index in the parent
  outline built so far and a point index in the transformed component
  (8- or 16-bit); the component is translated so the two points coincide,
  and an out-of-range index fails the extraction. Transform records are
  bounds-checked before reading.
- Returned arrays x/y/on_curve/contour_end are malloc/realloc-owned; release
  with `qwf_outline_free` (also resets the struct). Failure returns 0 and the
  struct is left zero/valid for free.
- `x_min/y_min/x_max/y_max` are the extrema of the stored (rounded and
  clamped) points after all component transforms; an empty glyph leaves them
  zero. This is the outline point box, not the glyf header bbox and not a
  hinted or scan-converted bounding box.

Malformed/truncated inputs are rejected along checked reads; unit tests sweep
all truncation lengths of a synthetic sfnt containing simple, empty and
composite glyphs. This is not a complete OpenType sanitizer or a shaping
engine; CFF/Type1, vertical metrics, GPOS/GSUB and variable fonts are out of
scope. Version 0.1/ABI 1 is experimental.

## CFF (Type 2 charstrings)

Functions take a borrowed bare CFF table (not the enclosing OTF wrapper) and
perform no global initialization or caching.

- `qwf_cff_glyph_count`: parses the CFF header/top dict to the CharStrings
  INDEX count; invalid input returns 0.
- `qwf_cff_glyph_outline`: resets caller-owned `QwfCffGlyph`, initializes
  `units_per_em=1000`, resolves local/global subroutines (depth limit 10),
  interprets Type 2 charstrings, and flattens curves into float vertices.
  `x`/`y`/`contour_end` are malloc/realloc-owned; `contour_end[i]` is the
  inclusive last point of contour i (CFF convention, unlike TrueType's
  exclusive ends). Missing/invalid/unsupported charstrings or OOM return 0;
  a failed call releases its partial output. Call `qwf_cff_glyph_free` (also
  resets the struct) for success. Reuse requires zeroed/cleared storage; the
  function overwrites prior pointer fields without freeing them first.
- `qwf_cff_gid_for_name`: matches standard strings `.notdef`..`asciitilde`
  and custom String INDEX entries against the charset; returns 1 and writes
  GID when present, 0 leaves the output unchanged.
- `qwf_cff_gid_for_cid`: for CID-keyed CFF resolves CID through the charset,
  returning 1/0 similarly. Inherited behavior maps CID 0 to GID 0 on the
  synthetic two-glyph fixtures.
- `qwf_cff_font_transform`: returns `[a b c d e f]` top-dict FontMatrix or
  the default `[0.001 0 0 0.001 0 0]`; `qwf_cff_font_matrix` extracts diagonal
  a,d. NULL outputs are ignored.

Inherited scope: bare CFF only (no OTF sfnt wrapper extraction here), Type 2
charstring operator subset, fixed curve flattening, subroutine depth 10.
Not a complete CFF sanitizer, hinting interpreter, variable/CFF2 engine or
shaping system. Unit fixtures are the project-authored tiny CFF binaries
copied from PDF tests; no external font data was imported.

## Type 1 (`/FontFile`)

- `qwf_type1_probe`: returns 1 when the byte range starts with a supported
  Type 1 program signature, 0 otherwise.
- `qwf_type1_glyph_count`: parses the encrypted private section and returns
  the declared CharStrings count; invalid programs return 0.
- `qwf_type1_gid_for_name`: maps a PostScript glyph name to GID; returns 1
  on a hit and writes out_gid, 0 otherwise (output unchanged).
- `qwf_type1_glyph_outline`: initializes the caller's struct (zero/cleared
  storage required; prior pointers are overwritten without freeing), parses
  header/private data, decrypts eexec/charstrings with `/lenIV`, resolves
  local Subrs and interprets Type 1 operators. Coordinates are float in
  **1/1000-em units, y up**; `units_per_em=1000`; `contour_end` is the
  inclusive last point per contour; curves are flattened into vertices.
  Returns 1 on success, 0 for corrupt/unsupported input or allocation
  failure; a failed call releases its partial output. Release success with
  `qwf_type1_glyph_free` (also resets the struct). NULL pointers are handled
  safely.
- Scope: the inherited Type 1 charstring subset, synthetic and embedded
  `/FontFile` programs; no Type 2 CFF wrapper mixing, no OpenType layout
  tables, no font caching, no complete PostScript interpreter and no
  guarantee against every hostile input beyond the tested parser checks.

## Standard-14 font metadata

`QwfStd14Font` has `NONE=0` and 14 faces (4 Helvetica, 4 Times, 4 Courier,
Symbol, ZapfDingbats). `qwf_std14_identify(base_font, encoding_name)`
normalizes case/separators/subset prefixes and recognizes built-in encoding
names; unknown returns NONE. The remaining functions mirror the inherited
PDF metadata contract:

- `canonical_name`, `family`, `is_symbolic`, `is_text`, `weight` (400/700),
  `italic`, `monospace`, `serif`, `replacement_builtin` (host asset hint),
  `host_family` index 0..2 or NULL when exhausted. NONE returns NULL/0/zero
  metadata as appropriate.
- `afm_width(font, code)` returns the authored built-in AFM advance in
  1/1000 em, zero when no metric exists. It covers ASCII 32..126 for the 12
  text faces and 32..255 for Symbol/ZapfDingbats; extended Latin metrics are
  intentionally not provided (caller's PDF /Widths remains authoritative).
- `symbol_unicode(font, code, &out)` returns 1 and writes the scalar for
  Symbol/ZapfDingbats mapping, 0 leaves output untouched. `symbol_name`
  returns the standard glyph name or NULL. These functions only have mapping
  data for the two symbolic faces.

Data provenance: see [STANDARD14-DATA.md](STANDARD14-DATA.md). This module is
metadata only: no glyph outlines, embedded font bytes, font substitution
engine or shaping. Standard-14 symbolic encodings must not be treated as
Latin text.

## Advance-width precedence

`QwfWidthSource` values: `NONE=0`, `PDF=1`, `STANDARD14_AFM=2`,
`REPLACEMENT=3`, `DEFAULT=4`. `QwfWidthInput` carries `struct_size`, optional
Standard-14 face, `has_pdf_width`/`pdf_width`, raw `code`,
`replacement_known`/`replacement_advance`, and `embedded`.
`qwf_width_input_init` zeroes the struct and sets `struct_size`/NONE.

`qwf_width_resolve(input, out)` zeroes and sizes `out`, then applies:

1. explicit PDF width (`has_pdf_width` non-zero), source PDF, not estimate;
2. non-embedded Standard-14 AFM lookup by code when nonzero, source
   STANDARD14_AFM, not estimate;
3. known replacement advance, source REPLACEMENT, estimate;
4. constant 500, source DEFAULT, estimate.

`out.replacement_advance` is the known replacement value (or zero) for
diagnostics, independent of which width won; `original_advance` is the width
used for original positioning and is never overridden by a replacement
estimate. NULL output returns 0; NULL input zeroes valid output and returns
0. Advances are 1/1000 em. Reading PDF `/Widths` dictionaries is deliberately
left to the PDF package; this API is pure precedence/metric selection.

## CFF subsetting with stable glyph IDs

`qwf_cff_subset_keep_gids` takes a writable bare CFF 1 table, its size and
a borrowed array of 16-bit glyph IDs. It keeps .notdef and each requested
Type 2 program byte for byte, repacks the CharStrings INDEX, replaces other
programs with endchar, and clears the unused tail. Duplicates are accepted.
An empty request keeps .notdef alone. Glyph numbering, table length, charset
and subroutines are preserved. The caller supplies composite dependencies
and handles any enclosing OpenType checksums. No allocation is required.

The return value is 1 on success. An invalid list, out-of-range ID or
unusable INDEX yields 0 before any write. This operation expects a valid
CFF table and does not validate the execution of individual programs.
