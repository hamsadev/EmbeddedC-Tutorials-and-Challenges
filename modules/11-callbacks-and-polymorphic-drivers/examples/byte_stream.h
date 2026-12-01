#ifndef BYTE_STREAM_H
#define BYTE_STREAM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Polymorphic Driver Interface (VTable of Function Pointers) */
typedef struct {
    bool (*init)(void *ctx);
    bool (*writeByte)(void *ctx, uint8_t byteVal);
    bool (*readByte)(void *ctx, uint8_t *outByte);
} StreamOps;

/* Semi-OOP handle binding behavior (ops) + instance state (ctx) */
typedef struct {
    const StreamOps *ops;
    void *ctx;
} ByteStream;

/* Generic hardware-independent API */
bool streamInit(ByteStream *stream);
bool streamWriteByte(ByteStream *stream, uint8_t byteVal);
bool streamReadByte(ByteStream *stream, uint8_t *outByte);
bool streamSendString(ByteStream *stream, const char *str);

/* Concrete Driver 1: Fixed-capacity RAM loopback stream (no malloc) */
#define MEM_STREAM_CAP 64U

typedef struct {
    uint8_t buf[MEM_STREAM_CAP];
    size_t writePos;
    size_t readPos;
    bool initialized;
} MemStreamCtx;

bool memStreamBind(ByteStream *stream, MemStreamCtx *ctx);

/* Concrete Driver 2: Uppercase-transforming console/UART capture stream */
typedef struct {
    char preview[MEM_STREAM_CAP];
    size_t len;
    bool initialized;
} UpperStreamCtx;

bool upperStreamBind(ByteStream *stream, UpperStreamCtx *ctx);

#endif /* BYTE_STREAM_H */
