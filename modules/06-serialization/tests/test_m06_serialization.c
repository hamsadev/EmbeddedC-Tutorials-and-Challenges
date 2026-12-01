#include "../examples/telemetry_codec.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    TelemetryFrame tx = {
        .nodeId = 0x2AU,
        .voltageMv = 5000U,    /* 0x1388 */
        .tempDeciC = -125,     /* 0xFF83 */
        .uptimeSec = 0x01020304UL
    };

    const uint8_t expectedWire[TELEMETRY_WIRE_SIZE] = {
        0x2AU,
        0x13U, 0x88U,
        0xFFU, 0x83U,
        0x01U, 0x02U, 0x03U, 0x04U
    };

    uint8_t wire[TELEMETRY_WIRE_SIZE] = {0};
    assert(serializeTelemetryBe(NULL, wire, sizeof(wire)) == false);
    assert(serializeTelemetryBe(&tx, NULL, sizeof(wire)) == false);
    assert(serializeTelemetryBe(&tx, wire, TELEMETRY_WIRE_SIZE - 1U) == false);
    assert(serializeTelemetryBe(&tx, wire, sizeof(wire)) == true);
    assert(memcmp(wire, expectedWire, TELEMETRY_WIRE_SIZE) == 0);

    TelemetryFrame rx = {0};
    assert(deserializeTelemetryBe(NULL, sizeof(wire), &rx) == false);
    assert(deserializeTelemetryBe(wire, sizeof(wire), NULL) == false);
    assert(deserializeTelemetryBe(wire, TELEMETRY_WIRE_SIZE - 1U, &rx) == false);
    assert(deserializeTelemetryBe(wire, sizeof(wire), &rx) == true);

    assert(rx.nodeId == tx.nodeId);
    assert(rx.voltageMv == tx.voltageMv);
    assert(rx.tempDeciC == tx.tempDeciC);
    assert(rx.uptimeSec == tx.uptimeSec);

    printf("Module 05 serialization tests passed.\n");
    return 0;
}
