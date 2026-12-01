#ifndef EVENT_BUS_H
#define EVENT_BUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    EVENT_KEY = 0,
    EVENT_TIMER_TICK,
    EVENT_SENSOR_ALERT,
    EVENT_COUNT
} EventType;

typedef struct {
    uint8_t keyId;
    bool pressed;
} KeyPayload;

typedef struct {
    uint32_t uptimeMs;
} TimerPayload;

typedef struct {
    uint8_t sensorId;
    int16_t tempCelsius;
} SensorPayload;

typedef union {
    KeyPayload key;
    TimerPayload timer;
    SensorPayload sensor;
} EventData;

typedef struct {
    EventType type;
    EventData data;
} SystemEvent;

typedef void (*EventHandler)(const SystemEvent *event, void *context);

typedef struct {
    EventHandler handlers[EVENT_COUNT];
    void *contexts[EVENT_COUNT];
} EventDispatcher;

/* Function pointer callback union comparison */
typedef void (*SimpleCallback)(void);
typedef union {
    struct {
        SimpleCallback onStart;
        SimpleCallback onTick;
        SimpleCallback onStop;
    } named;
    SimpleCallback list[3];
} CallbackUnion;

void eventDispatcherInit(EventDispatcher *dispatcher);
bool eventDispatcherRegister(EventDispatcher *dispatcher,
                             EventType type,
                             EventHandler handler,
                             void *context);
bool eventDispatcherDispatch(const EventDispatcher *dispatcher, const SystemEvent *event);

#endif /* EVENT_BUS_H */
