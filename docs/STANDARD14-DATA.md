# Standard-14 data provenance and license note

Date: 2026-12-20. Source extracted from project-authored
`libraries/quirewise-pdf/src/font/pdf_font_standard14.c`.

- The 14 standard PDF font names, style associations, ASCII AFM advance
  widths and Symbol/ZapfDingbats built-in code mappings are public standard
  data defined by PDF 32000 and related Adobe conventions.
- The inherited source header records that these constants were authored for
  this project and checked offline against independent readers (Ghostscript
  10.07.1 metrics; Unicode vendor Symbol/ZapfDingbats mappings). Nothing was
  copied from a third-party font package or generated table file; no
  external tool is required to build or test.
- `quirewise-font` is Apache-2.0-licensed and adds no external font binary, AFM
  file or copied table. The extraction preserves the existing constants and
  behavior (23,250 old/new comparisons, zero differences); it does not add
  extended Latin metrics.
- This note is an engineering provenance record, not an independent legal
  opinion or a font license grant. Standard names/metrics are factual data;
  the project does not claim exclusivity over them.
