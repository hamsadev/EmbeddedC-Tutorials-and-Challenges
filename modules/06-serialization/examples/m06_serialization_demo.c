#include "telemetry_codec.h"

#include <inttypes.h>
#include <stdio.h>

/* Non-portable union overlay shown strictly for Endianness/alignment contrast */
typedef union {
    uint16_t fullValue;
    uint8_t rawBytes[2];
} Overlay16;

int main(void) {
    TelemetryFrame txFrame = {
        .nodeId = 0x2AU,
        .voltageMv = 4985U,
        .tempDeciC = -125, /* -12.5 C */
        .uptimeSec = 0x01020304UL
    };

    uint8_t wireBytes[TELEMETRY_WIRE_SIZE] = {0};
    serializeTelemetryBe(&txFrame, wireBytes, sizeof(wireBytes));

    printf("Host sizeof(TelemetryFrame) = %zu bytes (includes padding!)\n",
           sizeof(TelemetryFrame));
    printf("Portable wire frame size    = %u bytes\n", TELEMETRY_WIRE_SIZE);
    printf("Wire bytes (Big-Endian)     :");
    for (size_t i = 0U; i < TELEMETRY_WIRE_SIZE; i++) {
        printf(" %02X", (unsigned int)wireBytes[i]);
    }
    printf("\n");

    TelemetryFrame rxFrame = {0};
    if (deserializeTelemetryBe(wireBytes, sizeof(wireBytes), &rxFrame)) {
        printf("Decoded: node=0x%02X, v=%" PRIu16 " mV, temp=%" PRId16 " dC, up=0x%08" PRIX32 "\n",
               (unsigned int)rxFrame.nodeId,
               rxFrame.voltageMv,
               rxFrame.tempDeciC,
               rxFrame.uptimeSec);
    }

    Overlay16 testEndian = {.fullValue = 0x1234U};
    printf("Host Overlay16 bytes for 0x1234: [%02X, %02X] (%s)\n",
           (unsigned int)testEndian.rawBytes[0],
           (unsigned int)testEndian.rawBytes[1],
           (testEndian.rawBytes[0] == 0x34U) ? "Little-Endian" : "Big-Endian");

    return 0;
}
