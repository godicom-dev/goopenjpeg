#ifndef GOOPENJPEG_HTJ2K_ENCODE_H
#define GOOPENJPEG_HTJ2K_ENCODE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Encode little-endian colour-by-pixel samples to HTJ2K (JPEG 2000 Part 15).
 *
 * progression_order: 0 = LRCP (.201), 1 = RPCL (.202).
 * compression_ratios: NULL / nr_ratios==0 => lossless (reversible 5/3).
 * On success *output is malloc'd; caller frees with free() / goopenjpeg_free.
 * Returns 0 on success, positive error code otherwise.
 */
int htj2k_encode(
    const unsigned char* src,
    size_t src_len,
    unsigned int columns,
    unsigned int rows,
    unsigned int samples_per_pixel,
    unsigned int bits_stored,
    unsigned int is_signed,
    unsigned int use_color_transform,
    unsigned int progression_order,
    const double* compression_ratios,
    unsigned int nr_ratios,
    unsigned char** output,
    size_t* output_len);

#ifdef __cplusplus
}
#endif

#endif
