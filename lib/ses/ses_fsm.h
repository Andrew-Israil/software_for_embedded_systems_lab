#ifndef FSM_H_
#define FSM_H_

/* INCLUDES *****************************************************************/
#include <stdbool.h>
#include <stdint.h>
#include "ses_scheduler.h"

/* DEFINES & MACROS **********************************************************/
#define TRANSITION(newState) (fsm->state = newState, RET_TRANSITION)

/* TYPES ********************************************************************/
typedef struct fsm_s Fsm; //< typedef for alarm clock state machine
typedef struct event_s Event; //< event type for alarm clock fsm

/** return values */
enum {
RET_HANDLED, //< event was handled
RET_IGNORED, //< event was ignored; not used in this implementation
RET_TRANSITION //< event was handled and a state transition occurred
};

typedef uint8_t fsm_return_status_t; //< typedef to be used with above enum

/** typedef for state event handler functions */
typedef fsm_return_status_t (*State)(Fsm *, const Event *);

struct fsm_s {
State state; //< current state, pointer to event handler
bool isAlarmEnabled; //< flag for the alarm status
time_t timeSet; //< multi-purpose var for system time and alarm time
};

struct event_s {
uint8_t signal; //< identifies the type of event
};

enum {
  ENTRY,
  JOYSTICK_PRESSED,
  ROTARY_PRESSED,
  ALARMACTIVE,
  EXIT
};

/* dispatches events to state machine, called in application*/
inline static void fsm_dispatch(Fsm * fsm, const Event * event) {
 static Event entryEvent = {.signal = ENTRY};
 static Event exitEvent = {.signal = EXIT};
 State s = fsm->state;
 fsm_return_status_t r = fsm->state(fsm, event);
 if (r == RET_TRANSITION) {
  s(fsm, &exitEvent); //< call exit action of last state
  fsm->state(fsm, &entryEvent); //< call entry action of new state
 }
}

/* sets and calls initial state of state machine */
inline static void fsm_init(Fsm * fsm, State init) {
//... other initialization
Event entryEvent = {.signal = ENTRY};
fsm->state = init;
fsm->state(fsm, &entryEvent);
}

#endif