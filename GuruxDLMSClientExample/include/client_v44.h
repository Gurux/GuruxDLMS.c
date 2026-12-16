#pragma once
#include "ciphering.h"
#include "gxv44.h"
#include "errorcodes.h"
#include "gxmem.h"
#include <string.h>

/* Single connection owned by this CLI process. */
static int useV44;

static int enabled(const ciphering* cipher)
{
    return useV44 &&
        (cipher->suite == DLMS_SECURITY_SUITE_V1 || cipher->suite == DLMS_SECURITY_SUITE_V2);
}

/* Never modify the borrowed PDU unless the entire conversion succeeded. */
static int convert_packet(gxByteBuffer* data, unsigned char* compressed)
{
    gxV44 codec;
    gxByteBuffer input = *data, output;
    unsigned int capacity = compressed ? data->size : bb_getCapacity(data);
    unsigned char* bytes;
    int ret;
    if (capacity > 65535u) capacity = 65535u;
    if (!capacity) return DLMS_ERROR_CODE_INVALID_PARAMETER;
    bytes = (unsigned char*)gxmalloc(capacity);
    if (!bytes) return DLMS_ERROR_CODE_OUTOFMEMORY;
    bb_attach(&output, bytes, 0, capacity);
    ret = gxv44_init(&codec, NULL);
    if (!ret) {
        ret = compressed ? gxv44_compress(&codec, &input, &output) : gxv44_decompress(&codec, &input, &output);
        if (!ret && output.size && (!compressed || output.size < data->size)) {
            memcpy(data->data, output.data, output.size);
            data->size = output.size;
            if (compressed) *compressed = 1;
        } else if (!compressed) ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        gxv44_clear(&codec);
    }
    gxfree(bytes);
    /* Incompressible packets can exceed the original size. Send them unchanged. */
    return compressed || !ret ? 0 : DLMS_ERROR_CODE_INVALID_PARAMETER;
}

int dlms_compress(ciphering* cipher, gxByteBuffer* data, unsigned char* compressed)
{
    *compressed = 0;
    return enabled(cipher) ? convert_packet(data, compressed) : 0;
}

int dlms_decompress(ciphering* cipher, gxByteBuffer* data)
{
    return enabled(cipher) ? convert_packet(data, NULL) : DLMS_ERROR_CODE_READ_WRITE_DENIED;
}

