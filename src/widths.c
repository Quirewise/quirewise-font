/*
 * Advance-width precedence extracted from PDF font width resolver.
 * Original PDF metrics always win; estimates are explicitly marked.
 */
#include "quirewise/font/font.h"

#include <string.h>

void qwf_width_input_init(QwfWidthInput *input) {
    if (input == NULL) {
        return;
    }
    memset(input, 0, sizeof(*input));
    input->struct_size = sizeof(*input);
    input->standard14 = QWF_STD14_NONE;
}

int qwf_width_resolve(const QwfWidthInput *input, QwfWidth *out) {
    double original = 0.0;
    QwfWidthSource source = QWF_WIDTH_SOURCE_NONE;
    int estimate = 0;
    if (out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->struct_size = sizeof(*out);
    if (input == NULL) {
        return 0;
    }
    out->replacement_advance = input->replacement_known
                                   ? input->replacement_advance
                                   : 0.0;
    if (input->has_pdf_width) {
        original = input->pdf_width;
        source = QWF_WIDTH_SOURCE_PDF;
    } else if (!input->embedded && input->standard14 != QWF_STD14_NONE) {
        uint16_t afm = qwf_std14_afm_width(input->standard14, input->code);
        if (afm != 0u) {
            original = (double)afm;
            source = QWF_WIDTH_SOURCE_STANDARD14_AFM;
        }
    }
    if (source == QWF_WIDTH_SOURCE_NONE && input->replacement_known) {
        original = input->replacement_advance;
        source = QWF_WIDTH_SOURCE_REPLACEMENT;
        estimate = 1;
    }
    if (source == QWF_WIDTH_SOURCE_NONE) {
        original = 500.0;
        source = QWF_WIDTH_SOURCE_DEFAULT;
        estimate = 1;
    }
    out->original_advance = original;
    out->source = source;
    out->width_is_estimate = estimate;
    return 1;
}
