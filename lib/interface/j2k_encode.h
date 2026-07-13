#ifndef GOOPENJPEG_J2K_ENCODE_H
#define GOOPENJPEG_J2K_ENCODE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Encode little-endian colour-by-pixel samples to JPEG 2000.
 * compression_ratios: NULL / nr_ratios==0 => lossless (DWT 5-3).
 * On success *output is malloc'd; caller frees with free() / goopenjpeg_free.
 * Returns 0 on success, positive OpenJPEG-style status otherwise.
 */
int j2k_encode(
    const unsigned char* src,
    size_t src_len,
    unsigned int columns,
    unsigned int rows,
    unsigned int samples_per_pixel,
    unsigned int bits_stored,
    unsigned int is_signed,
    unsigned int colourspace,
    unsigned int use_mct,
    const double* compression_ratios,
    unsigned int nr_ratios,
    int codec_format,
    unsigned char** output,
    size_t* output_len
);

#ifdef __cplusplus
}
#endif

#endif
