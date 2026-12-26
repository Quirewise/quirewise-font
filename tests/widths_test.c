#include "quirewise/font/font.h"
#include <stdio.h>
#include <string.h>

static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { failures++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

int main(void) {
    QwfWidthInput in;
    QwfWidth out;
    memset(&out, 0xa5, sizeof(out));
    qwf_width_input_init(&in);
    CHECK(in.struct_size == sizeof(in) && in.standard14 == QWF_STD14_NONE);
    CHECK(in.has_pdf_width == 0 && in.pdf_width == 0.0 && in.code == 0u &&
          in.replacement_known == 0 && in.replacement_advance == 0.0 && in.embedded == 0);
    qwf_width_input_init(NULL);
    CHECK(qwf_width_resolve(NULL, NULL) == 0);
    CHECK(qwf_width_resolve(&in, NULL) == 0);
    memset(&out, 0xa5, sizeof(out));
    CHECK(qwf_width_resolve(NULL, &out) == 0 && out.struct_size == sizeof(out) && out.original_advance == 0.0);

    /* No metrics -> final 500 estimate. */
    in.replacement_known = 0;
    in.replacement_advance = 123.0;
    CHECK(qwf_width_resolve(&in, &out) == 1);
    CHECK(out.original_advance == 500.0 && out.replacement_advance == 0.0);
    CHECK(out.source == QWF_WIDTH_SOURCE_DEFAULT && out.width_is_estimate == 1);

    /* Replacement is used only when original metric absent. */
    in.replacement_known = 1;
    in.replacement_advance = 610.5;
    CHECK(qwf_width_resolve(&in, &out) == 1);
    CHECK(out.original_advance == 610.5 && out.replacement_advance == 610.5);
    CHECK(out.source == QWF_WIDTH_SOURCE_REPLACEMENT && out.width_is_estimate == 1);

    /* Explicit PDF width wins over replacement. */
    in.has_pdf_width = 1;
    in.pdf_width = 722.0;
    CHECK(qwf_width_resolve(&in, &out) == 1);
    CHECK(out.original_advance == 722.0 && out.replacement_advance == 610.5);
    CHECK(out.source == QWF_WIDTH_SOURCE_PDF && out.width_is_estimate == 0);

    /* Non-embedded standard-14 uses AFM unless PDF width exists. */
    in.has_pdf_width = 0;
    in.standard14 = QWF_STD14_HELVETICA;
    in.code = 'A';
    CHECK(qwf_width_resolve(&in, &out) == 1);
    CHECK(out.original_advance == 667.0 && out.source == QWF_WIDTH_SOURCE_STANDARD14_AFM);
    CHECK(out.width_is_estimate == 0 && out.replacement_advance == 610.5);
    in.code = 31u;
    CHECK(qwf_width_resolve(&in, &out) == 1 && out.original_advance == 610.5 &&
          out.source == QWF_WIDTH_SOURCE_REPLACEMENT);
    /* Embedded standard-14 does not use built-in AFM. */
    in.embedded = 1;
    in.code = 'A';
    CHECK(qwf_width_resolve(&in, &out) == 1 && out.original_advance == 610.5 &&
          out.source == QWF_WIDTH_SOURCE_REPLACEMENT);
    /* Original PDF width still wins even when embedded/standard-14. */
    in.has_pdf_width = 1;
    in.pdf_width = 0.0;
    CHECK(qwf_width_resolve(&in, &out) == 1 && out.original_advance == 0.0 &&
          out.source == QWF_WIDTH_SOURCE_PDF && out.width_is_estimate == 0);
    if (failures) { fprintf(stderr, "widths_test: %d failures/%d checks\n", failures, checks); return 1; }
    printf("widths_test: %d checks passed\n", checks);
    return 0;
}
