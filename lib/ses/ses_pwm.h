#ifndef PWM_H_
#define PWM_H_

/* INCLUDES *****************************************************************/
#include <stdint.h>

/* FUNCTION PROTOTYPES *******************************************************/
void pwm_init(void);
void pwm_setDutyCycle(uint8_t dc);

#endif

