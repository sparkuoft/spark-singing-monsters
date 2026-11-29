#ifndef EVENTS_H
#define EVENTS_H

#include "config.h"

#define EVENT_QUEUE_SIZE 16

typedef enum {
  EVT_NONE,
  EVT_BUTTON_TRACKS, // id = track/button index
  EVT_BUTTON_PERCUSSION, 
  EVT_BUTTON_RESET, 
  EVT_MODE_CHANGED, // value = Mode
  EVT_ENCODER,
  EVT_SD_READ,
  EVT_SD_DONE,
  EVT_MIC_TIMEOUT
  // need more, ask subteams etc.
} EventType;

typedef struct {
  EventType type;
  uint8_t id; // Not necessarily needed? absorb into value?
  int32_t value;
} Event;

void event_queue_init();
bool event_queue_push(Event *event);
bool event_queue_pop(Event *event);

#endif // EVENTS_H
