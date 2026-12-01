#include "event_bus.h"

void eventDispatcherInit(EventDispatcher *dispatcher) {
    if (dispatcher == NULL) {
        return;
    }
    for (size_t i = 0U; i < (size_t)EVENT_COUNT; i++) {
        dispatcher->handlers[i] = NULL;
        dispatcher->contexts[i] = NULL;
    }
}

bool eventDispatcherRegister(EventDispatcher *dispatcher,
                             EventType type,
                             EventHandler handler,
                             void *context) {
    if (dispatcher == NULL || (uint8_t)type >= (uint8_t)EVENT_COUNT) {
        return false;
    }
    dispatcher->handlers[type] = handler;
    dispatcher->contexts[type] = context;
    return true;
}

bool eventDispatcherDispatch(const EventDispatcher *dispatcher, const SystemEvent *event) {
    if (dispatcher == NULL || event == NULL) {
        return false;
    }
    if ((uint8_t)event->type >= (uint8_t)EVENT_COUNT) {
        return false;
    }
    EventHandler handler = dispatcher->handlers[event->type];
    if (handler == NULL) {
        return false;
    }
    handler(event, dispatcher->contexts[event->type]);
    return true;
}
