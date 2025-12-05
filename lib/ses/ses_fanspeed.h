#ifndef FANSPEED_H_
#define FANSPEED_H_

/* INCLUDES *****************************************************************/
#include <stdint.h>

/* FUNCTION PROTOTYPES *******************************************************/
void fanspeed_init(void);
uint16_t fanspeed_getRecent(void);
uint16_t fanspeed_getFiltered(void);
#endif