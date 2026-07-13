#ifndef GOOPENJPEG_OUTSTREAM_H
#define GOOPENJPEG_OUTSTREAM_H

#include <openjpeg.h>
#include <stddef.h>

typedef struct outstream {
    unsigned char* data;
    OPJ_UINT64 capacity;
    OPJ_UINT64 size;
    OPJ_UINT64 offset;
} outstream_t;

outstream_t* outstream_create(OPJ_UINT64 initial_capacity);

void outstream_destroy(outstream_t* stream);

/* Steal the buffer; stream->data becomes NULL. Caller must free with free(). */
unsigned char* outstream_detach(outstream_t* stream, OPJ_UINT64* size_out);

OPJ_SIZE_T out_write(void* src, OPJ_SIZE_T nr_bytes, void* user_data);

OPJ_BOOL out_seek(OPJ_OFF_T offset, void* user_data);

OPJ_OFF_T out_skip(OPJ_OFF_T offset, void* user_data);

#endif
