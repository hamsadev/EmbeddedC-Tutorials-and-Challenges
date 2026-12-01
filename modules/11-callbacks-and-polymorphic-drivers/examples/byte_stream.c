#include "byte_stream.h"

#include <ctype.h>
#include <stddef.h>

bool streamInit(ByteStream *stream) {
    if (stream == NULL || stream->ops == NULL || stream->ops->init == NULL) {
        return false;
    }
    return stream->ops->init(stream->ctx);
}

bool streamWriteByte(ByteStream *stream, uint8_t byteVal) {
    if (stream == NULL || stream->ops == NULL || stream->ops->writeByte == NULL) {
        return false;
    }
    return stream->ops->writeByte(stream->ctx, byteVal);
}

bool streamReadByte(ByteStream *stream, uint8_t *outByte) {
    if (stream == NULL || stream->ops == NULL || stream->ops->readByte == NULL || outByte == NULL) {
        return false;
    }
    return stream->ops->readByte(stream->ctx, outByte);
}

bool streamSendString(ByteStream *stream, const char *str) {
    if (stream == NULL || str == NULL) {
        return false;
    }
    for (const char *p = str; *p != '\0'; p++) {
        if (!streamWriteByte(stream, (uint8_t)(unsigned char)*p)) {
            return false;
        }
    }
    return true;
}

/* --- Concrete Driver 1: Memory Loopback Stream --- */
static bool memInit(void *rawCtx) {
    MemStreamCtx *ctx = (MemStreamCtx *)rawCtx;
    if (ctx == NULL) {
        return false;
    }
    ctx->writePos = 0U;
    ctx->readPos = 0U;
    ctx->initialized = true;
    return true;
}

static bool memWrite(void *rawCtx, uint8_t byteVal) {
    MemStreamCtx *ctx = (MemStreamCtx *)rawCtx;
    if (ctx == NULL || !ctx->initialized || ctx->writePos >= MEM_STREAM_CAP) {
        return false;
    }
    ctx->buf[ctx->writePos++] = byteVal;
    return true;
}

static bool memRead(void *rawCtx, uint8_t *outByte) {
    MemStreamCtx *ctx = (MemStreamCtx *)rawCtx;
    if (ctx == NULL || !ctx->initialized || outByte == NULL || ctx->readPos >= ctx->writePos) {
        return false;
    }
    *outByte = ctx->buf[ctx->readPos++];
    return true;
}

static const StreamOps memStreamOps = {
    .init = memInit,
    .writeByte = memWrite,
    .readByte = memRead
};

bool memStreamBind(ByteStream *stream, MemStreamCtx *ctx) {
    if (stream == NULL || ctx == NULL) {
        return false;
    }
    stream->ops = &memStreamOps;
    stream->ctx = ctx;
    return true;
}

/* --- Concrete Driver 2: Uppercase Stream --- */
static bool upperInit(void *rawCtx) {
    UpperStreamCtx *ctx = (UpperStreamCtx *)rawCtx;
    if (ctx == NULL) {
        return false;
    }
    ctx->len = 0U;
    ctx->preview[0] = '\0';
    ctx->initialized = true;
    return true;
}

static bool upperWrite(void *rawCtx, uint8_t byteVal) {
    UpperStreamCtx *ctx = (UpperStreamCtx *)rawCtx;
    if (ctx == NULL || !ctx->initialized || (ctx->len + 1U) >= MEM_STREAM_CAP) {
        return false;
    }
    int up = toupper((unsigned char)byteVal);
    ctx->preview[ctx->len++] = (char)up;
    ctx->preview[ctx->len] = '\0';
    return true;
}

static const StreamOps upperStreamOps = {
    .init = upperInit,
    .writeByte = upperWrite,
    .readByte = NULL /* Write-only stream: NULL guarded by streamReadByte() */
};

bool upperStreamBind(ByteStream *stream, UpperStreamCtx *ctx) {
    if (stream == NULL || ctx == NULL) {
        return false;
    }
    stream->ops = &upperStreamOps;
    stream->ctx = ctx;
    return true;
}
