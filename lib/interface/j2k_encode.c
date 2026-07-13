#include "j2k_encode.h"
#include "outstream.h"

#include <openjpeg.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE OPJ_J2K_STREAM_CHUNK_SIZE

static unsigned int bytes_per_pixel_for(unsigned int bits_stored)
{
    if (bits_stored > 0 && bits_stored <= 8) {
        return 1;
    }
    if (bits_stored > 8 && bits_stored <= 16) {
        return 2;
    }
    if (bits_stored > 16 && bits_stored <= 24) {
        return 4;
    }
    return 0;
}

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
    size_t* output_len)
{
    if (src == NULL || output == NULL || output_len == NULL) {
        return 50;
    }
    *output = NULL;
    *output_len = 0;

    unsigned int bpp = bytes_per_pixel_for(bits_stored);
    if (bpp == 0) {
        return 50;
    }
    switch (samples_per_pixel) {
    case 1:
    case 3:
    case 4:
        break;
    default:
        return 51;
    }
    if (rows < 1 || rows > 0xFFFF || columns < 1 || columns > 0xFFFF) {
        return 52;
    }
    if (is_signed > 1) {
        return 54;
    }
    OPJ_UINT64 expected = (OPJ_UINT64)rows * columns * samples_per_pixel * bpp;
    if (src_len != (size_t)expected) {
        return 55;
    }
    if (codec_format != OPJ_CODEC_J2K && codec_format != OPJ_CODEC_JP2) {
        return 10;
    }
    if (samples_per_pixel != 3 || colourspace != OPJ_CLRSPC_SRGB) {
        use_mct = 0;
    }

    unsigned int return_code = 0;
    opj_cparameters_t parameters;
    opj_stream_t* stream = NULL;
    opj_codec_t* codec = NULL;
    opj_image_t* image = NULL;
    outstream_t* out = NULL;

    opj_set_default_encoder_parameters(&parameters);
    parameters.tcp_mct = (int)use_mct;
    // parameters.cod_format is unused by opj_create_compress path; keep 0/1 legacy unused.
    parameters.cod_format = (codec_format == OPJ_CODEC_JP2) ? 1 : 0;

    // Reduce resolutions for small images (default 6 fails on e.g. 8×8).
    while (parameters.numresolution > 1
        && ((1u << (parameters.numresolution - 1)) > columns
            || (1u << (parameters.numresolution - 1)) > rows)) {
        parameters.numresolution--;
    }

    if (nr_ratios > 0 && compression_ratios != NULL) {
        if (nr_ratios > 100) {
            return 11;
        }
        parameters.irreversible = 1;
        parameters.cp_disto_alloc = 1;
        parameters.tcp_numlayers = (int)nr_ratios;
        for (unsigned int i = 0; i < nr_ratios; i++) {
            if (compression_ratios[i] < 1.0) {
                return 13;
            }
            parameters.tcp_rates[i] = (float)compression_ratios[i];
            if (nr_ratios == 1 && compression_ratios[i] == 1.0) {
                parameters.irreversible = 0;
            }
        }
    }

    opj_image_cmptparm_t* cmptparm = (opj_image_cmptparm_t*)calloc(
        samples_per_pixel, sizeof(opj_image_cmptparm_t));
    if (cmptparm == NULL) {
        return 20;
    }
    for (unsigned int i = 0; i < samples_per_pixel; i++) {
        cmptparm[i].prec = bits_stored;
        cmptparm[i].sgnd = is_signed;
        cmptparm[i].dx = 1;
        cmptparm[i].dy = 1;
        cmptparm[i].w = columns;
        cmptparm[i].h = rows;
    }

    image = opj_image_create(samples_per_pixel, cmptparm, (OPJ_COLOR_SPACE)colourspace);
    free(cmptparm);
    if (image == NULL) {
        return 21;
    }

    image->x0 = (OPJ_UINT32)parameters.image_offset_x0;
    image->y0 = (OPJ_UINT32)parameters.image_offset_y0;
    image->x1 = image->x0 + columns;
    image->y1 = image->y0 + rows;

    OPJ_UINT64 nr_pixels = (OPJ_UINT64)rows * columns;
    const unsigned char* data = src;
    if (bpp == 1) {
        unsigned char unsigned_mask = (unsigned char)(0xFF >> (8 - bits_stored));
        unsigned char signed_mask = (unsigned char)(0xFF << bits_stored);
        unsigned char bit_flag = (unsigned char)(1 << (bits_stored - 1));
        int do_masking = bits_stored < 8;
        for (OPJ_UINT64 ii = 0; ii < nr_pixels; ii++) {
            for (unsigned int p = 0; p < samples_per_pixel; p++) {
                unsigned char value = *data++;
                if (do_masking) {
                    if (is_signed && (bit_flag & value)) {
                        value = (unsigned char)(value | signed_mask);
                    } else {
                        value = (unsigned char)(value & unsigned_mask);
                    }
                }
                image->comps[p].data[ii] = is_signed ? (OPJ_INT32)(signed char)value : value;
            }
        }
    } else if (bpp == 2) {
        unsigned short unsigned_mask = (unsigned short)(0xFFFF >> (16 - bits_stored));
        unsigned short signed_mask = (unsigned short)(0xFFFF << bits_stored);
        unsigned short bit_flag = (unsigned short)(1 << (bits_stored - 1));
        int do_masking = bits_stored < 16;
        for (OPJ_UINT64 ii = 0; ii < nr_pixels; ii++) {
            for (unsigned int p = 0; p < samples_per_pixel; p++) {
                unsigned char temp1 = *data++;
                unsigned char temp2 = *data++;
                unsigned short value = (unsigned short)((temp2 << 8) + temp1);
                if (do_masking) {
                    if (is_signed && (bit_flag & value)) {
                        value = (unsigned short)(value | signed_mask);
                    } else {
                        value = (unsigned short)(value & unsigned_mask);
                    }
                }
                image->comps[p].data[ii] = is_signed ? (OPJ_INT32)(short)value : value;
            }
        }
    } else {
        unsigned int unsigned_mask = 0xFFFFFFFFu >> (32 - bits_stored);
        unsigned int signed_mask = 0xFFFFFFFFu << bits_stored;
        unsigned int bit_flag = 1u << (bits_stored - 1);
        int do_masking = bits_stored < 32;
        for (OPJ_UINT64 ii = 0; ii < nr_pixels; ii++) {
            for (unsigned int p = 0; p < samples_per_pixel; p++) {
                unsigned int value = (unsigned int)data[0]
                    | ((unsigned int)data[1] << 8)
                    | ((unsigned int)data[2] << 16)
                    | ((unsigned int)data[3] << 24);
                data += 4;
                if (do_masking) {
                    if (is_signed && (bit_flag & value)) {
                        value = value | signed_mask;
                    } else {
                        value = value & unsigned_mask;
                    }
                }
                image->comps[p].data[ii] = is_signed ? (OPJ_INT32)(int)value : (OPJ_INT32)value;
            }
        }
    }

    if (codec_format == OPJ_CODEC_JP2) {
        codec = opj_create_compress(OPJ_CODEC_JP2);
    } else {
        codec = opj_create_compress(OPJ_CODEC_J2K);
    }
    if (codec == NULL) {
        return_code = 22;
        goto failure;
    }

    if (!opj_setup_encoder(codec, &parameters, image)) {
        return_code = 23;
        goto failure;
    }

    out = outstream_create(BUFFER_SIZE);
    if (out == NULL) {
        return_code = 24;
        goto failure;
    }

    stream = opj_stream_create(BUFFER_SIZE, OPJ_FALSE);
    if (stream == NULL) {
        return_code = 24;
        goto failure;
    }
    opj_stream_set_user_data(stream, out, NULL);
    opj_stream_set_write_function(stream, out_write);
    opj_stream_set_skip_function(stream, out_skip);
    opj_stream_set_seek_function(stream, out_seek);

    if (!opj_start_compress(codec, image, stream)
        || !opj_encode(codec, stream)
        || !opj_end_compress(codec, stream)) {
        return_code = 25;
        goto failure;
    }

    OPJ_UINT64 size = 0;
    unsigned char* buf = outstream_detach(out, &size);
    outstream_destroy(out);
    out = NULL;

    opj_stream_destroy(stream);
    opj_destroy_codec(codec);
    opj_image_destroy(image);

    *output = buf;
    *output_len = (size_t)size;
    return 0;

failure:
    if (stream != NULL) {
        opj_stream_destroy(stream);
    }
    if (codec != NULL) {
        opj_destroy_codec(codec);
    }
    if (image != NULL) {
        opj_image_destroy(image);
    }
    if (out != NULL) {
        outstream_destroy(out);
    }
    return (int)return_code;
}
