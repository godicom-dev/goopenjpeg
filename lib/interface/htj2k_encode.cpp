#include "htj2k_encode.h"

#include <cstring>
#include <new>
#include <vector>

#include "ojph_codestream.h"
#include "ojph_file.h"
#include "ojph_mem.h"
#include "ojph_params.h"

namespace {

unsigned int bytes_per_pixel(unsigned int bits_stored)
{
    if (bits_stored > 0 && bits_stored <= 8) {
        return 1;
    }
    if (bits_stored > 8 && bits_stored <= 16) {
        return 2;
    }
    return 0;
}

int read_sample(
    const unsigned char* data,
    unsigned int bpp,
    unsigned int bits_stored,
    unsigned int is_signed,
    ojph::si32* out)
{
    if (bpp == 1) {
        unsigned char value = data[0];
        if (bits_stored < 8) {
            unsigned char unsigned_mask = (unsigned char)(0xFFu >> (8 - bits_stored));
            unsigned char signed_mask = (unsigned char)(0xFFu << bits_stored);
            unsigned char bit_flag = (unsigned char)(1u << (bits_stored - 1));
            if (is_signed && (bit_flag & value)) {
                value = (unsigned char)(value | signed_mask);
            } else {
                value = (unsigned char)(value & unsigned_mask);
            }
        }
        *out = is_signed ? (ojph::si32)(signed char)value : (ojph::si32)value;
        return 0;
    }
    if (bpp == 2) {
        unsigned short value = (unsigned short)(data[0] | (data[1] << 8));
        if (bits_stored < 16) {
            unsigned short unsigned_mask = (unsigned short)(0xFFFFu >> (16 - bits_stored));
            unsigned short signed_mask = (unsigned short)(0xFFFFu << bits_stored);
            unsigned short bit_flag = (unsigned short)(1u << (bits_stored - 1));
            if (is_signed && (bit_flag & value)) {
                value = (unsigned short)(value | signed_mask);
            } else {
                value = (unsigned short)(value & unsigned_mask);
            }
        }
        *out = is_signed ? (ojph::si32)(short)value : (ojph::si32)value;
        return 0;
    }
    return 50;
}

void fill_line(
    ojph::line_buf* line,
    const unsigned char* src,
    unsigned int width,
    unsigned int row,
    unsigned int comp,
    unsigned int spp,
    unsigned int bpp,
    unsigned int bits_stored,
    unsigned int is_signed)
{
    const unsigned char* row_base = src + (size_t)row * width * spp * bpp;
    for (unsigned int x = 0; x < width; ++x) {
        const unsigned char* sample = row_base + ((size_t)x * spp + comp) * bpp;
        ojph::si32 value = 0;
        if (read_sample(sample, bpp, bits_stored, is_signed, &value) != 0) {
            value = 0;
        }
        if (line->flags & ojph::line_buf::LFT_INTEGER) {
            line->i32[x] = value;
        } else {
            line->f32[x] = (float)value;
        }
    }
}

const char* progression_name(unsigned int progression_order)
{
    return progression_order == 1 ? "RPCL" : "LRCP";
}

unsigned int default_decompositions(unsigned int columns, unsigned int rows)
{
    unsigned int num = 5;
    while (num > 1 && ((1u << (num - 1)) > columns || (1u << (num - 1)) > rows)) {
        --num;
    }
    return num;
}

float lossy_qstep(const double* compression_ratios, unsigned int nr_ratios)
{
    if (compression_ratios == NULL || nr_ratios == 0) {
        return 0.01f;
    }
    double ratio = compression_ratios[nr_ratios - 1];
    if (ratio < 1.0) {
        ratio = 1.0;
    }
    float qstep = (float)(0.1 / ratio);
    if (qstep < 0.00001f) {
        qstep = 0.00001f;
    }
    if (qstep > 0.5f) {
        qstep = 0.5f;
    }
    return qstep;
}

} // namespace

extern "C" int htj2k_encode(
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
    size_t* output_len)
{
    if (src == NULL || output == NULL || output_len == NULL) {
        return 50;
    }
    *output = NULL;
    *output_len = 0;

    unsigned int bpp = bytes_per_pixel(bits_stored);
    if (bpp == 0) {
        return 50;
    }
    if (samples_per_pixel != 1 && samples_per_pixel != 3) {
        return 51;
    }
    if (rows < 1 || rows > 0xFFFF || columns < 1 || columns > 0xFFFF) {
        return 52;
    }
    if (is_signed > 1 || progression_order > 1) {
        return 54;
    }
    if (samples_per_pixel != 3) {
        use_color_transform = 0;
    }

    size_t expected = (size_t)rows * columns * samples_per_pixel * bpp;
    if (src_len != expected) {
        return 55;
    }

    const bool lossless = (compression_ratios == NULL || nr_ratios == 0);

    try {
        ojph::codestream codestream;

        ojph::param_siz siz = codestream.access_siz();
        siz.set_image_extent(ojph::point(columns, rows));
        siz.set_num_components(samples_per_pixel);
        for (ojph::ui32 c = 0; c < samples_per_pixel; ++c) {
            siz.set_component(c, ojph::point(1, 1), bits_stored, is_signed != 0);
        }
        siz.set_image_offset(ojph::point(0, 0));
        siz.set_tile_size(ojph::size(columns, rows));
        siz.set_tile_offset(ojph::point(0, 0));

        ojph::param_cod cod = codestream.access_cod();
        cod.set_num_decomposition(default_decompositions(columns, rows));
        cod.set_block_dims(64, 64);
        cod.set_progression_order(progression_name(progression_order));
        cod.set_color_transform(use_color_transform != 0);
        cod.set_reversible(lossless);
        if (!lossless) {
            codestream.access_qcd().set_irrev_quant(lossy_qstep(compression_ratios, nr_ratios));
        }
        codestream.set_planar(false);

        ojph::mem_outfile mem;
        mem.open(1 << 20, true);
        codestream.write_headers(&mem);

        ojph::ui32 next_comp = 0;
        ojph::line_buf* cur_line = codestream.exchange(NULL, next_comp);
        for (ojph::ui32 y = 0; y < rows; ++y) {
            for (ojph::ui32 c = 0; c < samples_per_pixel; ++c) {
                if (next_comp != c) {
                    return 56;
                }
                fill_line(cur_line, src, columns, y, c, samples_per_pixel, bpp, bits_stored, is_signed);
                cur_line = codestream.exchange(cur_line, next_comp);
            }
        }

        codestream.flush();
        codestream.close();

        size_t used = mem.get_used_size();
        if (used == 0) {
            return 25;
        }
        unsigned char* out = (unsigned char*)malloc((size_t)used);
        if (out == NULL) {
            return 20;
        }
        memcpy(out, mem.get_data(), (size_t)used);
        *output = out;
        *output_len = (size_t)used;
        return 0;
    } catch (...) {
        return 25;
    }
}
