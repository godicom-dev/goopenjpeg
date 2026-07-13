#include "outstream.h"

#include <stdlib.h>
#include <string.h>

static OPJ_BOOL outstream_ensure(outstream_t* stream, OPJ_UINT64 need)
{
    if (stream == NULL) {
        return OPJ_FALSE;
    }
    if (need <= stream->capacity) {
        return OPJ_TRUE;
    }
    OPJ_UINT64 cap = stream->capacity ? stream->capacity : 4096;
    while (cap < need) {
        cap *= 2;
    }
    unsigned char* p = (unsigned char*)realloc(stream->data, (size_t)cap);
    if (p == NULL) {
        return OPJ_FALSE;
    }
    stream->data = p;
    stream->capacity = cap;
    return OPJ_TRUE;
}

outstream_t* outstream_create(OPJ_UINT64 initial_capacity)
{
    outstream_t* stream = (outstream_t*)calloc(1, sizeof(outstream_t));
    if (stream == NULL) {
        return NULL;
    }
    if (initial_capacity == 0) {
        initial_capacity = 4096;
    }
    stream->data = (unsigned char*)malloc((size_t)initial_capacity);
    if (stream->data == NULL) {
        free(stream);
        return NULL;
    }
    stream->capacity = initial_capacity;
    return stream;
}

void outstream_destroy(outstream_t* stream)
{
    if (stream == NULL) {
        return;
    }
    free(stream->data);
    free(stream);
}

unsigned char* outstream_detach(outstream_t* stream, OPJ_UINT64* size_out)
{
    if (stream == NULL) {
        return NULL;
    }
    unsigned char* data = stream->data;
    if (size_out != NULL) {
        *size_out = stream->size;
    }
    stream->data = NULL;
    stream->capacity = 0;
    stream->size = 0;
    stream->offset = 0;
    return data;
}

OPJ_SIZE_T out_write(void* src, OPJ_SIZE_T nr_bytes, void* user_data)
{
    outstream_t* stream = (outstream_t*)user_data;
    if (stream == NULL || src == NULL) {
        return (OPJ_SIZE_T)-1;
    }
    OPJ_UINT64 end = stream->offset + (OPJ_UINT64)nr_bytes;
    if (!outstream_ensure(stream, end)) {
        return (OPJ_SIZE_T)-1;
    }
    memcpy(stream->data + stream->offset, src, nr_bytes);
    stream->offset = end;
    if (end > stream->size) {
        stream->size = end;
    }
    return nr_bytes;
}

OPJ_BOOL out_seek(OPJ_OFF_T offset, void* user_data)
{
    outstream_t* stream = (outstream_t*)user_data;
    if (stream == NULL || offset < 0) {
        return OPJ_FALSE;
    }
    if ((OPJ_UINT64)offset > stream->size) {
        if (!outstream_ensure(stream, (OPJ_UINT64)offset)) {
            return OPJ_FALSE;
        }
        memset(stream->data + stream->size, 0, (size_t)((OPJ_UINT64)offset - stream->size));
        stream->size = (OPJ_UINT64)offset;
    }
    stream->offset = (OPJ_UINT64)offset;
    return OPJ_TRUE;
}

OPJ_OFF_T out_skip(OPJ_OFF_T offset, void* user_data)
{
    outstream_t* stream = (outstream_t*)user_data;
    if (stream == NULL) {
        return -1;
    }
    OPJ_INT64 new_offset = (OPJ_INT64)stream->offset + offset;
    if (new_offset < 0) {
        return -1;
    }
    if (!out_seek(new_offset, stream)) {
        return -1;
    }
    return offset;
}
