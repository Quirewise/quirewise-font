# Quirewise Font

Version 0.1.0 / ABI 1 · Apache-2.0 · pure C11, no dependencies or global state.

Standalone **Font** data access extracted from PDF `pdf_glyph.c`,
`pdf_cff_glyph.c`, `pdf_type1_glyph.c`, `pdf_font_standard14.c` and the pure
width-precedence resolver in `pdf_font_widths.c`, without PDF objects, font
caches or shaping.

- `QwfOutline` + `qwf_truetype_outline`: simple-glyph contours and composite
  glyph translation, quadratic on/off-curve points in font units.
  `qwf_outline_bounds` returns tight `x_min,y_min,x_max,y_max` over every
  stored TrueType outline point (on- and off-curve) as doubles in font units;
  it does not trust the header's declared bbox.
- `qwf_truetype_units_per_em`, `qwf_truetype_gid_for_code` (Unicode cmap
  formats and legacy Mac Roman fallback), `qwf_truetype_advance_1000`.
- `qwf_outline_free`, ABI/version queries. Input font bytes are borrowed for
  one call; only returned outlines are malloc-owned. No global allocation.
- **CFF (Type 2 charstrings)**: `qwf_cff_glyph_count`, flattened polyline
  `qwf_cff_glyph_outline` / `qwf_cff_glyph_free`, charset lookups by glyph
  name or CID, `qwf_cff_glyph_bounds` (tight x_min/y_min/x_max/y_max of the
  flattened outline in charstring units, no transform), and top-dict font
  transform/matrix queries. Subroutines,
  flex/alternate curves and private dicts follow the inherited interpreter.
- **Type 1 (`/FontFile`)**: `qwf_type1_probe`, charstring count, glyph-name
  lookup, flattened `qwf_type1_glyph_outline` and free. The inherited parser
  performs clear-text header/private-section parsing, eexec decryption,
  charstring number decoding/subroutines and cubic flattening;
  `qwf_type1_glyph_bounds` gives the same tight bounds over all stored
  outline points.
- **Standard-14 PDF font metadata**: `qwf_std14_identify`, canonical/family/
  style queries, built-in AFM advance widths (1/1000 em) and Symbol/
  ZapfDingbats code → Unicode/glyph-name mappings. Authored public-standard
  data, provenance in [docs/STANDARD14-DATA.md](docs/STANDARD14-DATA.md).
  `qwf_std14_symbol_code` reverses those tables (lowest code 32..255 mapping
  to a Unicode value); `qwf_std14_symbol_code_by_name` looks a code up by
  exact glyph name; `qwf_std14_symbol_name_by_unicode` returns the glyph
  name for a Unicode value through that lowest-code lookup.
- **Advance-width precedence**: `qwf_width_input_init` / `qwf_width_resolve`
  choose explicit PDF width, then non-embedded Standard-14 AFM, then
  replacement estimate, then 500 fallback; original vs estimate and source
  enum are explicit. PDF dictionary `/Widths` traversal remains in PDF.

Scope limits: OpenType layout tables, GSUB/GPOS and variable fonts are not
implemented; CFF curves are flattened.
`qwf_cff_subset_keep_gids` subsets Type 2 programs with stable IDs and table size. TrueType composite
scale, x/y scale and 2x2 transforms and point-matching (non-XY) arguments
are applied, coordinates are rounded to int16, and the outline point bounds
fields are computed. See [docs/API.md](docs/API.md).

```sh
cmake -S . -B build-font -DQUIREWISE_FONT_WARNINGS_AS_ERRORS=ON
cmake --build build-font && ctest --test-dir build-font --output-on-failure
```

Installed consumers use `find_package(QuirewiseFont CONFIG REQUIRED)` and
target `Quirewise::Font`.

## Attribution

Quirewise Font is licensed under [Apache-2.0](LICENSE). Earlier Quirewise code retains the following notice.

```text
MIT License

Copyright (c) 2026 Quirewise contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
