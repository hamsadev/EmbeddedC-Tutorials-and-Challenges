#include "telemetry_codec.h"

bool serializeTelemetryBe(const TelemetryFrame *frame, uint8_t *outBuf, size_t bufCapacity) {
    if (frame == NULL || outBuf == NULL || bufCapacity < TELEMETRY_WIRE_SIZE) {
        return false;
    }

    uint16_t tempBits = (uint16_t)frame->tempDeciC;

    outBuf[0] = frame->nodeId;
    outBuf[1] = (uint8_t)((frame->voltageMv >> 8) & 0xFFU);
    outBuf[2] = (uint8_t)(frame->voltageMv & 0xFFU);
    outBuf[3] = (uint8_t)((tempBits >> 8) & 0xFFU);
    outBuf[4] = (uint8_t)(tempBits & 0xFFU);
    outBuf[5] = (uint8_t)((frame->uptimeSec >> 24) & 0xFFUL);
    outBuf[6] = (uint8_t)((frame->uptimeSec >> 16) & 0xFFUL);
    outBuf[7] = (uint8_t)((frame->uptimeSec >> 8) & 0xFFUL);
    outBuf[8] = (uint8_t)(frame->uptimeSec & 0xFFUL);

    return true;
}

bool deserializeTelemetryBe(const uint8_t *inBuf, size_t bufLen, TelemetryFrame *outFrame) {
    if (inBuf == NULL || outFrame == NULL || bufLen < TELEMETRY_WIRE_SIZE) {
        return false;
    }

    uint16_t tempBits = (uint16_t)(((uint16_t)inBuf[3] << 8) | (uint16_t)inBuf[4]);

    outFrame->nodeId = inBuf[0];
    outFrame->voltageMv = (uint16_t)(((uint16_t)inBuf[1] << 8) | (uint16_t)inBuf[2]);
    outFrame->tempDeciC = (int16_t)tempBits;
    outFrame->uptimeSec = ((uint32_t)inBuf[5] << 24) |
                          ((uint32_t)inBuf[6] << 16) |
                          ((uint32_t)inBuf[7] << 8) |
                          (uint32_t)inBuf[8];

    return true;
}
