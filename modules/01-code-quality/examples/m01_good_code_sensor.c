#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define ADC_MAX_COUNTS        1023U
#define ADC_REF_MILLIVOLTS    UINT32_C(5000)
#define OVER_TEMP_THRESHOLD_C 75

bool isAdcSampleValid(uint16_t rawAdc) {
    return rawAdc <= ADC_MAX_COUNTS;
}

uint16_t convertAdcToMillivolts(uint16_t rawAdc) {
    if (!isAdcSampleValid(rawAdc)) {
        return 0U;
    }
    uint32_t scaled = ((uint32_t)rawAdc * ADC_REF_MILLIVOLTS) / ADC_MAX_COUNTS;
    return (uint16_t)scaled;
}

bool isOverTemperature(int16_t tempCelsius, int16_t limitCelsius) {
    return tempCelsius >= limitCelsius;
}

int main(void) {
    uint16_t rawSample = 512U;

    if (isAdcSampleValid(rawSample)) {
        uint16_t millivolts = convertAdcToMillivolts(rawSample);
        printf("ADC raw=%" PRIu16 " -> %" PRIu16 " mV\n", rawSample, millivolts);
    }

    int16_t boardTempC = 78;
    bool alarm = isOverTemperature(boardTempC, OVER_TEMP_THRESHOLD_C);
    printf("Temp=%" PRId16 " C, Alarm=%s\n", boardTempC, alarm ? "ACTIVE" : "NORMAL");

    return 0;
}
