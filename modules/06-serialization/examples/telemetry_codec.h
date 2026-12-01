#ifndef TELEMETRY_CODEC_H
#define TELEMETRY_CODEC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TELEMETRY_WIRE_SIZE 9U

typedef struct {
    uint8_t nodeId;
    uint16_t voltageMv;
    int16_t tempDeciC;
    uint32_t uptimeSec;
} TelemetryFrame;

bool serializeTelemetryBe(const TelemetryFrame *frame, uint8_t *outBuf, size_t bufCapacity);
bool deserializeTelemetryBe(const uint8_t *inBuf, size_t bufLen, TelemetryFrame *outFrame);

#endif /* TELEMETRY_CODEC_H */
